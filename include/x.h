#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {
  END = 256,
  ID,
  NUM,
  STRING,
  CHARACTER,
  FUNC,
  VAR,
  CONST,
  IF,
  ELSE,
  WHILE,
  RETURN,
  TRUE,
  FALSE,
  EQ,
  NE,
  LE,
  GE,
  AND,
  OR,
  SHL,
  SHR,
  STRUCT,
  IMPORT,
  EXTERN,
  BREAK,
  CONTINUE,
  FOR,
  IN,
  RANGE,
  AS
};
typedef struct Source {
  const char *path;
  const char *text;
  size_t length;
} Source;
typedef struct Token Token;
struct Token {
  int kind;
  char *text;
  size_t pos, len;
  Token *next;
  const Source *source;
};
void *allocx(size_t n);
_Noreturn void error(Token *t, int code, const char *fmt, ...);
Source *read_source(const char *path);
Token *tokenize(const Source *source);
enum {
  UNKNOWN,
  I8,
  I16,
  I32,
  I64,
  U8,
  U16,
  U32,
  U64,
  ISIZE,
  USIZE,
  BOOL,
  CHAR,
  STR,
  VOID
};
typedef int Type;
typedef struct Node Node;
Type array_type(Type item, int length, Token *where);
Type array_item(Type type);
int array_length(Type type);
Type declare_struct(Token *name);
void define_struct(Type type, Node *fields, Token *name);
Node *lookup_field(Type type, Token *name);
bool aggregate(Type type);
int type_size(Type type);
#define MAX_OBJECT_SIZE (1024 * 1024)
typedef struct {
  const char *name;
  const char *symbol;
  Type result;
  size_t arity;
  Type args[3];
} Builtin;
enum { BUILTIN_BYTE_BUFFER = -1 };
const Builtin *builtin(const char *name);
Type pointer_type(Type item);
Type pointee(Type type);
Type parse_type(Token *t);
const char *typename_x(Type t);
bool integer(Type t);
bool signed_type(Type t);
int bits(Type t);
enum {
  CALL = 400,
  NEG,
  SET,
  BLOCK,
  PARAM,
  ADDRESS,
  LOAD,
  STORE,
  INDEX,
  FIELD,
  ZERO
};
// Function: a=params, b=body. Branch: a=test, b=then, c=else.
// Range loop: a=initial bound, b=exclusive limit, c=body.
// Declaration: a=initializer. Block and call: a=first item.
struct Node {
  int kind;
  Token *tok;
  Type type;
  Node *a, *b, *c, *next, *ref;
  int slot, depth;
  bool external;
  uint64_t value;
};
Node *node(int kind, Token *tok);
typedef Node *(*ImportLoader)(Token *name);
Node *parse(Token *tokens, ImportLoader import);
bool source_path_supported(const char *path);
Node *load_program(const char *path);
void protect_sources(const char *output);
typedef enum { X86_64_LINUX, X86_64_NONE, X86_64_TARNIX } Target;
void analyze(Node *program, bool require_entry, Target target);
enum { LABEL = 500, JUMP, JZ, JNZ, MOVE, FRAME, FOREIGN_CALL, BUILTIN_CALL };
typedef struct Inst Inst;
struct Inst {
  int op, dst, x, y;
  Type type;
  uint64_t value;
  Token *token;
  Inst *next;
};
Inst *lower(Node *program);
void dump_ir(FILE *out, Inst *ir);
void generate(FILE *out, Inst *ir);
void optimize(Node *program);
const char *runtime_symbol(const Inst *call);
void generate_object(FILE *out, Inst *ir, Target target,
                     const char *module_name);
bool freestanding_builtin(const Builtin *built);
void write_runtime_object(FILE *out);
