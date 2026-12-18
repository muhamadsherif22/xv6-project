#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int ticks;
  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: uptime\n");
    printf("Show clock ticks since boot.\n");
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "usage: uptime\n");
    exit(1);
  }
  ticks = uptime();
  if (ticks < 0) {
    fprintf(2, "uptime: system call failed\n");
    exit(1);
  }
  printf("%d ticks since boot\n", ticks);
  exit(0);
}
