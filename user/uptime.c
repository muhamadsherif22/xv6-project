#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int ticks;
  if (argc != 1) {
    fprintf(2, "usage: uptime\n");
    exit(1);
  }
  (void)argv;
  ticks = uptime();
  if (ticks < 0) {
    fprintf(2, "uptime: system call failed\n");
    exit(1);
  }
  printf("%d ticks since boot\n", ticks);
  exit(0);
}
