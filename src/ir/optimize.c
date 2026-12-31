#include "x.h"

static bool literal(const Node *n) {
  return n && (n->kind == NUM || n->kind == TRUE || n->kind == FALSE ||
               n->kind == CHARACTER);
}

static uint64_t normalize_value(uint64_t value, Type type) {
  unsigned width = (unsigned)bits(type);
  uint64_t mask = UINT64_MAX >> (64 - width);
  value &= mask;
  if (signed_type(type) && (value >> (width - 1)))
    value |= ~mask;
  return value;
}

// The typed tree has already been checked, including any skipped operand.
static void fold(Node *n) {
  if (!n || literal(n))
    return;
  if (n->kind == CALL) {
    for (Node *arg = n->a; arg; arg = arg->next)
      fold(arg);
    return;
  }
  fold(n->a);
  fold(n->b);
  if (!literal(n->a))
    return;
  uint64_t a = normalize_value(n->a->value, n->a->type);
  uint64_t b = literal(n->b) ? normalize_value(n->b->value, n->b->type) : 0;
  bool binary = literal(n->b);
  uint64_t value;
  switch (n->kind) {
  case AS:
    value = a;
    break;
  case NEG:
    value = 0 - a;
    break;
  case '!':
    value = !a;
    break;
  case '~':
    value = ~a;
    break;
  case AND:
    if (a && !binary)
      return;
    value = a && b;
    break;
  case OR:
    if (!a && !binary)
      return;
    value = a || b;
    break;
  default: {
    if (!binary)
      return;
    uint64_t sign = signed_type(n->a->type) ? UINT64_C(1) << 63 : 0;
    switch (n->kind) {
    case '+':
      value = a + b;
      break;
    case '-':
      value = a - b;
      break;
    case '*':
      value = a * b;
      break;
    case '&':
      value = a & b;
      break;
    case '|':
      value = a | b;
      break;
    case '^':
      value = a ^ b;
      break;
    case EQ:
      value = a == b;
      break;
    case NE:
      value = a != b;
      break;
    case '<':
      value = (a ^ sign) < (b ^ sign);
      break;
    case '>':
      value = (a ^ sign) > (b ^ sign);
      break;
    case LE:
      value = (a ^ sign) <= (b ^ sign);
      break;
    case GE:
      value = (a ^ sign) >= (b ^ sign);
      break;
    default:
      return;
    }
  }
  }
  n->kind = NUM;
  n->value = normalize_value(value, n->type);
  n->a = n->b = NULL;
}

static void block(Node *body) {
  for (Node *n = body->a; n; n = n->next) {
    switch (n->kind) {
    case BLOCK:
      block(n);
      break;
    case FOR:
      fold(n->a);
      fold(n->b);
      block(n->c);
      break;
    case IF:
    case WHILE:
      fold(n->a);
      block(n->b);
      if (n->c)
        block(n->c);
      break;
    case RETURN:
    case VAR:
    case CONST:
    case SET:
      fold(n->a);
      break;
    case CALL:
      fold(n);
      break;
    }
  }
}
void optimize(Node *program) {
  for (Node *n = program; n; n = n->next) {
    if (n->kind == FUNC && n->b)
      block(n->b);
    if (n->kind == CONST)
      fold(n->a);
  }
}
