#include "x.h"

static const char *names[] = {"unknown", "i8",   "i16",  "i32", "i64",
                              "u8",      "u16",  "u32",  "u64", "isize",
                              "usize",   "bool", "char", "str", "void"};
typedef enum { POINTER_TYPE, ARRAY_TYPE, STRUCT_TYPE } CompoundKind;
typedef struct Compound {
  Type id, item;
  CompoundKind kind;
  int length, size, alignment;
  const char *name;
  Node *fields;
  struct Compound *next;
} Compound;

static Compound *compounds;
static Type last_id = VOID;
static Compound *info(Type type) {
  if (type <= VOID)
    return NULL;
  Compound *p = compounds;
  while (p->id != type)
    p = p->next;
  return p;
}
static Compound *compound(CompoundKind kind) {
  Compound *p = allocx(sizeof *p);
  p->id = ++last_id;
  p->kind = kind;
  p->next = compounds;
  compounds = p;
  return p;
}
const char *typename_x(Type type) {
  Compound *p = info(type);
  return p ? p->name : names[type];
}
Type pointee(Type type) {
  Compound *p = info(type);
  return p && p->kind == POINTER_TYPE ? p->item : UNKNOWN;
}
Type array_item(Type type) {
  Compound *p = info(type);
  return p && p->kind == ARRAY_TYPE ? p->item : UNKNOWN;
}
int array_length(Type type) { return info(type)->length; }
bool aggregate(Type type) {
  Compound *p = info(type);
  return p && p->kind != POINTER_TYPE;
}
Type pointer_type(Type item) {
  for (Compound *p = compounds; p; p = p->next)
    if (p->kind == POINTER_TYPE && p->item == item)
      return p->id;
  const char *target = typename_x(item);
  char *name = allocx(strlen(target) + 2);
  name[0] = '*';
  strcpy(name + 1, target);
  Compound *p = compound(POINTER_TYPE);
  p->name = name;
  p->item = item;
  p->size = p->alignment = 8;
  return p->id;
}
int type_size(Type type) {
  Compound *p = info(type);
  return p ? p->size : type == VOID ? 0 : bits(type) / 8;
}
static int alignment(Type type) {
  Compound *p = info(type);
  return p ? p->alignment : type_size(type);
}
Type array_type(Type item, int length, Token *where) {
  int size = type_size(item);
  if (!size)
    error(where, 3, "array element requires a complete value type");
  if (length > MAX_OBJECT_SIZE / size)
    error(where, 3, "array is too large");
  for (Compound *p = compounds; p; p = p->next)
    if (p->kind == ARRAY_TYPE && p->item == item && p->length == length)
      return p->id;
  const char *element = typename_x(item);
  size_t capacity = strlen(element) + 16;
  char *name = allocx(capacity);
  snprintf(name, capacity, "[%d]%s", length, element);
  Compound *p = compound(ARRAY_TYPE);
  p->item = item;
  p->name = name;
  p->length = length;
  p->size = size * length;
  p->alignment = alignment(item);
  return p->id;
}
static Type named_type(const char *name) {
  for (Type type = I8; type <= VOID; ++type)
    if (!strcmp(names[type], name))
      return type;
  for (Compound *p = compounds; p; p = p->next)
    if (p->kind == STRUCT_TYPE && !strcmp(p->name, name))
      return p->id;
  return UNKNOWN;
}
Type parse_type(Token *t) {
  Type type = named_type(t->text);
  if (!type)
    error(t, 3, "unknown type '%s'", t->text);
  return type;
}
Type declare_struct(Token *name) {
  if (named_type(name->text) || !strcmp(name->text, "f32") ||
      !strcmp(name->text, "f64"))
    error(name, 3, "type name '%s' is already reserved", name->text);
  Compound *p = compound(STRUCT_TYPE);
  p->name = name->text;
  return p->id;
}
static int align_to(int size, int boundary) {
  return (size + boundary - 1) / boundary * boundary;
}
void define_struct(Type type, Node *fields, Token *name) {
  if (!fields)
    error(name, 3, "structure requires at least one field");
  Compound *p = info(type);
  int size = 0, boundary = 1;
  for (Node *f = fields; f; f = f->next) {
    for (Node *earlier = fields; earlier != f; earlier = earlier->next)
      if (!strcmp(earlier->tok->text, f->tok->text))
        error(f->tok, 3, "duplicate field '%s'", f->tok->text);
    int width = type_size(f->type), align = alignment(f->type);
    if (!width)
      error(f->tok, 3, "field requires a complete value type");
    f->slot = align_to(size, align);
    size = f->slot + width;
    if (size > MAX_OBJECT_SIZE)
      error(f->tok, 3, "structure is too large");
    if (align > boundary)
      boundary = align;
  }
  p->size = align_to(size, boundary);
  p->alignment = boundary;
  p->fields = fields;
}
Node *lookup_field(Type type, Token *name) {
  Compound *p = info(type);
  if (!p || p->kind != STRUCT_TYPE)
    error(name, 3, "field access requires a structure");
  for (Node *f = p->fields; f; f = f->next)
    if (!strcmp(f->tok->text, name->text))
      return f;
  error(name, 3, "unknown field '%s' in %s", name->text, p->name);
}
bool integer(Type t) { return t >= I8 && t <= USIZE; }
bool signed_type(Type t) { return (t >= I8 && t <= I64) || t == ISIZE; }
int bits(Type t) {
  if (t == CHAR || t == BOOL)
    return 8;
  if (t >= I8 && t <= U64)
    return 8 << ((t - I8) % 4);
  return 64;
}
