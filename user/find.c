#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "kernel/fs.h"
#include "kernel/param.h"
#include "user/user.h"

static char path[MAXPATH];
static char target[DIRSIZ + 1];
static int failed;

static void
walk(char *name)
{
  int fd, nread;
  struct stat st;
  struct dirent de;

  if (stat(name, &st) < 0) {
    fprintf(2, "find: cannot stat %s\n", name);
    failed = 1;
    return;
  }
  if (st.type == T_FILE) {
    char *base = name;
    for (char *p = name; *p; p++)
      if (*p == '/')
        base = p + 1;
    if (strcmp(base, target) == 0)
      printf("%s\n", name);
    return;
  }
  if (st.type != T_DIR)
    return;

  fd = open(name, O_RDONLY);
  if (fd < 0) {
    fprintf(2, "find: cannot open directory %s\n", name);
    failed = 1;
    return;
  }
  while ((nread = read(fd, &de, sizeof(de))) == sizeof(de)) {
    int oldlen, slash;
    char entry[DIRSIZ + 1];

    if (de.inum == 0)
      continue;
    memmove(entry, de.name, DIRSIZ);
    entry[DIRSIZ] = 0;
    if (strcmp(entry, ".") == 0 || strcmp(entry, "..") == 0)
      continue;

    oldlen = strlen(name);
    slash = oldlen > 0 && name[oldlen - 1] != '/';
    if (oldlen + slash + strlen(entry) + 1 > MAXPATH) {
      fprintf(2, "find: path too long below %s\n", name);
      failed = 1;
      continue;
    }
    if (slash)
      name[oldlen++] = '/';
    memmove(name + oldlen, entry, strlen(entry) + 1);
    walk(name);
    name[oldlen] = 0;
  }
  if (nread < 0) {
    fprintf(2, "find: read error in directory %s\n", name);
    failed = 1;
  }
  close(fd);
}

int
main(int argc, char *argv[])
{
  int i;

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: find <start-directory> <file-name>\n");
    printf("Recursively print paths of matching files.\n");
    exit(0);
  }
  if (argc != 3) {
    fprintf(2, "usage: find <start-directory> <file-name>\n");
    exit(1);
  }
  if (strlen(argv[2]) == 0 || strlen(argv[2]) > DIRSIZ) {
    fprintf(2, "find: file name must be 1 to %d characters\n", DIRSIZ);
    exit(1);
  }
  if (strlen(argv[1]) >= sizeof(path)) {
    fprintf(2, "find: starting path is too long\n");
    exit(1);
  }
  for (i = 0; argv[2][i]; i++)
    target[i] = argv[2][i];
  target[i] = 0;
  memmove(path, argv[1], strlen(argv[1]) + 1);
  walk(path);
  exit(failed ? 1 : 0);
}
