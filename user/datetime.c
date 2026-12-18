#include "kernel/types.h"
#include "kernel/datetime.h"
#include "user/user.h"

static void
print2(int value)
{
  if (value < 10)
    printf("0");
  printf("%d", value);
}

static void
print4(int value)
{
  if (value < 1000)
    printf("0");
  if (value < 100)
    printf("0");
  if (value < 10)
    printf("0");
  printf("%d", value);
}

int
main(int argc, char *argv[])
{
  struct datetime_info now;

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: datetime\n");
    printf("Show the current project clock in UTC.\n");
    exit(0);
  }
  if (argc != 1) {
    fprintf(2, "usage: datetime\n");
    exit(1);
  }
  if (!datetime(&now)) {
    fprintf(2, "datetime: system call failed\n");
    exit(1);
  }
  print4(now.year);
  printf("-");
  print2(now.month);
  printf("-");
  print2(now.day);
  printf(" ");
  print2(now.hour);
  printf(":");
  print2(now.minute);
  printf(":");
  print2(now.second);
  printf(" UTC\n");
  exit(0);
}
