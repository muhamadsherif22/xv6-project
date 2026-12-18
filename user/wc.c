#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BUFSIZE 512

struct counts {
  int lines;
  int words;
  int characters;
  int longest;
};

// Count UTF-8 code points. Each byte of an invalid or incomplete sequence
// counts as one character.
struct utf8 {
  int remaining;
  int pending;
  int minimum;
  int maximum;
};

static int
character_count(struct utf8 *u, int ch)
{
  int count = 0;

  if (u->remaining) {
    if (ch >= u->minimum && ch <= u->maximum) {
      u->pending++;
      u->remaining--;
      u->minimum = 0x80;
      u->maximum = 0xbf;
      if (u->remaining == 0) {
        u->pending = 0;
        return 1;
      }
      return 0;
    }
    count = u->pending;
    u->remaining = u->pending = 0;
  }

  if (ch >= 0xc2 && ch <= 0xf4) {
    u->remaining = ch < 0xe0 ? 1 : (ch < 0xf0 ? 2 : 3);
    u->pending = 1;
    u->minimum = ch == 0xe0 ? 0xa0 : (ch == 0xf0 ? 0x90 : 0x80);
    u->maximum = ch == 0xed ? 0x9f : (ch == 0xf4 ? 0x8f : 0xbf);
    return count;
  }
  return count + 1;
}

static int
space(int c)
{
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' ||
         c == '\v';
}

static int
scan(int fd, struct counts *c)
{
  char buf[BUFSIZE];
  int n, i, inword = 0, current = 0;
  struct utf8 utf8 = {0};

  c->lines = c->words = c->characters = c->longest = 0;
  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    for (i = 0; i < n; i++) {
      int ch = (uchar)buf[i];
      int count = character_count(&utf8, ch);
      c->characters += count;
      if (ch == '\n') {
        current += count - 1;
        c->lines++;
        if (current > c->longest)
          c->longest = current;
        current = 0;
      } else {
        current += count;
      }
      if (space(ch)) {
        inword = 0;
      } else if (!inword) {
        c->words++;
        inword = 1;
      }
    }
  }
  if (n < 0)
    return -1;
  c->characters += utf8.pending;
  current += utf8.pending;
  if (current > c->longest)
    c->longest = current;
  return 0;
}

static void
print_counts(struct counts *c, int lines, int words, int characters,
             int longest, const char *name)
{
  int first = 1;
#define FIELD(enabled, value)                                                  \
  do {                                                                         \
    if (enabled) {                                                             \
      if (!first)                                                              \
        printf(" ");                                                           \
      printf("%d", value);                                                     \
      first = 0;                                                               \
    }                                                                          \
  } while (0)
  FIELD(lines, c->lines);
  FIELD(words, c->words);
  FIELD(characters, c->characters);
  FIELD(longest, c->longest);
  if (name) {
    if (!first)
      printf(" ");
    printf("%s", name);
  }
  printf("\n");
#undef FIELD
}

int
main(int argc, char *argv[])
{
  int lines = 0, words = 0, characters = 0, longest = 0;
  int errors = 0, input_files, i, j;
  struct counts total = {0, 0, 0, 0};

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    printf("usage: wc [-l] [-w] [-c] [-L] [file ...]\n");
    printf("Count lines, words, characters, and longest line length.\n");
    exit(0);
  }

  for (i = 1; i < argc && argv[i][0] == '-'; i++) {
    if (strcmp(argv[i], "--") == 0) {
      i++;
      break;
    }
    if (argv[i][1] == 0) {
      break; // A single dash names standard input.
    }
    for (j = 1; argv[i][j]; j++) {
      switch (argv[i][j]) {
      case 'l':
        lines = 1;
        break;
      case 'w':
        words = 1;
        break;
      case 'c':
        characters = 1;
        break;
      case 'L':
        longest = 1;
        break;
      default:
        fprintf(2, "wc: unknown option -%c\n", argv[i][j]);
        exit(1);
      }
    }
  }
  if (!lines && !words && !characters && !longest)
    lines = words = characters = 1;

  if (i == argc) {
    struct counts c;
    if (scan(0, &c) < 0) {
      fprintf(2, "wc: read error on standard input\n");
      exit(1);
    }
    print_counts(&c, lines, words, characters, longest, 0);
    exit(0);
  }

  input_files = argc - i;
  for (; i < argc; i++) {
    int from_stdin = strcmp(argv[i], "-") == 0;
    int fd = from_stdin ? 0 : open(argv[i], O_RDONLY);
    struct counts c;
    if (fd < 0) {
      fprintf(2, "wc: cannot open %s\n", argv[i]);
      errors = 1;
      continue;
    }
    if (scan(fd, &c) < 0) {
      fprintf(2, "wc: read error on %s\n", argv[i]);
      errors = 1;
      if (!from_stdin)
        close(fd);
      continue;
    }
    if (!from_stdin)
      close(fd);
    print_counts(&c, lines, words, characters, longest, argv[i]);
    total.lines += c.lines;
    total.words += c.words;
    total.characters += c.characters;
    if (c.longest > total.longest)
      total.longest = c.longest;
  }
  if (input_files > 1) {
    print_counts(&total, lines, words, characters, longest, "total");
  }
  exit(errors ? 1 : 0);
}
