#include "kernel/types.h"
#include "kernel/procinfo.h"
#include "user/user.h"

#define CHILD_HIGH_PRIORITY 30
#define CHILD_LOW_PRIORITY  5

static void
run_for_ticks(int duration)
{
  int start = uptime();
  volatile uint64 work = 0;

  while (uptime() - start < duration)
    work++;
  (void)work;
}

// With one CPU, FCFS records PHL and priority scheduling records HPL.
// A pipe records the events without relying on interleaved console output.
int
main(int argc, char *argv[])
{
  int gate[2], events[2], pid, status, n = 0;
  char ch, order[4];

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: schedtest\n");
    printf("Show scheduling order with one CPU.\n");
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "usage: schedtest\n");
    exit(1);
  }
  if (setpriority(getpid(), DEFAULT_PRIORITY) < 0 || pipe(gate) < 0) {
    fprintf(2, "schedtest: could not initialize test\n");
    exit(1);
  }
  if (pipe(events) < 0) {
    fprintf(2, "schedtest: could not create event pipe\n");
    close(gate[0]);
    close(gate[1]);
    exit(1);
  }
  pid = fork();
  if (pid < 0) {
    fprintf(2, "schedtest: fork failed\n");
    close(gate[0]);
    close(gate[1]);
    close(events[0]);
    close(events[1]);
    exit(1);
  }
  if (pid == 0) {
    close(gate[1]);
    close(events[0]);
    if (read(gate[0], &ch, 1) != 1 || write(events[1], "H", 1) != 1)
      exit(1);
    close(gate[0]);
    run_for_ticks(5);
    if (setpriority(getpid(), CHILD_LOW_PRIORITY) < 0)
      exit(1);
    run_for_ticks(2);
    if (write(events[1], "L", 1) != 1)
      exit(1);
    close(events[1]);
    exit(0);
  }

  close(gate[0]);
  if (setpriority(pid, CHILD_HIGH_PRIORITY) < 0 ||
      write(gate[1], "G", 1) != 1) {
    fprintf(2, "schedtest: could not start child\n");
    close(gate[1]);
    close(events[0]);
    close(events[1]);
    wait(0);
    exit(1);
  }
  close(gate[1]);
  run_for_ticks(8);
  if (write(events[1], "P", 1) != 1) {
    fprintf(2, "schedtest: could not record parent event\n");
    close(events[0]);
    close(events[1]);
    wait(0);
    exit(1);
  }
  close(events[1]);
  if (wait(&status) != pid || status != 0) {
    fprintf(2, "schedtest: child failed\n");
    close(events[0]);
    exit(1);
  }
  while (n < 3 && read(events[0], &ch, 1) == 1)
    order[n++] = ch;
  close(events[0]);
  if (n != 3) {
    fprintf(2, "schedtest: incomplete event record\n");
    exit(1);
  }
  order[n] = 0;
  printf("schedtest: order %s\n", order);
  printf("schedtest: complete\n");
  exit(0);
}
