#ifndef XV6_PSTAT_H
#define XV6_PSTAT_H
#include "types.h"
#define PSTAT_NPROC 64

struct pstat {
  int pid[PSTAT_NPROC];
  int ppid[PSTAT_NPROC];
  int state[PSTAT_NPROC];
  uint64 sz[PSTAT_NPROC];
  char name[PSTAT_NPROC][16];
};

#endif
