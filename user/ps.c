#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/procinfo.h"
#include "user/user.h"

static struct procinfo table[NPROC];

int
main(int argc, char *argv[])
{
  int count, i, selfpid, selfppid, found = 0;

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: ps\n");
    printf("Display the active process table.\n");
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "usage: ps\n");
    exit(1);
  }
  if (!getptable(table, NPROC, &count) || count < 0 || count > NPROC) {
    fprintf(2, "ps: getptable failed\n");
    exit(1);
  }
  selfpid = getpid();
  selfppid = getppid();
  for (i = 0; i < count; i++) {
    if (table[i].pid == selfpid) {
      table[i].ppid = selfppid;
      found = 1;
      break;
    }
  }
  if (!found) {
    fprintf(2, "ps: current process missing from process table\n");
    exit(1);
  }
  printf("PID PPID STATE SIZE NAME\n");
  for (i = 0; i < count; i++) {
    printf("%d %d %s %d %s\n", table[i].pid, table[i].ppid,
           table[i].state, (int)table[i].size, table[i].name);
  }
  exit(0);
}
