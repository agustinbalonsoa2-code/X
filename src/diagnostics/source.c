#include "z.h"
#include <stdarg.h>
#include <stddef.h>
_Noreturn void error(Token *t, int code, const char *fmt, ...) {
  const char *source = t->source->text;
  size_t line = 1, start = 0;
  for (size_t i = 0; i < t->pos; i++)
    if (source[i] == '\n') {
      line++;
      start = i + 1;
    }
  fprintf(stderr, "error[Z%04d]: ", code);
  va_list args;
  va_start(args, fmt);
  vfprintf(stderr, fmt, args);
  va_end(args);
  fprintf(stderr, "\n --> %s:%zu:%zu\n  |\n%zu | %.*s\n", t->source->path, line,
          t->pos - start + 1, line, (int)strcspn(source + start, "\n"),
          source + start);
  fprintf(stderr, "%*s | ", snprintf(NULL, 0, "%zu", line), "");
  for (size_t i = start; i < t->pos; i++)
    fputc(source[i] == '\t' ? '\t' : ' ', stderr);
  fputs("^\n", stderr);
  exit(1);
}
Source *read_source(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) {
    perror(path);
    exit(1);
  }
  size_t limit = 1024 * 1024;
  char *s = calloc(limit + 2, 1);
  if (!s) {
    perror("calloc");
    exit(1);
  }
  size_t n = fread(s, 1, limit + 1, f);
  if (ferror(f) || fclose(f)) {
    perror(path);
    exit(1);
  }
  if (n > limit) {
    fprintf(stderr, "%s: source exceeds 1 MiB\n", path);
    exit(1);
  }
  Source *unit = allocz(sizeof *unit);
  *unit = (Source){path, s, n};
  char *zero = memchr(s, 0, n);
  if (zero)
    error(&(Token){.pos = (size_t)(zero - s), .source = unit}, 2,
          "unexpected NUL byte");
  return unit;
}
