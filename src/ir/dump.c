#include "x.h"
#include <inttypes.h>
static const char *opname(int op) {
  switch (op) {
  case SHL:
    return "<<";
  case SHR:
    return ">>";
  case AS:
    return "as";
  case NEG:
    return "neg";
  case EQ:
    return "==";
  case NE:
    return "!=";
  case LE:
    return "<=";
  case GE:
    return ">=";
  default: {
    static char buf[2];
    buf[0] = (char)op;
    return buf;
  }
  }
}
void dump_ir(FILE *out, Inst *ir) {
  for (Inst *i = ir; i; i = i->next) {
    int d = i->dst, x = i->x, y = i->y;
    const char *t = typename_x(i->type);
    switch (i->op) {
    case FRAME:
      fprintf(out, "func %s -> %s slots %d\n", i->token->text, t, d);
      break;
    case LABEL:
      fprintf(out, "L%d:\n", d);
      break;
    case JUMP:
      fprintf(out, "  jump L%d\n", d);
      break;
    case JZ:
    case JNZ:
      fprintf(out, "  %s v%d L%d\n", i->op == JZ ? "jz" : "jnz", x, d);
      break;
    case RETURN:
      if (x)
        fprintf(out, "  return v%d\n", x);
      else
        fputs("  return\n", out);
      break;
    case NUM:
      fprintf(out, "  v%d = %s %" PRIu64 "\n", d, t, i->value);
      break;
    case STRING:
      fprintf(out, "  v%d = str 0x", d);
      for (size_t j = 0; j < i->token->len; j++)
        fprintf(out, "%02x", (unsigned char)i->token->text[j]);
      fputc('\n', out);
      break;
    case PARAM:
      fprintf(out, "  v%d = param %s %d\n", d, t, x);
      break;
    case CALL:
    case BUILTIN_CALL:
    case FOREIGN_CALL:
      fprintf(out, "  v%d = %scall %s(", d,
              i->op == FOREIGN_CALL ? "foreign " : "", i->token->text);
      for (int j = 0; j < x; j++)
        fprintf(out, "%sv%d", j ? ", " : "", d + j);
      fprintf(out, ") -> %s\n", t);
      break;
    case ADDRESS:
      fprintf(out, "  v%d = address v%d\n", d, x);
      break;
    case LOAD:
      fprintf(out, "  v%d = load %s v%d\n", d, t, x);
      break;
    case STORE:
      fprintf(out, "  store %s v%d v%d\n", t, x, y);
      break;
    case FIELD:
      fprintf(out, "  v%d = field_address v%d + %d\n", d, x, y);
      break;
    case INDEX:
      fprintf(out, "  v%d = index_address %s v%d v%d length %" PRIu64 "\n", d,
              t, x, y, i->value);
      break;
    case ZERO:
      fprintf(out, "  zero %s v%d\n", t, d);
      break;
    case MOVE:
      fprintf(out, "  v%d = v%d\n", d, x);
      break;
    default:
      fprintf(out, "  v%d = %s %s v%d", d, opname(i->op), t, x);
      if (y)
        fprintf(out, " v%d", y);
      fputc('\n', out);
    }
  }
}
