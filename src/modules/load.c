#include "x.h"
#include <errno.h>
#include <sys/stat.h>

// The active flag marks modules whose imports are being traversed.
typedef struct Module {
  const char *path;
  struct stat file;
  bool active;
  struct Module *next;
} Module;
static Module *modules;
static size_t files, bytes;
static const char *current_path;

static bool legacy_source_path(const char *path) {
  size_t len = strlen(path);
  return len > 2 && !strcmp(path + len - 2, ".z");
}

bool source_path_supported(const char *path) {
  size_t len = strlen(path);
  return len > 2 && (!strcmp(path + len - 2, ".x") || legacy_source_path(path));
}

static Node *load(const char *path, Token *at);
static Node *import_file(Token *name) {
  if (name->len < 3 || name->text[0] == '/' ||
      strlen(name->text) != name->len || !source_path_supported(name->text))
    error(name, 6,
          "expected a relative .x import path (legacy .z is accepted)");
  const char *parent = current_path;
  size_t prefix = (size_t)(strrchr(parent, '/') - parent) + 1;
  char *path = malloc(prefix + name->len + 1);
  if (!path) {
    perror("malloc");
    exit(1);
  }
  memcpy(path, parent, prefix);
  memcpy(path + prefix, name->text, name->len + 1);
  Node *result = load(path, name);
  free(path);
  return result;
}

static Node *load(const char *path, Token *at) {
  char *canonical = realpath(path, NULL);
  if (!canonical && at && errno == ENOENT && legacy_source_path(path)) {
    char *migrated = strdup(path);
    if (!migrated) {
      perror("strdup");
      exit(1);
    }
    migrated[strlen(migrated) - 1] = 'x';
    canonical = realpath(migrated, NULL);
    free(migrated);
  }
  if (!canonical) {
    if (at)
      error(at, 6, "cannot resolve import '%s'", at->text);
    perror(path);
    exit(1);
  }
  for (Module *m = modules; m; m = m->next) {
    if (strcmp(m->path, canonical))
      continue;
    free(canonical);
    if (m->active)
      error(at, 6, "cyclic import of '%s'", at->text);
    return NULL;
  }
  if (++files > 64)
    error(at, 6, "program exceeds 64 source files");
  Module *m = allocx(sizeof *m);
  m->path = canonical;
  if (stat(canonical, &m->file) || !S_ISREG(m->file.st_mode)) {
    if (at)
      error(at, 6, "import must be a regular file");
    fprintf(stderr, "xc: expected regular source file '%s'\n", path);
    exit(1);
  }
  m->active = true;
  m->next = modules;
  modules = m;
  Source *source = read_source(canonical);
  if (!at)
    source->path = path;
  bytes += source->length;
  Token *tokens = tokenize(source);
  if (bytes > 4 * 1024 * 1024)
    error(tokens, 6, "program source exceeds 4 MiB");
  const char *previous_path = current_path;
  current_path = canonical;
  Node *nodes = parse(tokens, import_file);
  current_path = previous_path;
  m->active = false;
  if (!nodes && !at)
    error(tokens, 4, "empty program");
  return nodes;
}
Node *load_program(const char *path) { return load(path, NULL); }

void protect_sources(const char *output) {
  struct stat candidate;
  if (stat(output, &candidate))
    return;
  for (Module *m = modules; m; m = m->next) {
    if (m->file.st_dev == candidate.st_dev &&
        m->file.st_ino == candidate.st_ino) {
      fprintf(stderr, "xc: refusing to overwrite input '%s'\n", m->path);
      exit(1);
    }
  }
}
