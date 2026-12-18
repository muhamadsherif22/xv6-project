#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/procinfo.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static struct procinfo table[NPROC];

static int
check_table(void)
{
  int count, pid = getpid(), parent = getppid();

  if (getptable(table, 0, &count) != 0 || getptable(0, NPROC, &count) != 0 ||
      getptable(table, NPROC, 0) != 0)
    return -1;
  if (getptable(table, NPROC, &count) != 1 || count < 1 || count > NPROC)
    return -1;
  for (int i = 0; i < count; i++)
    if (table[i].pid == pid && table[i].ppid == parent &&
        strcmp(table[i].state, "RUNNING") == 0 && table[i].size > 0)
      return 0;
  return -1;
}

static int
write_file(const char *path, const char *data)
{
  int fd = open(path, O_CREATE | O_WRONLY | O_TRUNC);
  int len = strlen(data), ok;

  if (fd < 0)
    return -1;
  ok = write(fd, data, len) == len;
  close(fd);
  return ok ? 0 : -1;
}

static int
matches(const char *path, const char *expected)
{
  char buf[64];
  int fd = open(path, O_RDONLY), n, extra;

  if (fd < 0)
    return 0;
  n = read(fd, buf, sizeof(buf));
  extra = read(fd, buf + sizeof(buf) - 1, 1);
  close(fd);
  return n == strlen(expected) && extra == 0 && memcmp(buf, expected, n) == 0;
}

static int
run_cp(char *source, char *dest)
{
  int pid = fork(), status;
  char *args[] = {"cp", source, dest, 0};

  if (pid < 0)
    return -1;
  if (pid == 0) {
    exec("cp", args);
    exit(127);
  }
  if (wait(&status) != pid)
    return -1;
  return status;
}

int
main(void)
{
  int ok;

  if (mkdir("cptmp") < 0) {
    fprintf(2, "cpcheck: cannot create test directory\n");
    exit(1);
  }
  ok = check_table() == 0 && write_file("cptmp/src", "abc") == 0 &&
       write_file("cptmp/dst", "abcdef") == 0 &&
       run_cp("cptmp/src", "cptmp/dst") == 0 && matches("cptmp/dst", "abc") &&
       run_cp("cptmp/src", "cptmp/src") == 1 && matches("cptmp/src", "abc");
  unlink("cptmp/src");
  unlink("cptmp/dst");
  unlink("cptmp");
  if (!ok) {
    fprintf(2, "cpcheck: FAIL\n");
    exit(1);
  }
  printf("cpcheck: PASS\n");
  exit(0);
}
