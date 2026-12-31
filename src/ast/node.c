#include "z.h"
Node *node(int kind, Token *tok) {
  Node *n = allocz(sizeof *n);
  n->kind = kind;
  n->tok = tok;
  return n;
}
