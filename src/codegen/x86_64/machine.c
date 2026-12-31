#include "native.h"
#include <elf.h>

enum { RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9 };
static const unsigned parameters[] = {RDI, RSI, RDX, RCX, R8, R9};

typedef struct Branch {
  int label;
  size_t offset;
  struct Branch *next;
} Branch;

static void byte(Bytes *code, unsigned value) { little_endian(code, value, 1); }
static void imm32(Bytes *code, int value) {
  little_endian(code, (uint32_t)value, 4);
}
static void rex(Bytes *code, bool wide, unsigned reg, unsigned rm) {
  unsigned prefix =
      0x40u | (wide ? 8u : 0u) | (reg & 8u ? 4u : 0u) | (rm & 8u ? 1u : 0u);
  if (prefix != 0x40)
    byte(code, prefix);
}
static void modrm(Bytes *code, unsigned mode, unsigned reg, unsigned rm) {
  byte(code, (mode << 6) | ((reg & 7u) << 3) | (rm & 7u));
}
static void rr(Bytes *code, unsigned opcode, bool wide, unsigned reg,
               unsigned rm) {
  rex(code, wide, reg, rm);
  byte(code, opcode);
  modrm(code, 3, reg, rm);
}
static void stack_mem(Bytes *code, unsigned opcode, bool wide, unsigned reg,
                      int displacement) {
  rex(code, wide, reg, RBP);
  byte(code, opcode);
  modrm(code, 2, reg, RBP);
  imm32(code, displacement);
}
static void load_slot(Bytes *code, unsigned reg, int slot) {
  stack_mem(code, 0x8b, true, reg, -8 * slot);
}
static void store_slot(Bytes *code, int slot) {
  stack_mem(code, 0x89, true, RAX, -8 * slot);
}
static void group32(Bytes *code, unsigned operation, unsigned reg,
                    int immediate) {
  rr(code, 0x81, true, operation, reg);
  imm32(code, immediate);
}
static void normalize(Bytes *code, Type type) {
  bool sign = signed_type(type);
  switch (bits(type)) {
  case 8:
  case 16:
    rex(code, sign, RAX, RAX);
    byte(code, 0x0f);
    byte(code, (sign ? 0xbeu : 0xb6u) + (bits(type) == 16 ? 1u : 0u));
    modrm(code, 3, RAX, RAX);
    break;
  case 32:
    rr(code, sign ? 0x63u : 0x89u, sign, RAX, RAX);
    break;
  }
}
static void call(ElfObject *object, const char *name) {
  byte(&object->text, 0xe8);
  elf_relocate(object, elf_symbol(object, name), R_X86_64_PLT32, -4);
}
enum { FUNCTION_NAME_MAX = 327 };
static void x_name(char name[FUNCTION_NAME_MAX], const char *source,
                   const char *module_name) {
  if (module_name)
    snprintf(name, FUNCTION_NAME_MAX, "__xmod_%s.%s", module_name, source);
  else
    snprintf(name, FUNCTION_NAME_MAX, "x_%s", source);
}
static void inline_string_operation(Bytes *code, const Builtin *built) {
  // The string pointer is nullable. A non-null value starts with its length.
  static const unsigned char length[] = {
      0x31, 0xc0,       // xor eax, eax
      0x48, 0x85, 0xff, // test rdi, rdi
      0x74, 0x03,       // je past the load
      0x48, 0x8b, 0x07, // mov rax, [rdi]
  };
  static const unsigned char at[] = {
      0x48, 0xc7, 0xc0, 0xff, 0xff, 0xff, 0xff, // mov rax, -1
      0x48, 0x85, 0xff,                         // test rdi, rdi
      0x74, 0x0a,                               // je past comparison and load
      0x48, 0x3b, 0x37,                         // cmp rsi, [rdi]
      0x73, 0x05,                               // jae past the load
      0x0f, 0xb6, 0x44, 0x37, 0x08,             // movzx eax, byte [rdi+rsi+8]
  };
  if (!strcmp(built->name, "str_len"))
    bytes_append(code, length, sizeof length);
  else
    bytes_append(code, at, sizeof at);
}
static void invoke(ElfObject *object, const Inst *i, Target target,
                   const char *module_name) {
  Bytes *code = &object->text;
  int count = i->x, extra = count > 6 ? count - 6 : 0;
  if (extra % 2)
    group32(code, 5, RSP, 8);
  for (int j = count - 1; j >= 6; --j)
    stack_mem(code, 0xff, false, 6, -8 * (i->dst + j));
  for (int j = 0; j < count && j < 6; ++j)
    load_slot(code, parameters[j], i->dst + j);
  if (i->op == BUILTIN_CALL) {
    if (target != X86_64_LINUX)
      inline_string_operation(code, builtin(i->token->text));
    else
      call(object, runtime_symbol(i));
  } else if (i->op == FOREIGN_CALL) {
    call(object, i->token->text);
    normalize(code, i->type);
  } else {
    char name[FUNCTION_NAME_MAX];
    x_name(name, i->token->text, module_name);
    call(object, name);
  }
  if (extra)
    group32(code, 0, RSP, (extra + extra % 2) * 8);
}

static void jump(Bytes *code, Branch **branches, unsigned opcode, int label) {
  if (opcode != 0xe9)
    byte(code, 0x0f);
  byte(code, opcode);
  Branch *branch = allocx(sizeof *branch);
  *branch = (Branch){label, code->size, *branches};
  *branches = branch;
  imm32(code, 0);
}

static unsigned condition(int op, bool sign) {
  switch (op) {
  case EQ:
    return 4;
  case NE:
    return 5;
  case '<':
    return sign ? 12u : 2u;
  case '>':
    return sign ? 15u : 7u;
  case LE:
    return sign ? 14u : 6u;
  case GE:
    return sign ? 13u : 3u;
  default:
    abort();
  }
}

static void signed_divide(Bytes *code) {
  // A signed minimum divided by -1 wraps with remainder zero. Handle all
  // divisors of -1 here, then use the hardware for the other signed cases.
  static const unsigned char divide[] = {
      0x75, 0x07,       // jne to cqo
      0x48, 0xf7, 0xd8, // neg rax
      0x31, 0xd2,       // xor edx, edx
      0xeb, 0x05,       // jmp past idiv
      0x48, 0x99,       // cqo
      0x48, 0xf7, 0xf9, // idiv rcx
  };
  group32(code, 7, RCX, -1);
  bytes_append(code, divide, sizeof divide);
}
static void operation(ElfObject *object, const Inst *i) {
  Bytes *code = &object->text;
  bool sign = signed_type(i->type);
  load_slot(code, RAX, i->x);
  if (i->y)
    load_slot(code, RCX, i->y);
  switch (i->op) {
  case NEG:
    rr(code, 0xf7, true, 3, RAX);
    break;
  case '~':
    rr(code, 0xf7, true, 2, RAX);
    break;
  case '!':
    rr(code, 0x83, false, 6, RAX);
    byte(code, 1);
    break;
  case '+':
    rr(code, 0x01, true, RCX, RAX);
    break;
  case '-':
    rr(code, 0x29, true, RCX, RAX);
    break;
  case '&':
    rr(code, 0x21, true, RCX, RAX);
    break;
  case '|':
    rr(code, 0x09, true, RCX, RAX);
    break;
  case '^':
    rr(code, 0x31, true, RCX, RAX);
    break;
  case '*':
    byte(code, 0x48);
    byte(code, 0x0f);
    byte(code, 0xaf);
    modrm(code, 3, RAX, RCX);
    break;
  case SHL:
  case SHR:
    rr(code, 0x83, false, 4, RCX);
    byte(code, (unsigned)(bits(i->type) - 1));
    rr(code, 0xd3, true, i->op == SHL ? 4u : sign ? 7u : 5u, RAX);
    break;
  case '/':
  case '%':
    if (sign)
      signed_divide(code);
    else {
      rr(code, 0x31, false, RDX, RDX);
      rr(code, 0xf7, true, 6, RCX);
    }
    if (i->op == '%')
      rr(code, 0x8b, true, RAX, RDX);
    break;
  default:
    rr(code, 0x39, true, RCX, RAX);
    byte(code, 0x0f);
    byte(code, 0x90 | condition(i->op, sign));
    modrm(code, 3, 0, RAX);
    normalize(code, BOOL);
    return;
  }
  normalize(code, i->type);
}

static void indexed_address(ElfObject *object, const Inst *i, Target target) {
  Bytes *code = &object->text;
  load_slot(code, RAX, i->x);
  load_slot(code, RCX, i->y);
  group32(code, 7, RCX, (int)i->value);
  if (target != X86_64_LINUX) {
    static const unsigned char trap[] = {0x72, 0x02, 0x0f, 0x0b}; // jb +2; ud2
    bytes_append(code, trap, sizeof trap);
  } else {
    byte(code, 0x0f);
    byte(code, 0x83); // jae
    elf_relocate(object, elf_symbol(object, "__xrt_rt_bounds"), R_X86_64_PC32,
                 -4);
  }
  rr(code, 0x69, true, RCX, RCX);
  imm32(code, type_size(i->type));
  rr(code, 0x01, true, RCX, RAX);
}

static void indirect_load(Bytes *code, const Inst *i) {
  load_slot(code, RCX, i->x);
  int width = bits(i->type);
  if (width <= 16) {
    byte(code, 0x0f);
    byte(code, width == 8 ? 0xb6u : 0xb7u);
  } else {
    rex(code, width == 64, RAX, RCX);
    byte(code, 0x8b);
  }
  modrm(code, 0, RAX, RCX);
  normalize(code, i->type);
}

static void indirect_store(Bytes *code, const Inst *i) {
  load_slot(code, RCX, i->x);
  load_slot(code, RAX, i->y);
  int width = bits(i->type);
  if (width == 16)
    byte(code, 0x66);
  rex(code, width == 64, RAX, RCX);
  byte(code, width == 8 ? 0x88u : 0x89u);
  modrm(code, 0, RAX, RCX);
}

static void string_literal(ElfObject *object, const Token *token) {
  Bytes *code = &object->text, *rodata = &object->rodata;
  int64_t offset = (int64_t)rodata->size;
  little_endian(rodata, token->len, 8);
  bytes_append(rodata, token->text, token->len);
  byte(code, 0x48);
  byte(code, 0x8d);
  modrm(code, 0, RAX, 5); // RIP-relative LEA.
  elf_relocate(object, SECTION_RODATA_SYMBOL, R_X86_64_PC32, offset - 4);
}

static void patch_branches(Bytes *code, Branch *branches,
                           const size_t *labels) {
  for (Branch *branch = branches; branch; branch = branch->next) {
    size_t target = labels[branch->label];
    if (target == SIZE_MAX)
      abort();
    int64_t delta = (int64_t)target - (int64_t)branch->offset - 4;
    if (delta < INT32_MIN || delta > INT32_MAX)
      abort();
    uint32_t encoded = (uint32_t)delta;
    for (unsigned j = 0; j < 4; ++j)
      code->data[branch->offset + j] = (unsigned char)(encoded >> (8 * j));
  }
}

void generate_object(FILE *output, Inst *ir, Target target,
                     const char *module_name) {
  ElfObject object = {0};
  Bytes *code = &object.text;
  Branch *branches = NULL;
  size_t label_count = 1;
  for (const Inst *i = ir; i; i = i->next)
    if (i->op == LABEL && (size_t)i->dst >= label_count)
      label_count = (size_t)i->dst + 1;
  size_t *labels = calloc(label_count, sizeof *labels);
  if (!labels) {
    perror("calloc");
    exit(1);
  }
  for (size_t j = 0; j < label_count; ++j)
    labels[j] = SIZE_MAX;
  for (const Inst *i = ir; i; i = i->next) {
    int d = i->dst, x = i->x;
    switch (i->op) {
    case FRAME: {
      char name[FUNCTION_NAME_MAX];
      x_name(name, i->token->text, module_name);
      elf_define(&object, name);
      byte(code, 0x55); // push rbp
      rr(code, 0x8b, true, RBP, RSP);
      group32(code, 5, RSP, ((d + 1) / 2) * 16);
      continue;
    }
    case LABEL:
      labels[d] = code->size;
      continue;
    case JUMP:
      jump(code, &branches, 0xe9, d);
      continue;
    case JZ:
    case JNZ:
      stack_mem(code, 0x83, true, 7, -8 * x);
      byte(code, 0);
      jump(code, &branches, i->op == JZ ? 0x84u : 0x85u, d);
      continue;
    case RETURN:
      if (x)
        load_slot(code, RAX, x);
      byte(code, 0xc9); // leave
      byte(code, 0xc3); // ret
      continue;
    case PARAM:
      if (x < 6)
        rr(code, 0x8b, true, RAX, parameters[x]);
      else
        stack_mem(code, 0x8b, true, RAX, 16 + (x - 6) * 8);
      break;
    case CALL:
    case FOREIGN_CALL:
    case BUILTIN_CALL:
      invoke(&object, i, target, module_name);
      if (i->type == VOID)
        continue;
      break;
    case ADDRESS:
      stack_mem(code, 0x8d, true, RAX, -8 * x);
      break;
    case FIELD:
      load_slot(code, RAX, x);
      group32(code, 0, RAX, i->y);
      break;
    case INDEX:
      indexed_address(&object, i, target);
      break;
    case ZERO:
      stack_mem(code, 0x8d, true, RDI, -8 * d);
      rr(code, 0x31, false, RAX, RAX);
      byte(code, 0xb9); // mov ecx, imm32
      imm32(code, (type_size(i->type) + 7) / 8);
      byte(code, 0xf3);
      byte(code, 0x48);
      byte(code, 0xab); // rep stosq
      continue;
    case LOAD:
      indirect_load(code, i);
      break;
    case STORE:
      indirect_store(code, i);
      continue;
    case AS:
    case MOVE:
      load_slot(code, RAX, x);
      normalize(code, i->type);
      break;
    case NUM:
      byte(code, 0x48);
      byte(code, 0xb8); // mov rax, imm64
      little_endian(code, i->value, 8);
      break;
    case STRING:
      string_literal(&object, i->token);
      break;
    default:
      operation(&object, i);
      break;
    }
    store_slot(code, d);
  }
  if (target == X86_64_TARNIX) {
    char initializer[FUNCTION_NAME_MAX];
    x_name(initializer, "module_init", module_name);
    elf_tarnix_module(&object, module_name, initializer);
  }
  patch_branches(code, branches, labels);
  elf_write(&object, output);
  elf_free(&object);
  free(labels);
}
