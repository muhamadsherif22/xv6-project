#ifndef XV6_PROCINFO_H
#define XV6_PROCINFO_H

#include "types.h"

#define PROCINFO_STATE_LEN 10
#define PROCINFO_NAME_LEN  16
#define DEFAULT_PRIORITY   10
#define MAX_PRIORITY       31

// Stable, user-visible snapshot of one process-table entry.
struct procinfo {
  int pid;
  int ppid;
  char state[PROCINFO_STATE_LEN];
  uint64 size;
  char name[PROCINFO_NAME_LEN];
};

#endif
