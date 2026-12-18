#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

// Stress xv6 logging system by having several processes writing
// concurrently to their own file (e.g., logstress f1 f2 f3 f4)

#define BUFSZ 2000

char buf[BUFSZ];

int
main(int argc, char **argv)
{
  int fd, n;
  enum { N = 250, SZ = BUFSZ };

  for (int i = 1; i < argc; i++) {
    int pid1 = fork();
    if (pid1 < 0) {
      printf("%s: fork failed\n", argv[0]);
      exit(1);
    }
    if (pid1 == 0) {
      char *name = argv[i];
      fd = open(name, O_CREATE | O_RDWR);
      if (fd < 0) {
        printf("%s: create %s failed\n", argv[0], argv[i]);
        exit(1);
      }
      memset(buf, '0' + i, SZ);
      for (int j = 0; j < N; j++) {
        if ((n = write(fd, buf, SZ)) != SZ) {
          printf("write failed %d\n", n);
          exit(1);
        }
        if (j == 0)
          printf("logstress: wrote %s\n", name);
      }
      exit(0);
    }
  }
  int xstatus;
  for (int i = 1; i < argc; i++) {
    wait(&xstatus);
    if (xstatus != 0)
      exit(xstatus);
  }
  return 0;
}
