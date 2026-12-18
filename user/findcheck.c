#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static int
create_file(const char *path)
{
  int fd = open(path, O_CREATE | O_WRONLY);

  if (fd < 0)
    return -1;
  close(fd);
  return 0;
}

static int
contains(const char *text, const char *part)
{
  uint len = strlen(part);

  for (; *text; text++)
    if (strlen(text) >= len && memcmp(text, part, len) == 0)
      return 1;
  return 0;
}

static int
check_find(void)
{
  int fds[2], pid, status, n, used = 0, lines = 0;
  int parent = getpid();
  char output[512];
  char *args[] = {"find", "fchk", "needle", 0};

  if (pipe(fds) < 0)
    return -1;
  pid = fork();
  if (pid < 0) {
    close(fds[0]);
    close(fds[1]);
    return -1;
  }
  if (pid == 0) {
    close(fds[0]);
    if (getppid() != parent)
      exit(1);
    close(1);
    if (dup(fds[1]) != 1)
      exit(1);
    close(fds[1]);
    exec("find", args);
    exit(1);
  }
  close(fds[1]);
  while (used < sizeof(output) - 1 &&
         (n = read(fds[0], output + used, sizeof(output) - 1 - used)) > 0)
    used += n;
  close(fds[0]);
  output[used] = 0;
  if (wait(&status) != pid || status != 0)
    return -1;
  for (int i = 0; i < used; i++)
    if (output[i] == '\n')
      lines++;
  return lines == 2 && contains(output, "fchk/needle\n") &&
             contains(output, "fchk/sub/needle\n")
           ? 0
           : -1;
}

int
main(void)
{
  int ok;

  if (mkdir("fchk") < 0) {
    fprintf(2, "findcheck: cannot create test directory\n");
    exit(1);
  }
  ok = mkdir("fchk/sub") == 0 && create_file("fchk/needle") == 0 &&
       create_file("fchk/sub/needle") == 0 &&
       create_file("fchk/sub/other") == 0 && check_find() == 0;
  unlink("fchk/sub/other");
  unlink("fchk/sub/needle");
  unlink("fchk/needle");
  unlink("fchk/sub");
  unlink("fchk");
  if (!ok) {
    fprintf(2, "findcheck: FAIL\n");
    exit(1);
  }
  printf("findcheck: PASS\n");
  exit(0);
}
