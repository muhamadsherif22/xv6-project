#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BUFSIZE 512

static int
same_file(const char *src, const char *dst)
{
  struct stat a, b;
  if (strcmp(src, dst) == 0)
    return 1;
  if (stat(src, &a) == 0 && stat(dst, &b) == 0 && a.dev == b.dev &&
      a.ino == b.ino)
    return 1;
  return 0;
}

int
main(int argc, char *argv[])
{
  char buf[BUFSIZE];
  struct stat source_stat;
  int in, out, n, off, written, failed = 0;

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: cp <source> <destination>\n");
    printf("Copy a file, handling partial writes.\n");
    exit(0);
  }
  if (argc != 3) {
    fprintf(2, "usage: cp <source> <destination>\n");
    exit(1);
  }
  if (same_file(argv[1], argv[2])) {
    fprintf(2, "cp: source and destination are the same file\n");
    exit(1);
  }
  if (stat(argv[1], &source_stat) < 0 || source_stat.type != T_FILE) {
    fprintf(2, "cp: source must be a readable regular file: %s\n", argv[1]);
    exit(1);
  }
  in = open(argv[1], O_RDONLY);
  if (in < 0) {
    fprintf(2, "cp: cannot open %s\n", argv[1]);
    exit(1);
  }
  out = open(argv[2], O_CREATE | O_WRONLY | O_TRUNC);
  if (out < 0) {
    fprintf(2, "cp: cannot create %s\n", argv[2]);
    close(in);
    exit(1);
  }
  while ((n = read(in, buf, sizeof(buf))) > 0) {
    off = 0;
    while (off < n) {
      written = write(out, buf + off, n - off);
      if (written <= 0) {
        fprintf(2, "cp: write failed for %s\n", argv[2]);
        failed = 1;
        break;
      }
      off += written;
    }
    if (failed)
      break;
  }
  if (n < 0) {
    fprintf(2, "cp: read failed for %s\n", argv[1]);
    failed = 1;
  }
  close(in);
  close(out);
  exit(failed ? 1 : 0);
}
