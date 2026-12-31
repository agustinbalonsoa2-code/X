#include "x.h"
static Inst *tail;
static int label, peak;
static Inst *emit(int op, Type t, int dst, int x, int y) {
  Inst *i = allocx(sizeof *i);
  i->op = op;
  i->type = t;
  i->dst = dst;
  i->x = x;
  i->y = y;
  tail = tail->next = i;
  return i;
}
// Each expression owns temporary slots starting at d. Calls stage arguments
// in consecutive slots, preserving left-to-right evaluation for nested calls.
static void value(Node *n, int d);
static void address(Node *n, int d) {
  if (d > peak)
    peak = d;
  switch (n->kind) {
  case ID:
    emit(ADDRESS, n->type, d, n->ref->slot, 0);
    break;
  case LOAD:
    value(n->a, d);
    break;
  case FIELD:
    address(n->a, d);
    emit(FIELD, n->type, d, d, n->ref->slot);
    break;
  case INDEX:
    address(n->a, d);
    value(n->b, d + 1);
    emit(INDEX, n->type, d, d, d + 1)->value =
        (uint64_t)array_length(n->a->type);
    break;
  default:
    abort();
  }
}
static void value(Node *n, int d) {
  if (d > peak)
    peak = d;
  switch (n->kind) {
  case NUM:
  case CHARACTER:
  case TRUE:
  case FALSE:
    emit(NUM, n->type, d, 0, 0)->value = n->value;
    break;
  case STRING:
    emit(STRING, STR, d, ++label, 0)->token = n->tok;
    break;
  case ID:
    if (n->ref->slot)
      emit(MOVE, n->type, d, n->ref->slot, 0);
    else
      value(n->ref->a, d);
    break;
  case ADDRESS:
    address(n->a, d);
    break;
  case LOAD:
  case FIELD:
  case INDEX:
    address(n, d);
    emit(LOAD, n->type, d, d, 0);
    break;
  case CALL: {
    int count = 0;
    for (Node *a = n->a; a; a = a->next)
      value(a, d + count++);
    int op = !n->ref ? BUILTIN_CALL : n->ref->external ? FOREIGN_CALL : CALL;
    emit(op, n->type, d, count, n->a ? n->a->type : 0)->token = n->tok;
    break;
  }
  case AND:
  case OR: {
    int end = ++label;
    value(n->a, d);
    emit(n->kind == AND ? JZ : JNZ, BOOL, end, d, 0);
    value(n->b, d);
    emit(LABEL, VOID, end, 0, 0);
    break;
  }
  case AS:
  case '~':
  case '!':
  case NEG:
    value(n->a, d);
    emit(n->kind, n->type, d, d, 0);
    break;
  default:
    value(n->a, d);
    value(n->b, d + 1);
    emit(n->kind, n->a->type, d, d, d + 1);
  }
}
typedef struct {
  int next, end;
} LoopLabels;
static void lower_body(Node *b, int d, LoopLabels loop) {
  for (Node *n = b->a; n; n = n->next) {
    switch (n->kind) {
    case BLOCK:
      lower_body(n, d, loop);
      break;
    case VAR:
    case CONST:
      if (!n->a)
        emit(ZERO, n->type, n->slot, 0, 0);
      else {
        value(n->a, d);
        emit(MOVE, n->a->type, n->slot, d, 0);
      }
      break;
    case SET:
      address(n->b, d);
      value(n->a, d + 1);
      emit(STORE, n->b->type, 0, d, d + 1);
      break;
    case CALL:
      value(n, d);
      break;
    case BREAK:
    case CONTINUE:
      emit(JUMP, VOID, n->kind == BREAK ? loop.end : loop.next, 0, 0);
      break;
    case RETURN:
      if (n->a)
        value(n->a, d);
      emit(RETURN, n->a ? n->a->type : VOID, 0, n->a ? d : 0, 0);
      break;
    case FOR: {
      int test = ++label, step = ++label, end = ++label;
      int counter = n->slot, limit = counter + 1;
      value(n->a, d);
      emit(MOVE, n->type, counter, d, 0);
      value(n->b, d);
      emit(MOVE, n->type, limit, d, 0);
      emit(LABEL, VOID, test, 0, 0);
      emit('<', n->type, d, counter, limit);
      emit(JZ, BOOL, end, d, 0);
      lower_body(n->c, d, (LoopLabels){step, end});
      emit(LABEL, VOID, step, 0, 0);
      emit(NUM, n->type, d, 0, 0)->value = 1;
      emit('+', n->type, counter, counter, d);
      emit(JUMP, VOID, test, 0, 0);
      emit(LABEL, VOID, end, 0, 0);
      break;
    }
    case IF:
    case WHILE: {
      int start = ++label, other = ++label, end = ++label;
      if (n->kind == WHILE)
        emit(LABEL, VOID, start, 0, 0);
      value(n->a, d);
      emit(JZ, BOOL, other, d, 0);
      lower_body(n->b, d, n->kind == WHILE ? (LoopLabels){start, other} : loop);
      if (n->kind == WHILE)
        emit(JUMP, VOID, start, 0, 0);
      if (n->c)
        emit(JUMP, VOID, end, 0, 0);
      emit(LABEL, VOID, other, 0, 0);
      if (n->c) {
        lower_body(n->c, d, loop);
        emit(LABEL, VOID, end, 0, 0);
      }
      break;
    }
    }
  }
}
Inst *lower(Node *program) {
  Inst *head = allocx(sizeof *head);
  tail = head;
  label = 0;
  for (Node *fn = program; fn; fn = fn->next)
    if (fn->kind == FUNC && !fn->external) {
      Inst *frame = emit(FRAME, fn->type, 0, 0, 0);
      frame->token = fn->tok;
      peak = fn->slot;
      for (Node *p = fn->a; p; p = p->next)
        emit(PARAM, p->type, p->slot, p->slot - 1, 0);
      lower_body(fn->b, peak + 1, (LoopLabels){0});
      frame->dst = peak;
      if (fn->type == VOID)
        emit(RETURN, VOID, 0, 0, 0);
    }
  return head->next;
}
