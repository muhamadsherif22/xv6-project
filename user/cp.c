#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static void
usage(void)
{
  fprintf(2, "usage: cp <source> <dest>\n");
}

int
main(int argc, char *argv[])
{
  int src_fd, dst_fd;
  char buf[512];
  int n;

  if(argc == 2 && strcmp(argv[1], "?") == 0){
    usage();
    exit(0);
  }
  if(argc != 3){
    usage();
    exit(1);
  }

  src_fd = open(argv[1], O_RDONLY);
  if(src_fd < 0){
    fprintf(2, "cp: cannot open source %s\n", argv[1]);
    exit(1);
  }

  dst_fd = open(argv[2], O_CREATE | O_WRONLY | O_TRUNC);
  if(dst_fd < 0){
    fprintf(2, "cp: cannot open dest %s\n", argv[2]);
    close(src_fd);
    exit(1);
  }

  while((n = read(src_fd, buf, sizeof(buf))) > 0){
    int off = 0;
    while(off < n){
      int w = write(dst_fd, buf + off, n - off);
      if(w <= 0){
        fprintf(2, "cp: write error on %s\n", argv[2]);
        close(src_fd);
        close(dst_fd);
        exit(1);
      }
      off += w;
    }
  }

  if(n < 0){
    fprintf(2, "cp: read error on %s\n", argv[1]);
    close(src_fd);
    close(dst_fd);
    exit(1);
  }

  close(src_fd);
  close(dst_fd);
  exit(0);
}
