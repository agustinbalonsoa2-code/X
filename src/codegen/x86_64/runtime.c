#include "z.h"

const char *runtime_symbol(const Inst *call) {
  const Builtin *built = builtin(call->token->text);
  if (built->symbol)
    return built->symbol;
  Type type = call->y;
  if (type == STR)
    return "__zrt_rt_str";
  if (type == BOOL)
    return "__zrt_rt_bool";
  if (type == CHAR)
    return "__zrt_rt_char";
  return signed_type(type) ? "__zrt_rt_signed" : "__zrt_rt_unsigned";
}

static const unsigned char runtime_object[] = {
#include "runtime-object.h"
};

void write_runtime_object(FILE *out) {
  if (fwrite(runtime_object, 1, sizeof runtime_object, out) !=
      sizeof runtime_object) {
    perror("writing Linux runtime object");
    exit(1);
  }
}
