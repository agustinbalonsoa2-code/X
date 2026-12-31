#pragma once

#include "z.h"
#include <limits.h>

typedef struct {
  unsigned char *data;
  size_t size, capacity;
} Bytes;

typedef struct ElfSymbol ElfSymbol;
typedef struct {
  Bytes text, rodata, relocations, rodata_relocations;
  ElfSymbol *symbols, *last_symbol;
  uint32_t symbol_count;
} ElfObject;

void bytes_append(Bytes *buffer, const void *data, size_t length);
void little_endian(Bytes *buffer, uint64_t value, unsigned width);
uint32_t elf_symbol(ElfObject *object, const char *name);
void elf_define(ElfObject *object, const char *name);
void elf_relocate(ElfObject *object, uint32_t symbol, uint32_t kind,
                  int64_t addend);
void elf_tarnix_module(ElfObject *object, const char *name,
                       const char *initializer);
void elf_write(ElfObject *object, FILE *output);
void elf_free(ElfObject *object);

// Symbol table entry for the read-only data section.
enum { SECTION_RODATA_SYMBOL = 1 };
