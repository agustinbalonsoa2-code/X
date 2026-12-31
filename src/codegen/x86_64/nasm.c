#include "z.h"
#include <inttypes.h>
static const char *const runtime[] = {
#include "runtime.h"
};
static const char *regs[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
static void normalize(FILE *f, Type t) {
  bool sign = signed_type(t);
  switch (bits(t)) {
  case 8:
  case 16:
    fprintf(f, "    mov%cx rax, %s\n", sign ? 's' : 'z',
            bits(t) == 8 ? "al" : "ax");
    break;
  case 32:
    fputs(sign ? "    movsxd rax, eax\n" : "    mov eax, eax\n", f);
    break;
  }
}
static void invoke(FILE *f, Inst *i) {
  int count = i->x, extra = count > 6 ? count - 6 : 0;
  if (extra % 2)
    fputs("    sub rsp, 8\n", f);
  for (int j = count - 1; j >= 6; j--)
    fprintf(f, "    push qword [rbp-%d]\n", 8 * (i->dst + j));
  for (int j = 0; j < count && j < 6; j++)
    fprintf(f, "    mov %s, [rbp-%d]\n", regs[j], 8 * (i->dst + j));
  const char *name = i->token->text;
  const Builtin *built = i->op == BUILTIN_CALL ? builtin(name) : NULL;
  if (i->op == FOREIGN_CALL) {
    fprintf(f, "    call $%s\n", name);
  } else if (!strcmp(name, "print")) {
    Type t = (Type)i->y;
    fprintf(f, "    call __zrt_rt_%s\n",
            t == STR         ? "str"
            : t == BOOL      ? "bool"
            : t == CHAR      ? "char"
            : signed_type(t) ? "signed"
                             : "unsigned");
  } else if (built)
    fprintf(f, "    call %s\n", built->symbol);
  else
    fprintf(f, "    call z_%s\n", name);
  if (extra)
    fprintf(f, "    add rsp, %d\n", (extra + extra % 2) * 8);
}
static void operation(FILE *f, Inst *i) {
  bool sign = signed_type(i->type);
  fprintf(f, "    mov rax, [rbp-%d]\n", 8 * i->x);
  if (i->y)
    fprintf(f, "    mov rcx, [rbp-%d]\n", 8 * i->y);
  switch (i->op) {
  case '~':
    fputs("    not rax\n", f);
    break;
  case '&':
    fputs("    and rax, rcx\n", f);
    break;
  case '|':
    fputs("    or rax, rcx\n", f);
    break;
  case '^':
    fputs("    xor rax, rcx\n", f);
    break;
  case SHL:
  case SHR:
    fprintf(f, "    and ecx, %d\n    %s rax, cl\n", bits(i->type) - 1,
            i->op == SHL ? "shl"
            : sign       ? "sar"
                         : "shr");
    break;
  case NEG:
    fputs("    neg rax\n", f);
    break;
  case '!':
    fputs("    xor eax, 1\n", f);
    break;
  case '+':
    fputs("    add rax, rcx\n", f);
    break;
  case '-':
    fputs("    sub rax, rcx\n", f);
    break;
  case '*':
    fputs("    imul rax, rcx\n", f);
    break;
  case '/':
  case '%':
    if (sign) {
      // Avoid the signed 64-bit MIN / -1 hardware exception.
      fputs("    call __zrt_signed_div\n", f);
    } else
      fputs("    xor edx, edx\n    div rcx\n", f);
    if (i->op == '%')
      fputs("    mov rax, rdx\n", f);
    break;
  default: {
    const char *cc;
    switch (i->op) {
    case EQ:
      cc = "e";
      break;
    case NE:
      cc = "ne";
      break;
    case '<':
      cc = sign ? "l" : "b";
      break;
    case '>':
      cc = sign ? "g" : "a";
      break;
    case LE:
      cc = sign ? "le" : "be";
      break;
    case GE:
      cc = sign ? "ge" : "ae";
      break;
    default:
      abort();
    }
    fprintf(f, "    cmp rax, rcx\n    set%s al\n    movzx eax, al\n", cc);
    return;
  }
  }
  normalize(f, i->type);
}
void generate(FILE *f, Inst *ir) {
  for (size_t line = 0; line < sizeof runtime / sizeof *runtime; ++line)
    fputs(runtime[line], f);
  for (Inst *i = ir; i; i = i->next)
    if (i->op == FOREIGN_CALL)
      fprintf(f, "extern $%s\n", i->token->text);
  for (Inst *i = ir; i; i = i->next) {
    int d = i->dst, x = i->x;
    switch (i->op) {
    case FRAME:
      fprintf(f, "z_%s:\n    push rbp\n    mov rbp, rsp\n    sub rsp, %d\n",
              i->token->text, ((d + 1) / 2) * 16);
      continue;
    case LABEL:
      fprintf(f, "__zrt_L%d:\n", d);
      continue;
    case JUMP:
      fprintf(f, "    jmp __zrt_L%d\n", d);
      continue;
    case JZ:
    case JNZ:
      fprintf(f, "    cmp qword [rbp-%d], 0\n    %s __zrt_L%d\n", 8 * x,
              i->op == JZ ? "je" : "jne", d);
      continue;
    case RETURN:
      if (x)
        fprintf(f, "    mov rax, [rbp-%d]\n", 8 * x);
      fputs("    leave\n    ret\n", f);
      continue;
    case PARAM:
      if (x < 6)
        fprintf(f, "    mov rax, %s\n", regs[x]);
      else
        fprintf(f, "    mov rax, [rbp+%d]\n", 16 + (x - 6) * 8);
      break;
    case BUILTIN_CALL:
    case FOREIGN_CALL:
    case CALL:
      invoke(f, i);
      if (i->type == VOID)
        continue;
      if (i->op == FOREIGN_CALL)
        normalize(f, i->type);
      break;
    case ADDRESS:
      fprintf(f, "    lea rax, [rbp-%d]\n", 8 * x);
      break;
    case FIELD:
      fprintf(f, "    mov rax, [rbp-%d]\n    add rax, %d\n", 8 * x, i->y);
      break;
    case INDEX:
      fprintf(f,
              "    mov rax, [rbp-%d]\n    mov rcx, [rbp-%d]\n"
              "    cmp rcx, %" PRIu64 "\n    jae __zrt_rt_bounds\n"
              "    imul rcx, %d\n    add rax, rcx\n",
              8 * x, 8 * i->y, i->value, type_size(i->type));
      break;
    case ZERO:
      fprintf(f,
              "    lea rdi, [rbp-%d]\n    xor eax, eax\n"
              "    mov ecx, %d\n    rep stosq\n",
              8 * d, (type_size(i->type) + 7) / 8);
      continue;
    case LOAD: {
      static const char *loads[] = {"movzx eax, byte", "movzx eax, word",
                                    "mov eax,", "mov rax,"};
      int width = bits(i->type);
      int index = width == 8 ? 0 : width == 16 ? 1 : width == 32 ? 2 : 3;
      fprintf(f, "    mov rcx, [rbp-%d]\n    %s [rcx]\n", 8 * x, loads[index]);
      normalize(f, i->type);
      break;
    }
    case STORE: {
      int width = bits(i->type);
      const char *reg = width == 8    ? "al"
                        : width == 16 ? "ax"
                        : width == 32 ? "eax"
                                      : "rax";
      fprintf(
          f,
          "    mov rcx, [rbp-%d]\n    mov rax, [rbp-%d]\n    mov [rcx], %s\n",
          8 * x, 8 * i->y, reg);
      continue;
    }
    case AS:
    case MOVE:
      fprintf(f, "    mov rax, [rbp-%d]\n", 8 * x);
      normalize(f, i->type);
      break;
    case NUM:
      fprintf(f, "    mov rax, 0x%" PRIx64 "\n", i->value);
      break;
    case STRING: {
      Token *t = i->token;
      fprintf(f, "section .rodata\n__zrt_S%d: dq %zu\n", x, t->len);
      for (size_t j = 0; j < t->len; j++)
        fprintf(f, "    db %u\n", (unsigned char)t->text[j]);
      fprintf(f, "section .text\n    lea rax, [__zrt_S%d]\n", x);
      break;
    }
    default:
      operation(f, i);
    }
    fprintf(f, "    mov [rbp-%d], rax\n", 8 * d);
  }
}
