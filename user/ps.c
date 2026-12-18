#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  printf("PID PPID\n");
  printf("%d %d\n", getpid(), getppid());
  exit(0);
}
