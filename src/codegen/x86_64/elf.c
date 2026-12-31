#include "native.h"
#include <elf.h>

enum {
  NULL_SECTION,
  TEXT,
  RODATA,
  RELA_TEXT,
  RELA_RODATA,
  SYMTAB,
  STRTAB,
  SHSTRTAB,
  GNU_STACK,
  SECTION_COUNT
};

struct ElfSymbol {
  const char *name;
  uint32_t index;
  uint16_t section;
  size_t offset, size;
  ElfSymbol *next;
};

void bytes_append(Bytes *buffer, const void *data, size_t length) {
  if (!length)
    return;
  if (length > SIZE_MAX - buffer->size)
    abort();
  size_t end = buffer->size + length;
  if (end > buffer->capacity) {
    size_t capacity = buffer->capacity ? buffer->capacity : 256;
    while (capacity < end)
      capacity = capacity <= SIZE_MAX / 2 ? capacity * 2 : end;
    unsigned char *grown = realloc(buffer->data, capacity);
    if (!grown) {
      perror("realloc");
      exit(1);
    }
    buffer->data = grown;
    buffer->capacity = capacity;
  }
  memcpy(buffer->data + buffer->size, data, length);
  buffer->size = end;
}

void little_endian(Bytes *buffer, uint64_t value, unsigned width) {
  unsigned char bytes[8];
  for (unsigned j = 0; j < width; ++j) {
    bytes[j] = (unsigned char)value;
    value >>= 8;
  }
  bytes_append(buffer, bytes, width);
}

static ElfSymbol *symbol(ElfObject *object, const char *name) {
  for (ElfSymbol *s = object->symbols; s; s = s->next)
    if (!strcmp(s->name, name))
      return s;
  ElfSymbol *s = allocx(sizeof *s);
  char *copy = allocx(strlen(name) + 1);
  strcpy(copy, name);
  s->name = copy;
  s->index = 2 + object->symbol_count++;
  if (object->last_symbol)
    object->last_symbol->next = s;
  else
    object->symbols = s;
  object->last_symbol = s;
  return s;
}

uint32_t elf_symbol(ElfObject *object, const char *name) {
  return symbol(object, name)->index;
}

void elf_define(ElfObject *object, const char *name) {
  ElfSymbol *s = symbol(object, name);
  s->section = TEXT;
  s->offset = object->text.size;
}

static void relocation(Bytes *section, Bytes *table, uint32_t index,
                       uint32_t kind, int64_t addend, unsigned width) {
  Elf64_Rela relocation = {
      .r_offset = section->size,
      .r_info = ELF64_R_INFO(index, kind),
      .r_addend = addend,
  };
  bytes_append(table, &relocation, sizeof relocation);
  little_endian(section, 0, width);
}
void elf_relocate(ElfObject *object, uint32_t index, uint32_t kind,
                  int64_t addend) {
  relocation(&object->text, &object->relocations, index, kind, addend, 4);
}

static uint32_t add_string(Bytes *table, const char *name) {
  if (table->size > UINT32_MAX)
    abort();
  uint32_t offset = (uint32_t)table->size;
  bytes_append(table, name, strlen(name) + 1);
  return offset;
}

static void aligned(Bytes *file, size_t align) {
  static const unsigned char zero[8];
  size_t padding = (align - file->size % align) % align;
  bytes_append(file, zero, padding);
}

void elf_tarnix_module(ElfObject *object, const char *name,
                       const char *initializer) {
  enum { ABI_VERSION = 1, DESCRIPTOR_SIZE = 24 };
  Bytes *data = &object->rodata;
  aligned(data, 8);
  char symbol_name[73];
  snprintf(symbol_name, sizeof symbol_name, "x_module_%s", name);
  ElfSymbol *descriptor = symbol(object, symbol_name);
  descriptor->section = RODATA;
  descriptor->offset = data->size;
  descriptor->size = DESCRIPTOR_SIZE;
  int64_t name_offset = (int64_t)data->size + DESCRIPTOR_SIZE;
  // uint32_t abi, four padding bytes, const char *name, bool
  // (*initialize)(void).
  little_endian(data, ABI_VERSION, 8);
  relocation(data, &object->rodata_relocations, SECTION_RODATA_SYMBOL,
             R_X86_64_64, name_offset, 8);
  relocation(data, &object->rodata_relocations, elf_symbol(object, initializer),
             R_X86_64_64, 0, 8);
  bytes_append(data, name, strlen(name) + 1);
}

void elf_write(ElfObject *object, FILE *output) {
  // Fields below use the native little-endian Linux x86-64 ELF layout.
  const uint16_t endian = 1;
  if (*(const unsigned char *)&endian != 1)
    abort();
  Bytes symbols = {0}, strings = {0}, sections = {0}, file = {0};
  add_string(&strings, "");
  add_string(&sections, "");
  Elf64_Sym entry = {0};
  bytes_append(&symbols, &entry, sizeof entry);
  entry.st_info = ELF64_ST_INFO(STB_LOCAL, STT_SECTION);
  entry.st_shndx = RODATA;
  bytes_append(&symbols, &entry, sizeof entry);
  for (ElfSymbol *s = object->symbols; s; s = s->next) {
    entry = (Elf64_Sym){
        .st_name = add_string(&strings, s->name),
        .st_info = ELF64_ST_INFO(STB_GLOBAL,
                                 s->section == RODATA ? STT_OBJECT : STT_FUNC),
        .st_shndx = s->section,
        .st_value = s->offset,
        .st_size = s->size,
    };
    bytes_append(&symbols, &entry, sizeof entry);
  }

  static const char *const names[SECTION_COUNT] = {
      "",        ".text",   ".rodata",   ".rela.text",      ".rela.rodata",
      ".symtab", ".strtab", ".shstrtab", ".note.GNU-stack",
  };
  uint32_t labels[SECTION_COUNT] = {0};
  for (size_t j = 1; j < SECTION_COUNT; ++j)
    labels[j] = add_string(&sections, names[j]);

  Elf64_Shdr headers[SECTION_COUNT] = {
      [TEXT] = {.sh_type = SHT_PROGBITS,
                .sh_flags = SHF_ALLOC | SHF_EXECINSTR,
                .sh_addralign = 8},
      [RODATA] = {.sh_type = SHT_PROGBITS,
                  .sh_flags = SHF_ALLOC,
                  .sh_addralign = 8},
      [RELA_TEXT] = {.sh_type = SHT_RELA,
                     .sh_flags = SHF_INFO_LINK,
                     .sh_link = SYMTAB,
                     .sh_info = TEXT,
                     .sh_addralign = 8,
                     .sh_entsize = sizeof(Elf64_Rela)},
      [RELA_RODATA] = {.sh_type = SHT_RELA,
                       .sh_flags = SHF_INFO_LINK,
                       .sh_link = SYMTAB,
                       .sh_info = RODATA,
                       .sh_addralign = 8,
                       .sh_entsize = sizeof(Elf64_Rela)},
      [SYMTAB] = {.sh_type = SHT_SYMTAB,
                  .sh_link = STRTAB,
                  .sh_info = 2,
                  .sh_addralign = 8,
                  .sh_entsize = sizeof(Elf64_Sym)},
      [STRTAB] = {.sh_type = SHT_STRTAB, .sh_addralign = 1},
      [SHSTRTAB] = {.sh_type = SHT_STRTAB, .sh_addralign = 1},
      [GNU_STACK] = {.sh_type = SHT_PROGBITS, .sh_addralign = 1},
  };
  const Bytes empty = {0};
  const Bytes *payload[SECTION_COUNT] = {
      NULL,
      &object->text,
      &object->rodata,
      &object->relocations,
      &object->rodata_relocations,
      &symbols,
      &strings,
      &sections,
      &empty,
  };
  Elf64_Ehdr header = {
      .e_ident = {ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3, ELFCLASS64, ELFDATA2LSB,
                  EV_CURRENT},
      .e_type = ET_REL,
      .e_machine = EM_X86_64,
      .e_version = EV_CURRENT,
      .e_ehsize = sizeof(Elf64_Ehdr),
      .e_shentsize = sizeof(Elf64_Shdr),
      .e_shnum = SECTION_COUNT,
      .e_shstrndx = SHSTRTAB,
  };
  bytes_append(&file, &header, sizeof header);
  for (size_t j = 1; j < SECTION_COUNT; ++j) {
    aligned(&file, headers[j].sh_addralign);
    headers[j].sh_name = labels[j];
    headers[j].sh_offset = file.size;
    headers[j].sh_size = payload[j]->size;
    bytes_append(&file, payload[j]->data, payload[j]->size);
  }
  aligned(&file, 8);
  header.e_shoff = file.size;
  bytes_append(&file, headers, sizeof headers);
  memcpy(file.data, &header, sizeof header);
  if (fwrite(file.data, 1, file.size, output) != file.size) {
    perror("writing ELF object");
    exit(1);
  }
  free(file.data);
  free(sections.data);
  free(strings.data);
  free(symbols.data);
}

void elf_free(ElfObject *object) {
  free(object->text.data);
  free(object->rodata.data);
  free(object->relocations.data);
  free(object->rodata_relocations.data);
}
