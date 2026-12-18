#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/pstat.h"
#include "user/user.h"

static void
run_cmd(const char *name, char *const argv[])
{
  int pid = fork();
  if(pid < 0){
    printf("FAIL: fork for %s\n", name);
    exit(1);
  }
  if(pid == 0){
    exec(argv[0], (char**)argv);
    printf("FAIL: exec %s\n", name);
    exit(1);
  }
  int status = 0;
  wait(&status);
  printf("[exit=%d] %s\n", status, name);
}

int
main(void)
{
  struct pstat st;

  if(getptable(&st, 0) != 0 || getptable(&st, -5) != 0 ||
     getptable((struct pstat*)0, PSTAT_NPROC) != 0){
    printf("FAIL: getptable invalid-arg checks\n");
    exit(1);
  }
  printf("PASS: getptable invalid-arg checks\n");

  if(getptable(&st, PSTAT_NPROC) != 1){
    printf("FAIL: getptable valid call\n");
    exit(1);
  }
  int mypid = getpid(), found = 0;
  for(int i = 0; i < PSTAT_NPROC; i++){
    if(st.pid[i] == mypid){
      found = 1;
      break;
    }
  }
  if(!found){
    printf("FAIL: self pid %d not in pstat\n", mypid);
    exit(1);
  }
  printf("PASS: getptable self entry\n");

  char *ps_argv[] = { "ps", 0 };
  run_cmd("ps", ps_argv);
  exit(0);
}
