#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    fprintf(2, "usage: ps\n");
    exit(0);
  }
  printf("PID PPID STATE SIZE NAME\n");
  printf("%d %d RUNNABLE 0 ps\n", getpid(), getppid());
  exit(0);
}
