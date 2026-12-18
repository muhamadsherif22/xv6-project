#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static int
make_file(const char *name, const char *data)
{
  int fd = open(name, O_CREATE | O_WRONLY | O_TRUNC);
  int len = strlen(data);
  int ok;

  if (fd < 0)
    return -1;
  ok = write(fd, data, len) == len;
  close(fd);
  return ok ? 0 : -1;
}

static int
check_diff(char *a, char *b, int expected_status, const char *expected_output)
{
  int fds[2], pid, status, n, used = 0;
  char output[512];
  char *args[] = {"diff", a, b, 0};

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
    close(1);
    if (dup(fds[1]) != 1)
      exit(127);
    close(fds[1]);
    exec("diff", args);
    exit(127);
  }
  close(fds[1]);
  while (used < sizeof(output) - 1 &&
         (n = read(fds[0], output + used, sizeof(output) - 1 - used)) > 0)
    used += n;
  close(fds[0]);
  output[used] = 0;
  if (wait(&status) != pid || status != expected_status)
    return -1;
  return strcmp(output, expected_output) == 0 ? 0 : -1;
}

int
main(void)
{
  int ok;

  ok = make_file("diff-a", "abc") == 0 && make_file("diff-b", "abc\n") == 0 &&
       check_diff("diff-a", "diff-a", 0, "Files are identical\n") == 0 &&
       check_diff("diff-a", "diff-b", 1,
                  "1 < abc\n\\ No newline at end of file\n1 > abc\n") == 0 &&
       check_diff("diff-missing", "diff-b", 2, "") == 0;
  unlink("diff-a");
  unlink("diff-b");
  if (!ok) {
    fprintf(2, "diffcheck: FAIL\n");
    exit(1);
  }
  printf("diffcheck: PASS\n");
  exit(0);
}
