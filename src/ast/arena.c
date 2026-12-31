#include "x.h"
#include <stddef.h>

// Tokens, nodes, symbols and instructions share one compilation lifetime.
typedef struct Block {
  struct Block *next;
  size_t used;
  max_align_t data[2048];
} Block;
static Block *blocks;
void *allocx(size_t n) {
  size_t units = (n + sizeof(max_align_t) - 1) / sizeof(max_align_t);
  if (units > 2048) {
    fprintf(stderr, "Allocation too large\n");
    exit(1);
  }
  if (!blocks || blocks->used + units > 2048) {
    Block *b = calloc(1, sizeof *b);
    if (!b) {
      perror("calloc");
      exit(1);
    }
    b->next = blocks;
    blocks = b;
  }
  void *p = blocks->data + blocks->used;
  blocks->used += units;
  return p;
}
