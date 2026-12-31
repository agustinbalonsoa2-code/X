#include "version.h"
#include "x.h"
#include <errno.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
static const char usage[] =
    "Usage: xc --help | --version\n"
    "       xc check FILE.x [--target=TARGET]\n"
    "       xc run FILE.x [-- ARG ...]\n"
    "       xc build FILE.x [-o OUTPUT] [--emit-asm] [--emit-ir] [-O0]\n"
    "       xc object FILE.x [-o OUTPUT.o] [--emit-ir] [-O0] "
    "[--target=x86_64-none]\n"
    "       xc object FILE.x --target=x86_64-tarnix --module-name NAME [-o "
    "OUTPUT.o]\n"
    "       xc runtime -o OUTPUT.o\n"
    "       Build with --backend=nasm to select the assembly backend.\n"
    "       Link C objects with repeatable --link-object FILE.o options.\n"
    "Build writes an executable beside the source by default.\n"
    "Emission flags also save OUTPUT.asm and OUTPUT.ir.\n"
    "Legacy .z sources are accepted during the transition to X.\n";
static void fail(const char *what) {
  perror(what);
  exit(1);
}
static char *suffix(const char *s, const char *ext) {
  char *r = malloc(strlen(s) + strlen(ext) + 1);
  if (!r)
    fail("malloc");
  return strcat(strcpy(r, s), ext);
}
static int launch(const char *path, char **args, bool search_path) {
  pid_t pid = fork();
  if (pid < 0)
    fail("fork");
  if (!pid) {
    if (search_path)
      execvp(path, args);
    else
      execv(path, args);
    perror(path);
    _exit(127);
  }
  int status;
  while (waitpid(pid, &status, 0) < 0)
    if (errno != EINTR)
      fail("waitpid");
  return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}
static void run_tool(char **args) {
  if (launch(args[0], args, true)) {
    fprintf(stderr, "xc: %s failed\n", args[0]);
    exit(1);
  }
}
enum {
  ASM_FILE,
  OBJECT_FILE,
  EXECUTABLE_FILE,
  IR_FILE,
  RUNTIME_FILE,
  TEMP_COUNT
};
static char *tmp[TEMP_COUNT];
static char run_dir[] = "/tmp/xc-run.XXXXXX";
static bool have_run_dir;
static void cleanup(void) {
  for (int j = 0; j < TEMP_COUNT; j++)
    if (tmp[j]) {
      unlink(tmp[j]);
      free(tmp[j]);
    }
  if (have_run_dir)
    rmdir(run_dir);
}
static char *temporary(const char *base, int index) {
  char *name = suffix(base, ".XXXXXX");
  int fd = mkstemp(name);
  if (fd < 0)
    fail(name);
  tmp[index] = name;
  if (close(fd))
    fail(name);
  return name;
}
static void write_file(const char *path, Inst *ir, int kind, Target target,
                       const char *module_name) {
  FILE *f = fopen(path, "wb");
  if (!f)
    fail(path);
  switch (kind) {
  case ASM_FILE:
    generate(f, ir);
    break;
  case OBJECT_FILE:
    generate_object(f, ir, target, module_name);
    break;
  case IR_FILE:
    dump_ir(f, ir);
    break;
  case RUNTIME_FILE:
    write_runtime_object(f);
    break;
  default:
    abort();
  }
  if (ferror(f) || fclose(f))
    fail(path);
}
static void publish(int index, const char *path) {
  if (rename(tmp[index], path))
    fail(path);
  free(tmp[index]);
  tmp[index] = NULL;
}
static void check_destination(const char *path) {
  struct stat entry;
  if (lstat(path, &entry) == 0) {
    if (!S_ISREG(entry.st_mode) && !S_ISLNK(entry.st_mode)) {
      fprintf(stderr, "xc: expected a regular output file at '%s'\n", path);
      exit(1);
    }
  } else if (errno != ENOENT) {
    fail(path);
  }
}
static void protect_inputs(const char *output, char **objects, size_t count) {
  check_destination(output);
  protect_sources(output);
  struct stat target;
  if (stat(output, &target))
    return;
  for (size_t j = 0; j < count; j++) {
    struct stat input;
    if (!stat(objects[j], &input) && target.st_dev == input.st_dev &&
        target.st_ino == input.st_ino) {
      fprintf(stderr, "xc: refusing to overwrite link input '%s'\n",
              objects[j]);
      exit(1);
    }
  }
}
static bool valid_module_name(const char *name) {
  if (!*name || strlen(name) > 63)
    return false;
  for (size_t i = 0; name[i]; ++i) {
    char c = name[i];
    if (!(c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (i > 0 && c >= '0' && c <= '9')))
      return false;
  }
  return true;
}
int main(int argc, char **argv) {
  char **objects = NULL;
  if (argc == 2 && !strcmp(argv[1], "--version")) {
    puts("X Compiler " X_VERSION "\nTarget: x86_64-linux");
    return 0;
  }
  if (argc == 2 && !strcmp(argv[1], "--help")) {
    fputs(usage, stdout);
    return 0;
  }
  if (argc == 4 && !strcmp(argv[1], "runtime") && !strcmp(argv[2], "-o")) {
    if (!*argv[3] || argv[3][strlen(argv[3]) - 1] == '/')
      goto invalid;
    check_destination(argv[3]);
    atexit(cleanup);
    write_file(temporary(argv[3], RUNTIME_FILE), NULL, RUNTIME_FILE,
               X86_64_LINUX, NULL);
    publish(RUNTIME_FILE, argv[3]);
    return 0;
  }
  if (argc < 3)
    goto invalid;
  bool check = !strcmp(argv[1], "check");
  bool execute = !strcmp(argv[1], "run");
  bool object_only = !strcmp(argv[1], "object");
  bool assembly = false, ir_dump = false, nasm = false;
  if (execute ? argc > 3 && strcmp(argv[3], "--")
              : !check && !object_only && strcmp(argv[1], "build"))
    goto invalid;
  char *src = argv[2], *out = NULL;
  size_t len = strlen(src);
  if (!source_path_supported(src)) {
    fputs("xc: expected a .x source file (legacy .z is also accepted)\n",
          stderr);
    goto invalid;
  }
  objects = calloc((size_t)argc, sizeof *objects);
  if (!objects)
    fail("calloc");
  size_t object_count = 0;
  bool optimized = true, target_set = false;
  Target target = X86_64_LINUX;
  const char *module_name = NULL;
  for (int j = 3; !execute && j < argc; j++) {
    if ((check || object_only) && !target_set &&
        !strncmp(argv[j], "--target=", 9)) {
      if (!strcmp(argv[j] + 9, "x86_64-none"))
        target = X86_64_NONE;
      else if (!strcmp(argv[j] + 9, "x86_64-tarnix"))
        target = X86_64_TARNIX;
      else if (strcmp(argv[j] + 9, "x86_64-linux"))
        goto invalid;
      target_set = true;
      continue;
    }
    if (check)
      goto invalid;
    if (object_only && !module_name && !strcmp(argv[j], "--module-name") &&
        j + 1 < argc) {
      module_name = argv[++j];
      if (!valid_module_name(module_name)) {
        fputs(
            "xc: module name must be an ASCII identifier of at most 63 bytes\n",
            stderr);
        goto invalid;
      }
    } else if (!strcmp(argv[j], "-O0"))
      optimized = false;
    else if (!object_only && !strcmp(argv[j], "--backend=nasm"))
      nasm = true;
    else if (!object_only && !strcmp(argv[j], "--emit-asm"))
      assembly = true;
    else if (!strcmp(argv[j], "--emit-ir"))
      ir_dump = true;
    else if (!object_only && !strcmp(argv[j], "--link-object") &&
             j + 1 < argc) {
      char *input = argv[++j];
      size_t length = strlen(input);
      if (length < 3 || strcmp(input + length - 2, ".o"))
        goto invalid;
      objects[object_count++] = input;
    } else if (!strcmp(argv[j], "-o") && !out && j + 1 < argc)
      out = argv[++j];
    else
      goto invalid;
  }
  if (object_only && (target == X86_64_TARNIX) != (module_name != NULL)) {
    fputs("xc: --module-name is required for x86_64-tarnix objects only\n",
          stderr);
    goto invalid;
  }
  Node *p = load_program(src);
  analyze(p, !object_only, target);
  if (check) {
    free(objects);
    return 0;
  }
  if (optimized)
    optimize(p);
  Inst *ir = lower(p);
  atexit(cleanup);
  char *base;
  if (execute) {
    if (!mkdtemp(run_dir))
      fail("mkdtemp");
    have_run_dir = true;
    base = suffix(run_dir, "/program");
  } else {
    base = out ? strdup(out) : strndup(src, len - 2);
    if (base && object_only && !out) {
      char *with_extension = suffix(base, ".o");
      free(base);
      base = with_extension;
    }
  }
  if (!base)
    fail("strdup");
  if (!*base || base[strlen(base) - 1] == '/') {
    free(base);
    goto invalid;
  }
  char *path = base;
  if (*base == '-' || *base == '@') {
    path = suffix("./", base);
    free(base);
  }
  protect_inputs(path, objects, object_count);
  if (assembly) {
    char *dest = suffix(path, ".asm");
    protect_inputs(dest, objects, object_count);
    free(dest);
  }
  if (ir_dump) {
    char *dest = suffix(path, ".ir");
    protect_inputs(dest, objects, object_count);
    free(dest);
  }
  char *obj = temporary(path, OBJECT_FILE);
  if (assembly || nasm)
    write_file(temporary(path, ASM_FILE), ir, ASM_FILE, target, NULL);
  if (nasm)
    run_tool((char *[]){"nasm", "-f", "elf64", "-o", obj, tmp[ASM_FILE], NULL});
  else
    write_file(obj, ir, OBJECT_FILE, target, module_name);

  char *exe = NULL;
  if (!object_only) {
    exe = temporary(path, EXECUTABLE_FILE);
    char *rt = NULL;
    if (!nasm) {
      rt = temporary(path, RUNTIME_FILE);
      write_file(rt, NULL, RUNTIME_FILE, target, NULL);
    }
    const char *fixed[] = {"ld",          "-m", "elf_x86_64", "-z",
                           "noexecstack", "-o", exe,          obj};
    const size_t fixed_count = sizeof fixed / sizeof *fixed;
    size_t first_object = fixed_count + (rt ? 1u : 0u);
    char **link_args =
        calloc(first_object + object_count + 1, sizeof *link_args);
    if (!link_args)
      fail("calloc");
    for (size_t j = 0; j < fixed_count; j++)
      link_args[j] = (char *)fixed[j];
    if (rt)
      link_args[fixed_count] = rt;
    for (size_t j = 0; j < object_count; j++)
      link_args[first_object + j] =
          objects[j][0] == '/' ? objects[j] : suffix("./", objects[j]);
    run_tool(link_args);
    for (size_t j = 0; j < object_count; j++)
      if (link_args[first_object + j] != objects[j])
        free(link_args[first_object + j]);
    free(link_args);
  }
  free(objects);
  if (execute) {
    size_t arg_count = argc > 4 ? (size_t)(argc - 4) : 0;
    char **args = calloc(arg_count + 2, sizeof *args);
    if (!args)
      fail("calloc");
    args[0] = src;
    for (size_t j = 0; j < arg_count; ++j)
      args[j + 1] = argv[j + 4];
    int status = launch(exe, args, false);
    free(args);
    free(path);
    return status;
  }
  if (ir_dump)
    write_file(temporary(path, IR_FILE), ir, IR_FILE, target, NULL);
  if (assembly) {
    char *dest = suffix(path, ".asm");
    publish(ASM_FILE, dest);
    free(dest);
  }
  if (ir_dump) {
    char *dest = suffix(path, ".ir");
    publish(IR_FILE, dest);
    free(dest);
  }
  publish(object_only ? OBJECT_FILE : EXECUTABLE_FILE, path);
  free(path);
  return 0;
invalid:
  free(objects);
  fputs(usage, stderr);
  return 2;
}
