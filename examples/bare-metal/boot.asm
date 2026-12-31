; BIOS boot sector for the example image. The kernel occupies LBA 1 onward.
bits 16
org 0x7c00
%ifndef KERNEL_SECTORS
    %error KERNEL_SECTORS must be defined by the image build
%endif
%if KERNEL_SECTORS < 1 || KERNEL_SECTORS > 64
    %error Unsupported number of kernel sectors
%endif

    jmp 0:start
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    cld
    sti

    mov si, disk_packet
    mov ah, 0x42
    int 0x13
    jc disk_failure

    cli
    in al, 0x92
    and al, 0xfe
    or al, 2
    out 0x92, al                 ; Enable A20 using the PC system control port.

    xor ax, ax
    mov ds, ax
    mov es, ax
    cld
    mov di, 0x1000
    mov cx, 0x0c00
    xor eax, eax
    rep stosd                    ; Clear PML4, PDPT and page directory.
    mov dword [0x1000], 0x2003
    mov dword [0x2000], 0x3003
    mov dword [0x3000], 0x0083    ; Identity map the first 2 MiB.

    lgdt [gdt_descriptor]
    mov eax, cr4
    or eax, 1 << 5               ; PAE
    mov cr4, eax
    mov eax, 0x1000
    mov cr3, eax
    mov ecx, 0xc0000080          ; IA32_EFER
    rdmsr
    or eax, 1 << 8               ; Long mode enable.
    wrmsr
    mov eax, cr0
    or eax, 0x80000001           ; Paging and protected mode.
    mov cr0, eax
    jmp 0x08:long_mode

disk_failure:
    mov ax, 0x0e45               ; BIOS teletype: E
    mov bx, 0x0007
    int 0x10
    cli
.stop:
    hlt
    jmp .stop

bits 64
long_mode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov esp, 0x90000
    mov eax, 0x10000
    jmp rax

align 8, db 0
gdt:
    dq 0
    dq 0x00af9a000000ffff
    dq 0x00cf92000000ffff
gdt_end:
gdt_descriptor:
    dw gdt_end - gdt - 1
    dd gdt

align 4, db 0
disk_packet:
    db 0x10, 0
    dw KERNEL_SECTORS
    dw 0, 0x1000
    dq 1

times 510 - ($ - $$) db 0
dw 0xaa55
