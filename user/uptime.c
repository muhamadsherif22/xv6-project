#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  uint ticks;
  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: uptime\n");
    printf("Show clock ticks since boot.\n");
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "usage: uptime\n");
    exit(1);
  }
  ticks = (uint)uptime();
  printf("%u ticks since boot\n", ticks);
  exit(0);
}
