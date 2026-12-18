#include "kernel/types.h"
#include "kernel/datetime.h"
#include "user/user.h"

static int
valid(struct datetime_info *d)
{
  static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  int limit;

  if (d->year < 1970 || d->month < 1 || d->month > 12 || d->hour < 0 ||
      d->hour > 23 || d->minute < 0 || d->minute > 59 || d->second < 0 ||
      d->second > 59)
    return 0;
  limit = days[d->month - 1];
  if (d->month == 2 && d->year % 4 == 0 &&
      (d->year % 100 != 0 || d->year % 400 == 0))
    limit++;
  return d->day >= 1 && d->day <= limit;
}

static int
later(struct datetime_info *a, struct datetime_info *b)
{
  int first[] = {a->year, a->month, a->day, a->hour, a->minute, a->second};
  int second[] = {b->year, b->month, b->day, b->hour, b->minute, b->second};

  for (int i = 0; i < 6; i++) {
    if (second[i] != first[i])
      return second[i] > first[i];
  }
  return 0;
}

int
main(void)
{
  struct datetime_info before, after;

  if (!datetime(&before) || !valid(&before) || pause(12) < 0 ||
      !datetime(&after) || !valid(&after) || !later(&before, &after)) {
    fprintf(2, "datetimecheck: FAIL\n");
    exit(1);
  }
  printf("datetimecheck: PASS\n");
  exit(0);
}
