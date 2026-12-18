#ifndef XV6_DATETIME_H
#define XV6_DATETIME_H

#include "types.h"

struct datetime_info {
  int year;
  int month;
  int day;
  int hour;
  int minute;
  int second;
};

#endif
