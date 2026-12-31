bits 64
default rel
global kernel_entry, serial_read, serial_write
extern z_kernel_main, bss_start, bss_end

section .text.boot
kernel_entry:
    cld
    lea rdi, [bss_start]
    lea rcx, [bss_end]
    sub rcx, rdi
    xor eax, eax
    rep stosb
    call serial_init
    call z_kernel_main

    ; Optional QEMU debug-exit device. Otherwise stop on the halted CPU.
    mov dx, 0xf4
    mov eax, 0x10
    out dx, eax
    cli
.halt:
    hlt
    jmp .halt

section .text
serial_init:
    mov dx, 0x3f9
    xor eax, eax
    out dx, al                   ; Disable UART interrupts.
    mov dx, 0x3fb
    mov al, 0x80
    out dx, al                   ; Enable divisor latch.
    mov dx, 0x3f8
    mov al, 1
    out dx, al                   ; 115200 baud.
    inc dx
    xor eax, eax
    out dx, al
    mov dx, 0x3fb
    mov al, 3
    out dx, al                   ; Eight data bits, no parity, one stop bit.
    mov dx, 0x3fa
    mov al, 0xc7
    out dx, al
    mov dx, 0x3fc
    mov al, 0x0b
    out dx, al
    ret

serial_read:
    mov dx, 0x3fd
.wait:
    pause
    in al, dx
    test al, 1
    jz .wait
    mov dx, 0x3f8
    in al, dx
    movzx eax, al
    ret

serial_write:
    mov dx, 0x3fd
.wait:
    pause
    in al, dx
    test al, 0x20
    jz .wait
    mov dx, 0x3f8
    mov eax, edi
    out dx, al
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
