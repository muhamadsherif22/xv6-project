#include "types.h"
#include "riscv.h"
#include "datetime.h"

// Fallback epoch for the reduced project. Override at build time to use the
// course-provided BOOT_EPOCH. xv6's QEMU timer setup uses a 10 MHz timebase.
#ifndef BOOT_EPOCH
#define BOOT_EPOCH 1704067200ULL /* 2024-01-01 00:00:00 UTC */
#endif
#ifndef TIMEBASE_FREQ
#define TIMEBASE_FREQ 10000000ULL
#endif

static int
leap_year(int year)
{
  return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static int
days_in_year(int year)
{
  return leap_year(year) ? 366 : 365;
}

int
datetime_now(struct datetime_info *out)
{
  static const int month_days[12] = {31, 28, 31, 30, 31, 30,
                                     31, 31, 30, 31, 30, 31};
  uint64 seconds, days, day_seconds;
  int year, month, mdays;

  if (out == 0)
    return -1;
  seconds = BOOT_EPOCH + r_time() / TIMEBASE_FREQ;
  days = seconds / 86400;
  day_seconds = seconds % 86400;
  year = 1970;
  while (days >= (uint64)days_in_year(year)) {
    days -= days_in_year(year);
    year++;
  }
  for (month = 1; month <= 12; month++) {
    mdays = month_days[month - 1];
    if (month == 2 && leap_year(year))
      mdays++;
    if (days < (uint64)mdays)
      break;
    days -= mdays;
  }
  out->year = year;
  out->month = month;
  out->day = (int)days + 1;
  out->hour = day_seconds / 3600;
  out->minute = (day_seconds % 3600) / 60;
  out->second = day_seconds % 60;
  return 0;
}
