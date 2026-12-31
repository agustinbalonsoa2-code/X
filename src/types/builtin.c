#include "x.h"

bool freestanding_builtin(const Builtin *built) {
  return !strcmp(built->name, "str_len") || !strcmp(built->name, "str_byte");
}

const Builtin *builtin(const char *name) {
  static const Builtin functions[] = {
      {"print", NULL, VOID, 1, {UNKNOWN}},
      {"exit", "__xrt_rt_exit", VOID, 1, {I32}},
      {"write", "__xrt_write", VOID, 1, {STR}},
      {"write_error", "__xrt_write_error", VOID, 1, {STR}},
      {"read_byte", "__xrt_read_byte", I32, 0, {UNKNOWN}},
      {"open_read", "__xrt_open_read", I32, 1, {STR}},
      {"read_file_byte", "__xrt_read_file_byte", I32, 1, {I32}},
      {"create_file", "__xrt_create_file", I32, 1, {STR}},
      {"read_block",
       "__xrt_read_block",
       I32,
       3,
       {I32, BUILTIN_BYTE_BUFFER, I32}},
      {"write_block",
       "__xrt_write_block",
       I32,
       3,
       {I32, BUILTIN_BYTE_BUFFER, I32}},
      {"close_file", "__xrt_close_file", BOOL, 1, {I32}},
      {"put_byte", "__xrt_put_byte", BOOL, 1, {I32}},
      {"argc", "__xrt_argc", USIZE, 0, {UNKNOWN}},
      {"arg", "__xrt_arg", STR, 1, {USIZE}},
      {"str_len", "__xrt_str_len", USIZE, 1, {STR}},
      {"str_byte", "__xrt_str_byte", I32, 2, {STR, USIZE}},
  };
  for (size_t i = 0; i < sizeof functions / sizeof *functions; ++i)
    if (!strcmp(name, functions[i].name))
      return &functions[i];
  return NULL;
}
