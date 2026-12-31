#include "x.h"
#include <errno.h>
typedef struct Symbol {
  Node *decl;
  struct Symbol *next;
} Symbol;
static Symbol *env;
static Node *function;
static int loop_depth;
static Target target;
static bool named(Node *n, const char *s) { return !strcmp(n->tok->text, s); }
static void bind(Node *n, Symbol *boundary) {
  if (named(n, "print") || named(n, "exit"))
    error(n->tok, 5, "reserved built-in name");
  if (n->kind != FUNC && n->type == VOID)
    error(n->tok, 5, "void cannot store a value");
  for (Symbol *s = env; s != boundary; s = s->next)
    if (named(s->decl, n->tok->text))
      error(n->tok, 5, "duplicate declaration of '%s'", n->tok->text);
  Symbol *s = allocx(sizeof *s);
  s->decl = n;
  s->next = env;
  env = s;
}
static Node *find(Node *n) {
  for (Symbol *s = env; s; s = s->next)
    if (named(s->decl, n->tok->text))
      return s->decl;
  return NULL;
}
static Node *resolve(Node *n) {
  Node *decl = find(n);
  if (decl)
    return decl;
  error(n->tok, 5, "unknown name '%s'", n->tok->text);
}
static Type check(Node *n, Type want);
static Type call(Node *n) {
  Node *arg = n->a;
  const Builtin *built = builtin(n->tok->text);
  if (built && !find(n)) {
    if (target != X86_64_LINUX && !freestanding_builtin(built))
      error(n->tok, 5, "'%s' requires the Linux runtime", built->name);
    size_t count = 0;
    for (Node *p = arg; p; p = p->next)
      ++count;
    if (count != built->arity) {
      if (built->arity == 1)
        error(n->tok, 5, "expected one argument");
      error(n->tok, 5, "expected %zu arguments", built->arity);
    }
    for (size_t i = 0; i < count; ++i, arg = arg->next) {
      Type want = built->args[i];
      if (want == BUILTIN_BYTE_BUFFER)
        want = pointer_type(U8);
      Type type = check(arg, want);
      if (built->args[i] == UNKNOWN && (type == VOID || pointee(type)))
        error(arg->tok, 1, "cannot print %s", typename_x(type));
    }
    return built->result;
  }
  Node *fn = n->ref = resolve(n);
  if (fn->kind != FUNC)
    error(n->tok, 5, "expected a function");
  Node *p = fn->a;
  for (; arg && p; arg = arg->next, p = p->next)
    check(arg, p->type);
  if (arg || p)
    error(n->tok, 5, "wrong number of arguments to '%s'", n->tok->text);
  return fn->type;
}
static Type number(Node *n, Type want, bool negative) {
  Type t = integer(want) ? want : I32;
  errno = 0;
  uint64_t v = strtoull(n->tok->text, NULL, 10);
  uint64_t max = UINT64_MAX >> (64 - bits(t));
  if (signed_type(t))
    max = (max >> 1) + (negative ? 1u : 0u);
  if (errno || v > max || (negative && !signed_type(t)))
    error(n->tok, 1, "literal out of range for %s", typename_x(t));
  n->value = v;
  return t;
}
static bool arithmetic(int k) {
  return k == '+' || k == '-' || k == '*' || k == '/' || k == '%' || k == '&' ||
         k == '|' || k == '^' || k == SHL || k == SHR;
}
static Type writable(Node *n);
static Type hint(Node *n) {
  if (n->kind == AS)
    return n->type;
  if (n->kind == CALL) {
    const Builtin *built = builtin(n->tok->text);
    Node *decl = find(n);
    return !decl && built ? built->result : resolve(n)->type;
  }
  if (n->kind == ID)
    return resolve(n)->type;
  if (n->kind == LOAD || n->kind == FIELD || n->kind == INDEX)
    return writable(n);
  if (n->kind == NEG || n->kind == '~')
    return hint(n->a);
  if (arithmetic(n->kind)) {
    Type t = hint(n->a);
    return t ? t : hint(n->b);
  }
  return UNKNOWN;
}
static Type writable(Node *n) {
  if (n->kind == ID) {
    n->ref = resolve(n);
    if (n->ref->kind == VAR)
      return n->type = n->ref->type;
  }
  if (n->type)
    return n->type;
  if (n->kind == LOAD) {
    Type t = pointee(check(n->a, UNKNOWN));
    if (!t)
      error(n->tok, 1, "expected a pointer to dereference");
    return n->type = t;
  }
  if (n->kind == FIELD) {
    n->ref = lookup_field(writable(n->a), n->tok);
    return n->type = n->ref->type;
  }
  if (n->kind == INDEX) {
    Type array = writable(n->a);
    Type item = array_item(array);
    if (!item)
      error(n->tok, 1, "indexing requires an array");
    Type index = check(n->b, UNKNOWN);
    if (!integer(index))
      error(n->b->tok, 1, "index must be an integer");
    return n->type = item;
  }
  error(n->tok, 5, "expected a mutable variable or dereference");
}
static Type infer(Node *n, Type want) {
  switch (n->kind) {
  case NUM:
    return number(n, want, false);
  case CHARACTER:
    n->value = (unsigned char)n->tok->text[0];
    return CHAR;
  case STRING:
    return STR;
  case TRUE:
  case FALSE:
    n->value = n->kind == TRUE;
    return BOOL;
  case ID:
    n->ref = resolve(n);
    if (n->ref->kind == FUNC)
      error(n->tok, 5, "function requires a call");
    return n->ref->type;
  case CALL:
    return call(n);
  case ADDRESS:
    return pointer_type(writable(n->a));
  case LOAD:
  case FIELD:
  case INDEX:
    return writable(n);
  case NEG: {
    Type t = n->a->kind == NUM ? (n->a->type = number(n->a, want, true))
                               : check(n->a, want);
    if (!signed_type(t))
      error(n->tok, 1, "expected signed integer");
    return t;
  }
  case AS: {
    Type from = check(n->a, UNKNOWN);
    if ((!integer(from) && from != CHAR) ||
        (!integer(n->type) && n->type != CHAR))
      error(n->tok, 1, "conversion requires integer or char types");
    return n->type;
  }
  case '~': {
    Type t = check(n->a, want);
    if (!integer(t))
      error(n->tok, 1, "expected integer operand");
    return t;
  }
  case '!':
    check(n->a, BOOL);
    return BOOL;
  case AND:
  case OR:
    check(n->a, BOOL);
    check(n->b, BOOL);
    return BOOL;
  default: {
    bool math = arithmetic(n->kind);
    Type t = math && integer(want) ? want : hint(n->a);
    if (!t)
      t = hint(n->b);
    t = check(n->a, integer(t) ? t : UNKNOWN);
    check(n->b, t);
    if (!integer(t) && !((n->kind == EQ || n->kind == NE) &&
                         (t == BOOL || t == CHAR || pointee(t))))
      error(n->tok, 1, "invalid operator for %s", typename_x(t));
    return math ? t : BOOL;
  }
  }
}
static Type check(Node *n, Type want) {
  n->type = infer(n, want);
  if (aggregate(n->type))
    error(n->tok, 1, "aggregate values require an address");
  if (want && n->type != want)
    error(n->tok, 1, "incompatible types. Expected %s, found %s.",
          typename_x(want), typename_x(n->type));
  return n->type;
}
static void allocate_slots(Node *n, int slots) {
  function->slot += slots;
  if (function->slot > MAX_OBJECT_SIZE / 8)
    error(n->tok, 5, "function locals exceed 1 MiB");
}
static bool body(Node *block, Symbol *boundary) {
  Symbol *saved = env;
  bool returns = false;
  for (Node *n = block->a; n; n = n->next) {
    switch (n->kind) {
    case CONST:
    case VAR:
      if (n->a)
        check(n->a, n->type);
      bind(n, boundary);
      int slots = (type_size(n->type) + 7) / 8;
      allocate_slots(n, slots);
      n->slot = function->slot;
      break;
    case SET: {
      Type type = writable(n->b);
      if (aggregate(type))
        error(n->tok, 1, "aggregate assignment is unsupported");
      check(n->a, type);
      break;
    }
    case RETURN:
      if (!n->a && function->type != VOID)
        error(n->tok, 1, "missing return value");
      if (n->a)
        check(n->a, function->type);
      returns = true;
      break;
    case CALL:
      check(n, UNKNOWN);
      if (named(n, "exit"))
        returns = true;
      break;
    case BREAK:
    case CONTINUE:
      if (!loop_depth)
        error(n->tok, 5, "'%s' requires an enclosing loop", n->tok->text);
      break;
    case BLOCK:
      returns |= body(n, env);
      break;
    case FOR: {
      if (!integer(n->type))
        error(n->tok, 1, "range variable must have an integer type");
      check(n->a, n->type);
      check(n->b, n->type);
      allocate_slots(n, 2);
      n->slot = function->slot - 1;
      Symbol *outer = env;
      bind(n, outer);
      ++loop_depth;
      body(n->c, outer);
      --loop_depth;
      env = outer;
      break;
    }
    case IF:
    case WHILE: {
      check(n->a, BOOL);
      if (n->kind == WHILE)
        ++loop_depth;
      bool yes = body(n->b, env);
      if (n->kind == WHILE)
        --loop_depth;
      if (n->c)
        returns |= body(n->c, env) && yes;
      break;
    }
    }
  }
  env = saved;
  return returns;
}
static void check_foreign_type(Type type, Token *at) {
  while (pointee(type))
    type = pointee(type);
  if (type == STR || aggregate(type))
    error(at, 1, "foreign signatures require scalar C-compatible types");
}
static bool conflicts_with_output_symbol(Node *program, const char *name) {
  if (strncmp(name, "x_", 2))
    return false;
  if (target == X86_64_TARNIX)
    return !strncmp(name, "x_module_", 9);
  for (Node *n = program; n; n = n->next)
    if (n->kind == FUNC && !n->external && !strcmp(n->tok->text, name + 2))
      return true;
  return false;
}

void analyze(Node *program, bool require_entry, Target requested_target) {
  target = requested_target;
  env = NULL;
  Node *entry = NULL, *module_init = NULL;
  for (Node *n = program; n; n = n->next) {
    bind(n, NULL);
    if (aggregate(n->type))
      error(n->tok, 1, "aggregate must be passed by pointer");
    if (n->external) {
      const char *name = n->tok->text;
      if (conflicts_with_output_symbol(program, name) ||
          !strncmp(name, "__xrt_", 6) || !strncmp(name, "__xmod_", 7) ||
          !strcmp(name, "_start"))
        error(n->tok, 5, "foreign name conflicts with a compiler symbol");
      check_foreign_type(n->type, n->tok);
    }
    if (named(n, "module_init"))
      module_init = n;
    if (named(n, "main"))
      entry = n;
    if (n->kind == CONST) {
      int k = n->a->kind;
      if (!(k == NUM || k == TRUE || k == FALSE || k == CHARACTER ||
            k == STRING || (k == NEG && n->a->a->kind == NUM)))
        error(n->tok, 5, "global constant requires a literal");
      check(n->a, n->type);
    }
  }
  if (target == X86_64_LINUX &&
      ((!entry && require_entry) ||
       (entry && (entry->kind != FUNC || entry->type != I32 || entry->a ||
                  entry->external))))
    error(entry ? entry->tok : program->tok, 5, "expected func main(): i32");
  if (target == X86_64_TARNIX &&
      (!module_init || module_init->kind != FUNC || module_init->external ||
       module_init->a || module_init->type != BOOL))
    error(module_init ? module_init->tok : program->tok, 5,
          "expected func module_init(): bool for Tarnix ABI 1");
  Symbol *globals = env;
  for (Node *fn = program; fn; fn = fn->next)
    if (fn->kind == FUNC) {
      function = fn;
      for (Node *p = fn->a; p; p = p->next) {
        bind(p, globals);
        if (fn->external)
          check_foreign_type(p->type, p->tok);
        if (aggregate(p->type))
          error(p->tok, 1, "aggregate must be passed by pointer");
        p->slot = ++fn->slot;
      }
      if (!fn->external && !body(fn->b, globals) && fn->type != VOID)
        error(fn->tok, 5, "function may finish without returning a value");
      env = globals;
    }
}
