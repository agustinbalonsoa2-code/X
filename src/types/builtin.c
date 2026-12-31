#include "z.h"

bool freestanding_builtin(const Builtin *built) {
  return !strcmp(built->name, "str_len") || !strcmp(built->name, "str_byte");
}

const Builtin *builtin(const char *name) {
  static const Builtin functions[] = {
      {"print", NULL, VOID, 1, {UNKNOWN}},
      {"exit", "__zrt_rt_exit", VOID, 1, {I32}},
      {"write", "__zrt_write", VOID, 1, {STR}},
      {"write_error", "__zrt_write_error", VOID, 1, {STR}},
      {"read_byte", "__zrt_read_byte", I32, 0, {UNKNOWN}},
      {"open_read", "__zrt_open_read", I32, 1, {STR}},
      {"read_file_byte", "__zrt_read_file_byte", I32, 1, {I32}},
      {"create_file", "__zrt_create_file", I32, 1, {STR}},
      {"read_block",
       "__zrt_read_block",
       I32,
       3,
       {I32, BUILTIN_BYTE_BUFFER, I32}},
      {"write_block",
       "__zrt_write_block",
       I32,
       3,
       {I32, BUILTIN_BYTE_BUFFER, I32}},
      {"close_file", "__zrt_close_file", BOOL, 1, {I32}},
      {"put_byte", "__zrt_put_byte", BOOL, 1, {I32}},
      {"argc", "__zrt_argc", USIZE, 0, {UNKNOWN}},
      {"arg", "__zrt_arg", STR, 1, {USIZE}},
      {"str_len", "__zrt_str_len", USIZE, 1, {STR}},
      {"str_byte", "__zrt_str_byte", I32, 2, {STR, USIZE}},
  };
  for (size_t i = 0; i < sizeof functions / sizeof *functions; ++i)
    if (!strcmp(name, functions[i].name))
      return &functions[i];
  return NULL;
}
