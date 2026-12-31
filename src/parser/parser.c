#include "x.h"
static Token *cur;
static int depth;
static void enter(void) {
  if (++depth > 128)
    error(cur, 4, "nesting limit exceeded");
}
static bool take(int kind) {
  if (cur->kind != kind)
    return false;
  cur = cur->next;
  return true;
}
static Token *need(int kind) {
  Token *t = cur;
  if (!take(kind)) {
    if (kind == NUM)
      error(t, 4, "expected integer literal");
    if (kind == IN)
      error(t, 4, "expected 'in'");
    if (kind == RANGE)
      error(t, 4, "expected '..'");
    if (kind == ID)
      error(t, 4, "expected identifier");
    error(t, 4, "expected '%c'", kind);
  }
  return t;
}
static Type type_expr(void) {
  enter();
  Token *where = cur;
  Type type;
  if (take('*')) {
    type = type_expr();
    if (type == VOID)
      error(where, 3, "pointer to void is unsupported");
    type = pointer_type(type);
  } else if (take('[')) {
    Token *length = need(NUM);
    unsigned long count = strtoul(length->text, NULL, 10);
    if (!count || count > MAX_OBJECT_SIZE)
      error(length, 3, "array length out of range");
    need(']');
    type = array_type(type_expr(), (int)count, where);
  } else {
    type = parse_type(need(ID));
  }
  depth--;
  return type;
}
static Type annotation(void) {
  need(':');
  return type_expr();
}
static int precedence(int op) {
  switch (op) {
  case OR:
    return 1;
  case AND:
    return 2;
  case '|':
    return 3;
  case '^':
    return 4;
  case '&':
    return 5;
  case EQ:
  case NE:
    return 6;
  case '<':
  case '>':
  case LE:
  case GE:
    return 7;
  case SHL:
  case SHR:
    return 8;
  case '+':
  case '-':
    return 9;
  case '*':
  case '/':
  case '%':
    return 10;
  case AS:
    return 11;
  default:
    return 0;
  }
}
static Node *expr(int min) {
  enter();
  Token *t = cur;
  Node *left;
  if (take('(')) {
    left = expr(1);
    need(')');
  } else if (take('-') || take('!') || take('~') || take('&') || take('*')) {
    int op = t->kind;
    if (op == '-')
      op = NEG;
    if (op == '&')
      op = ADDRESS;
    if (op == '*')
      op = LOAD;
    left = node(op, t);
    left->a = expr(12);
    left->depth = left->a->depth + 1;
  } else if (take(ID)) {
    left = node(ID, t);
    if (take('(')) {
      left->kind = CALL;
      Node **arg = &left->a;
      if (!take(')')) {
        do {
          *arg = expr(1);
          if ((*arg)->depth >= left->depth)
            left->depth = (*arg)->depth + 1;
          arg = &(*arg)->next;
        } while (take(','));
        need(')');
      }
    }
  } else if (take(NUM) || take(STRING) || take(CHARACTER) || take(TRUE) ||
             take(FALSE))
    left = node(t->kind, t);
  else
    error(t, 4, "expected expression");
  while (cur->kind == '[' || cur->kind == '.') {
    bool index = take('[');
    Node *selected;
    if (index) {
      selected = node(INDEX, cur);
      selected->b = expr(1);
      need(']');
    } else {
      need('.');
      selected = node(FIELD, need(ID));
    }
    selected->a = left;
    selected->depth = 1 + left->depth;
    if (selected->b && selected->b->depth >= selected->depth)
      selected->depth = 1 + selected->b->depth;
    if (selected->depth > 256)
      error(selected->tok, 4, "expression too deep");
    left = selected;
  }
  while (precedence(cur->kind) >= min) {
    Token *op = cur;
    cur = cur->next;
    Node *bin = node(op->kind, op);
    bin->a = left;
    if (op->kind == AS)
      bin->type = type_expr();
    else
      bin->b = expr(precedence(op->kind) + 1);
    bin->depth = 1 + left->depth;
    if (bin->b && bin->b->depth >= bin->depth)
      bin->depth = 1 + bin->b->depth;
    if (bin->depth > 256)
      error(op, 4, "expression too deep");
    left = bin;
  }
  depth--;
  return left;
}
static Node *decl(int kind) {
  Node *v = node(kind, need(ID));
  v->type = annotation();
  if (kind != VAR || !aggregate(v->type) || cur->kind == '=') {
    need('=');
    v->a = expr(1);
  }
  need(';');
  return v;
}
static Node *block(void);
static Node *statement(void) {
  Token *t = cur;
  Node *n;
  if (take(VAR) || take(CONST))
    return decl(t->kind);
  if (take(FOR)) {
    n = node(FOR, need(ID));
    n->type = annotation();
    need(IN);
    n->a = expr(1);
    need(RANGE);
    n->b = expr(1);
    n->c = block();
    return n;
  }
  if (take(IF) || take(WHILE)) {
    n = node(t->kind, t);
    n->a = expr(1);
    n->b = block();
    if (n->kind == IF && take(ELSE)) {
      if (cur->kind == IF) {
        enter();
        n->c = node(BLOCK, cur);
        n->c->a = statement();
        depth--;
      } else {
        n->c = block();
      }
    }
    return n;
  }
  if (cur->kind == '{')
    return block();
  if (take(BREAK) || take(CONTINUE)) {
    n = node(t->kind, t);
  } else if (take(RETURN)) {
    n = node(RETURN, t);
    if (cur->kind != ';')
      n->a = expr(1);
  } else {
    n = expr(1);
    if (take('=')) {
      Node *assignment = node(SET, t);
      assignment->b = n;
      assignment->a = expr(1);
      n = assignment;
    } else if (n->kind != CALL)
      error(t, 4, "expected assignment or function call");
  }
  need(';');
  return n;
}
static Node *block(void) {
  enter();
  Node *n = node(BLOCK, need('{'));
  Node **tail = &n->a;
  while (!take('}')) {
    if (cur->kind == END)
      error(cur, 4, "expected '}'");
    *tail = statement();
    tail = &(*tail)->next;
  }
  depth--;
  return n;
}
Node *parse(Token *tokens, ImportLoader import) {
  Token *saved = cur;
  cur = tokens;
  Node *head = NULL, **tail = &head;
  while (cur->kind != END) {
    if (take(IMPORT)) {
      if (!import || cur->kind != STRING)
        error(cur, 4, "expected an import path string");
      Token *path = need(STRING);
      need(';');
      *tail = import(path);
      while (*tail)
        tail = &(*tail)->next;
      continue;
    }
    if (take(STRUCT)) {
      Token *name = need(ID);
      Type type = declare_struct(name);
      need('{');
      Node *fields = NULL, **field = &fields;
      while (!take('}')) {
        *field = node(FIELD, need(ID));
        (*field)->type = annotation();
        need(';');
        field = &(*field)->next;
      }
      define_struct(type, fields, name);
      continue;
    } else if (take(CONST))
      *tail = decl(CONST);
    else if (cur->kind == FUNC || cur->kind == EXTERN) {
      bool external = take(EXTERN);
      if (!take(FUNC))
        error(cur, 4, "expected 'func' after 'extern'");
      Node *fn = node(FUNC, need(ID));
      need('(');
      Node **p = &fn->a;
      if (!take(')')) {
        do {
          *p = node(PARAM, need(ID));
          (*p)->type = annotation();
          p = &(*p)->next;
        } while (take(','));
        need(')');
      }
      fn->type = annotation();
      fn->external = external;
      if (external)
        need(';');
      else
        fn->b = block();
      *tail = fn;
    } else
      error(cur, 4, "expected 'func', 'extern', 'const', 'struct' or 'import'");
    tail = &(*tail)->next;
  }
  cur = saved;
  return head;
}
