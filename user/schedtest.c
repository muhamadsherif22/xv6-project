#include "kernel/types.h"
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

int
main(int argc, char *argv[])
{
  int pid;

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: schedtest\n");
    printf("Show FCFS order and priority preemption.\n");
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "usage: schedtest\n");
    exit(1);
  }

  pid = fork();
  if (pid < 0) {
    fprintf(2, "schedtest: fork failed\n");
    exit(1);
  }
  if (pid == 0) {
    printf("child: running at high priority\n");
    run_for_ticks(5);
    if (setpriority(getpid(), CHILD_LOW_PRIORITY) < 0) {
      fprintf(2, "schedtest: could not lower child priority\n");
      exit(1);
    }
    printf("child: lowered priority\n");
    run_for_ticks(2);
    exit(0);
  }

  if (setpriority(pid, CHILD_HIGH_PRIORITY) < 0) {
    fprintf(2, "schedtest: could not raise child priority\n");
    wait(0);
    exit(1);
  }
  printf("parent: continuing at default priority\n");
  run_for_ticks(8);
  wait(0);
  printf("schedtest: complete\n");
  exit(0);
}
