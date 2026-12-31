#include "x.h"
Node *node(int kind, Token *tok) {
  Node *n = allocx(sizeof *n);
  n->kind = kind;
  n->tok = tok;
  return n;
}
