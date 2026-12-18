#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

static void
usage(void)
{
  fprintf(2, "usage: find <path> <name>\n");
  fprintf(2, "       find ?\n");
}

static void
find(char *path, char *target)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  if ((fd = open(path, 0)) < 0) {
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  if (fstat(fd, &st) < 0) {
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  switch (st.type) {
  case T_FILE:
    p = path + strlen(path);
    while (p > path && *p != '/')
      p--;
    if (*p == '/')
      p++;
    if (strcmp(p, target) == 0)
      printf("%s\n", path);
    break;

  case T_DIR:
    if (strlen(path) + 1 + DIRSIZ + 1 > sizeof buf) {
      fprintf(2, "find: path too long\n");
      break;
    }
    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';
    while (read(fd, &de, sizeof de) == sizeof de) {
      if (de.inum == 0)
        continue;
      if (strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
        continue;
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;
      if (stat(buf, &st) < 0) {
        fprintf(2, "find: cannot stat %s\n", buf);
        continue;
      }
      if (st.type == T_FILE) {
        if (strcmp(de.name, target) == 0)
          printf("%s\n", buf);
      } else if (st.type == T_DIR) {
        find(buf, target);
      }
    }
    break;
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    usage();
    exit(0);
  }
  if (argc != 3) {
    usage();
    exit(1);
  }
  find(argv[1], argv[2]);
  exit(0);
}
