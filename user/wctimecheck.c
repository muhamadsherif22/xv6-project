#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  uint before = (uint)uptime();
  uint after;

  if (pause(2) < 0) {
    fprintf(2, "wctimecheck: pause failed\n");
    exit(1);
  }
  after = (uint)uptime();
  if (after - before < 2) {
    fprintf(2, "wctimecheck: uptime did not advance\n");
    exit(1);
  }
  printf("wctimecheck: PASS\n");
  exit(0);
}
