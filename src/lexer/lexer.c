#include "z.h"
#include <ctype.h>
static int keyword(const char *s) {
  static const struct {
    const char *name;
    int kind;
  } keywords[] = {{"func", FUNC},     {"var", VAR},
                  {"const", CONST},   {"if", IF},
                  {"else", ELSE},     {"while", WHILE},
                  {"return", RETURN}, {"true", TRUE},
                  {"false", FALSE},   {"struct", STRUCT},
                  {"import", IMPORT}, {"extern", EXTERN},
                  {"break", BREAK},   {"continue", CONTINUE},
                  {"for", FOR},       {"in", IN},
                  {"as", AS}};
  for (size_t i = 0; i < sizeof keywords / sizeof *keywords; i++)
    if (!strcmp(s, keywords[i].name))
      return keywords[i].kind;
  return ID;
}
static Token *scan(const Source *source, size_t *cursor) {
  const char *s = source->text;
  size_t i = *cursor;
  Token *t = allocz(sizeof *t);
  t->source = source;
  for (;;) {
    while (isspace((unsigned char)s[i]))
      i++;
    t->pos = i;
    if (!strncmp(s + i, "//", 2))
      i += strcspn(s + i, "\n");
    else if (!strncmp(s + i, "/*", 2)) {
      const char *end = strstr(s + i + 2, "*/");
      if (!end)
        error(t, 2, "unterminated comment");
      i = (size_t)(end - s) + 2;
    } else
      break;
  }
  int c = (unsigned char)s[i++];
  if (!c) {
    t->kind = END;
    t->text = "";
    return t;
  }
  if (isalpha(c) || c == '_') {
    while (isalnum((unsigned char)s[i]) || s[i] == '_')
      i++;
    t->kind = ID;
  } else if (isdigit(c)) {
    while (isdigit((unsigned char)s[i]))
      i++;
    t->kind = NUM;
  } else if (c == '"' || c == 39) {
    t->kind = c == '"' ? STRING : CHARACTER;
    while (s[i] != c) {
      if (!s[i] || s[i] == '\n')
        error(t, 2, "unterminated literal");
      if (s[i] == '\\') {
        i++;
        if (!s[i] || !strchr("nrt0\\\"'", s[i]))
          error(t, 2, "invalid escape");
      }
      i++;
    }
    i++;
  } else {
    static const char *pairs[] = {
        "==", "!=", "<=", ">=", "&&", "||", "<<", ">>"};
    t->kind = c;
    for (int j = 0; j <= SHR - EQ; j++)
      if (!strncmp(s + t->pos, pairs[j], 2)) {
        t->kind = EQ + j;
        i++;
        break;
      }
    if (c == '.' && s[i] == '.') {
      t->kind = RANGE;
      ++i;
    }
    if (t->kind == c && !strchr("(){}[]:;.,+-*/%!=<>&|^~", c))
      error(t, 2, "unexpected character");
  }
  size_t n = i - t->pos;
  if (n > 4096)
    error(t, 2, "token exceeds 4096 bytes");
  if (t->kind == ID && n > 255)
    error(t, 2, "identifier exceeds 255 bytes");
  t->text = allocz(n + 1);
  if (t->kind == STRING || t->kind == CHARACTER) {
    for (size_t j = t->pos + 1; j < i - 1; j++) {
      char ch = s[j];
      if (ch == '\\') {
        ch = s[++j];
        switch (ch) {
        case 'n':
          ch = '\n';
          break;
        case 'r':
          ch = '\r';
          break;
        case 't':
          ch = '\t';
          break;
        case '0':
          ch = 0;
          break;
        }
      }
      t->text[t->len++] = ch;
    }
    if (t->kind == CHARACTER && t->len != 1)
      error(t, 2, "expected one byte in char literal");
  } else {
    memcpy(t->text, s + t->pos, n);
    t->len = n;
    if (t->kind == ID)
      t->kind = keyword(t->text);
  }
  *cursor = i;
  return t;
}
Token *tokenize(const Source *source) {
  Token head = {0}, *tail = &head;
  size_t i = 0;
  do {
    tail = tail->next = scan(source, &i);
  } while (tail->kind != END);
  return head.next;
}
