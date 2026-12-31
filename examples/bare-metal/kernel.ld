ENTRY(kernel_entry)

PHDRS {
    code PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x10000;
    .text : {
        KEEP(*(.text.boot))
        *(.text .text.*)
    } :code
    .rodata : { *(.rodata .rodata.*) } :code
    .data : { *(.data .data.*) } :data
    .bss (NOLOAD) : {
        bss_start = .;
        *(.bss .bss.* COMMON)
        bss_end = .;
    } :data
    /DISCARD/ : { *(.note.GNU-stack) *(.comment) }
    ASSERT(kernel_entry == 0x10000, "Boot sector entry address mismatch")
    ASSERT(bss_end <= 0x80000, "Kernel overlaps reserved stack space")
}
