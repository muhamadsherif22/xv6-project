#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define INITIAL_LINE 128
#define MAX_LINE     (1024 * 1024)

struct line {
  char *data;
  int len;
};

struct reader {
  int fd;
  char buf[512];
  int pos;
  int len;
};

static int
read_byte(struct reader *reader, char *ch)
{
  if (reader->pos == reader->len) {
    reader->len = read(reader->fd, reader->buf, sizeof(reader->buf));
    reader->pos = 0;
    if (reader->len < 0)
      return -1;
    if (reader->len == 0)
      return 0;
  }
  *ch = reader->buf[reader->pos++];
  return 1;
}

// Returns 1 for a line, 0 at EOF, and -1 on allocation/read/length error.
static int
read_line(struct reader *reader, struct line *line)
{
  int cap = INITIAL_LINE;
  char ch;

  line->data = malloc(cap);
  line->len = 0;
  if (line->data == 0)
    return -1;
  for (;;) {
    int n = read_byte(reader, &ch);
    if (n < 0) {
      free(line->data);
      line->data = 0;
      return -1;
    }
    if (n == 0) {
      if (line->len == 0) {
        free(line->data);
        line->data = 0;
        return 0;
      }
      return 1;
    }
    if (line->len == MAX_LINE) {
      free(line->data);
      line->data = 0;
      return -1;
    }
    if (line->len == cap) {
      char *grown;
      int next = cap * 2;
      if (next > MAX_LINE)
        next = MAX_LINE;
      grown = malloc(next);
      if (grown == 0) {
        free(line->data);
        line->data = 0;
        return -1;
      }
      memmove(grown, line->data, line->len);
      free(line->data);
      line->data = grown;
      cap = next;
    }
    line->data[line->len++] = ch;
    if (ch == '\n')
      return 1;
  }
}

static int
equal(struct line *a, struct line *b)
{
  return a->len == b->len && memcmp(a->data, b->data, a->len) == 0;
}

static int
write_all(int fd, const char *buf, int len)
{
  int off = 0;
  while (off < len) {
    int n = write(fd, buf + off, len - off);
    if (n <= 0)
      return -1;
    off += n;
  }
  return 0;
}

static int
show_line(int number, char sign, struct line *line, const char *side)
{
  printf("%d %c ", number, sign);
  if (line->len && write_all(1, line->data, line->len) < 0)
    return -1;
  if (line->len == 0 || line->data[line->len - 1] != '\n') {
    printf("\n");
    printf("\\ No newline at end of file\n");
  }
  if (side)
    printf("  [only in %s]\n", side);
  return 0;
}

int
main(int argc, char *argv[])
{
  int a, b, number = 1, different = 0, status = 0;
  struct stat sa, sb;
  struct reader left_reader, right_reader;

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: diff <file1> <file2>\n");
    printf("Compare two files line by line.\n");
    exit(0);
  }
  if (argc != 3) {
    fprintf(2, "usage: diff <file1> <file2>\n");
    exit(2);
  }
  a = open(argv[1], O_RDONLY);
  if (a < 0) {
    fprintf(2, "diff: cannot open %s\n", argv[1]);
    exit(2);
  }
  b = open(argv[2], O_RDONLY);
  if (b < 0) {
    fprintf(2, "diff: cannot open %s\n", argv[2]);
    close(a);
    exit(2);
  }
  if (fstat(a, &sa) < 0 || fstat(b, &sb) < 0 || sa.type != T_FILE ||
      sb.type != T_FILE) {
    fprintf(2, "diff: both inputs must be regular files\n");
    close(a);
    close(b);
    exit(2);
  }
  left_reader.fd = a;
  left_reader.pos = left_reader.len = 0;
  right_reader.fd = b;
  right_reader.pos = right_reader.len = 0;
  for (;;) {
    struct line left, right;
    int has_left = read_line(&left_reader, &left);
    int has_right = read_line(&right_reader, &right);
    if (has_left < 0 || has_right < 0) {
      fprintf(2, "diff: read error or line exceeds %d bytes\n", MAX_LINE);
      if (has_left > 0)
        free(left.data);
      if (has_right > 0)
        free(right.data);
      status = 2;
      break;
    }
    if (has_left == 0 && has_right == 0)
      break;
    if (has_left && has_right) {
      if (!equal(&left, &right)) {
        different = 1;
        if (show_line(number, '<', &left, 0) < 0 ||
            show_line(number, '>', &right, 0) < 0)
          status = 2;
      }
    } else if (has_left) {
      different = 1;
      if (show_line(number, '<', &left, argv[1]) < 0)
        status = 2;
    } else {
      different = 1;
      if (show_line(number, '>', &right, argv[2]) < 0)
        status = 2;
    }
    if (has_left)
      free(left.data);
    if (has_right)
      free(right.data);
    if (status) {
      fprintf(2, "diff: output error\n");
      break;
    }
    number++;
  }
  close(a);
  close(b);
  if (!different && !status)
    printf("Files are identical\n");
  exit(status ? status : different);
}
