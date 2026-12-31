#include "z.h"
#include <errno.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
static const char usage[] =
    "Usage: zc --help | --version\n"
    "       zc check FILE.z\n"
    "       zc run FILE.z [-- ARG ...]\n"
    "       zc build FILE.z [-o OUTPUT] [--emit-asm] [--emit-ir] [-O0]\n"
    "       Link C objects with repeatable --link-object FILE.o options.\n"
    "Build writes an executable beside the source by default.\n"
    "Emission flags also save OUTPUT.asm and OUTPUT.ir.\n";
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
    fprintf(stderr, "zc: %s failed\n", args[0]);
    exit(1);
  }
}
static char *tmp[4];
static char run_dir[] = "/tmp/zc-run.XXXXXX";
static bool have_run_dir;
static void cleanup(void) {
  for (int j = 0; j < 4; j++)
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
static void write_file(const char *path, Inst *ir, bool assembly) {
  FILE *f = fopen(path, "w");
  if (!f)
    fail(path);
  if (assembly)
    generate(f, ir);
  else
    dump_ir(f, ir);
  if (ferror(f) || fclose(f))
    fail(path);
}
static void publish(int index, const char *path) {
  if (rename(tmp[index], path))
    fail(path);
  free(tmp[index]);
  tmp[index] = NULL;
}
static void protect_inputs(const char *output, char **objects, size_t count) {
  protect_sources(output);
  struct stat target;
  if (stat(output, &target))
    return;
  for (size_t j = 0; j < count; j++) {
    struct stat input;
    if (!stat(objects[j], &input) && target.st_dev == input.st_dev &&
        target.st_ino == input.st_ino) {
      fprintf(stderr, "zc: refusing to overwrite link input '%s'\n",
              objects[j]);
      exit(1);
    }
  }
}
int main(int argc, char **argv) {
  char **objects = NULL;
  if (argc == 2 && !strcmp(argv[1], "--version")) {
    puts("Z Compiler 0.6.2\nTarget: x86_64-linux");
    return 0;
  }
  if (argc == 2 && !strcmp(argv[1], "--help")) {
    fputs(usage, stdout);
    return 0;
  }
  if (argc < 3)
    goto invalid;
  bool check = !strcmp(argv[1], "check");
  bool execute = !strcmp(argv[1], "run");
  bool assembly = false, ir_dump = false;
  if (check     ? argc != 3
      : execute ? argc > 3 && strcmp(argv[3], "--")
                : strcmp(argv[1], "build"))
    goto invalid;
  char *src = argv[2], *out = NULL;
  size_t len = strlen(src);
  if (len <= 2 || strcmp(src + len - 2, ".z"))
    goto invalid;
  objects = calloc((size_t)argc, sizeof *objects);
  if (!objects)
    fail("calloc");
  size_t object_count = 0;
  bool optimized = true;
  for (int j = 3; !execute && j < argc; j++) {
    if (!strcmp(argv[j], "-O0"))
      optimized = false;
    else if (!strcmp(argv[j], "--emit-asm"))
      assembly = true;
    else if (!strcmp(argv[j], "--emit-ir"))
      ir_dump = true;
    else if (!strcmp(argv[j], "--link-object") && j + 1 < argc) {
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
  Node *p = load_program(src);
  analyze(p);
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
  char *as = temporary(path, 0), *obj = temporary(path, 1),
       *exe = temporary(path, 2);
  write_file(as, ir, true);
  run_tool((char *[]){"nasm", "-f", "elf64", "-o", obj, as, NULL});
  const char *fixed[] = {"ld",          "-m", "elf_x86_64", "-z",
                         "noexecstack", "-o", exe,          obj};
  const size_t fixed_count = sizeof fixed / sizeof *fixed;
  char **link_args = calloc(fixed_count + object_count + 1, sizeof *link_args);
  if (!link_args)
    fail("calloc");
  for (size_t j = 0; j < fixed_count; j++)
    link_args[j] = (char *)fixed[j];
  for (size_t j = 0; j < object_count; j++)
    link_args[fixed_count + j] =
        objects[j][0] == '/' ? objects[j] : suffix("./", objects[j]);
  run_tool(link_args);
  for (size_t j = 0; j < object_count; j++)
    if (link_args[fixed_count + j] != objects[j])
      free(link_args[fixed_count + j]);
  free(link_args);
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
  if (assembly) {
    char *dest = suffix(path, ".asm");
    publish(0, dest);
    free(dest);
  }
  if (ir_dump) {
    char *dest = suffix(path, ".ir");
    write_file(temporary(path, 3), ir, false);
    publish(3, dest);
    free(dest);
  }
  publish(2, path);
  free(path);
  return 0;
invalid:
  free(objects);
  fputs(usage, stderr);
  return 2;
}
