#include "kernel/types.h"
#include "kernel/pstat.h"
#include "user/user.h"

static const char*
state_name(int s)
{
  switch(s){
  case 0: return "UNUSED";
  case 1: return "USED";
  case 2: return "SLEEPING";
  case 3: return "RUNNABLE";
  case 4: return "RUNNING";
  case 5: return "ZOMBIE";
  default: return "?";
  }
}

int
main(void)
{
  struct pstat st;
  if(getptable(&st, PSTAT_NPROC) != 1){
    fprintf(2, "ps: getptable failed\n");
    exit(1);
  }

  printf("PID PPID STATE SIZE NAME\n");
  for(int i = 0; i < PSTAT_NPROC; i++){
    if(st.pid[i] != 0){
      printf("%d %d %s %lu %s\n",
             st.pid[i],
             st.ppid[i],
             state_name(st.state[i]),
             (unsigned long)st.sz[i],
             st.name[i]);
    }
  }
  exit(0);
}
