bits 64
default rel
global _start
%ifdef X_RUNTIME_OBJECT
extern x_main
global __xrt_rt_exit
global __xrt_rt_bool
global __xrt_rt_str
global __xrt_rt_char
global __xrt_rt_unsigned
global __xrt_rt_signed
global __xrt_signed_div
global __xrt_rt_bounds
global __xrt_write
global __xrt_write_error
global __xrt_read_byte
global __xrt_read_file_byte
global __xrt_put_byte
global __xrt_str_len
global __xrt_str_byte
global __xrt_argc
global __xrt_arg
global __xrt_open_read
global __xrt_create_file
global __xrt_close_file
global __xrt_read_block
global __xrt_write_block
%endif
section .rodata
__xrt_newline: db 10
__xrt_yes: dq 4
     db 116,114,117,101
__xrt_no: dq 5
    db 102,97,108,115,101
section .bss
align 8
__xrt_arg_count: resq 1
__xrt_argv: resq 1
__xrt_arg_cache: resq 1
section .text
_start:
    cld
    mov rax, [rsp]
    mov [__xrt_arg_count], rax
    lea rax, [rsp+8]
    mov [__xrt_argv], rax
    call x_main
    mov edi, eax
__xrt_rt_exit:
    mov eax, 60
    syscall
    ud2

; Write all bytes at rsi, retrying interrupted writes.
__xrt_write_all:
    mov edi, 1
__xrt_write_all_to_fd:
    test rdx, rdx
    jz .done
    mov eax, 1
    syscall
    cmp rax, -4
    je __xrt_write_all_to_fd
    test rax, rax
    jg .advance
    mov edi, 1
    jmp __xrt_rt_exit
.advance:
    add rsi, rax
    sub rdx, rax
    jmp __xrt_write_all_to_fd
.done:
    ret

__xrt_rt_bool:
    test rdi, rdi
    lea rdi, [__xrt_yes]
    lea rax, [__xrt_no]
    cmovz rdi, rax
__xrt_rt_str:
    test rdi, rdi
    jz .newline
    mov rdx, [rdi]
    lea rsi, [rdi+8]
    sub rsp, 8
    call __xrt_write_all
    add rsp, 8
.newline:
    lea rsi, [__xrt_newline]
    mov edx, 1
    jmp __xrt_write_all

__xrt_rt_char:
    mov [rsp-2], dil
    mov byte [rsp-1], 10
    lea rsi, [rsp-2]
    mov edx, 2
    jmp __xrt_write_all

; Format backwards into the System V red zone.
__xrt_rt_unsigned:
    xor r8d, r8d
    jmp __xrt_digits
__xrt_rt_signed:
    mov r8, rdi
    test rdi, rdi
    jns __xrt_digits
    neg rdi
__xrt_digits:
    mov rax, rdi
    mov ecx, 10
    lea rsi, [rsp-1]
    mov byte [rsi], 10
.loop:
    xor edx, edx
    div rcx
    add dl, 48
    dec rsi
    mov [rsi], dl
    test rax, rax
    jnz .loop
    test r8, r8
    jns .output
    dec rsi
    mov byte [rsi], 45
.output:
    mov rdx, rsp
    sub rdx, rsi
    jmp __xrt_write_all

__xrt_signed_div:
    cmp rcx, -1
    jne .divide
    neg rax
    xor edx, edx
    ret
.divide:
    cqo
    idiv rcx
    ret

__xrt_rt_bounds:
    mov edi, 70
    jmp __xrt_rt_exit

__xrt_write:
    mov eax, 1
    jmp __xrt_write_str
__xrt_write_error:
    mov eax, 2
__xrt_write_str:
    test rdi, rdi
    jz .done
    mov rdx, [rdi]
    lea rsi, [rdi+8]
    mov edi, eax
    jmp __xrt_write_all_to_fd
.done:
    ret

__xrt_read_byte:
    xor edi, edi
__xrt_read_file_byte:
    lea rsi, [rsp-1]
    mov edx, 1
.retry:
    xor eax, eax
    syscall
    cmp rax, -4
    je .retry
    test rax, rax
    js .error
    jz .eof
    movzx eax, byte [rsi]
    ret
.eof:
    mov rax, -1
    ret
.error:
    mov rax, -2
    ret

__xrt_put_byte:
    cmp rdi, 255
    ja .invalid
    sub rsp, 8
    mov [rsp], dil
    mov rsi, rsp
    mov edx, 1
    call __xrt_write_all
    add rsp, 8
    mov eax, 1
    ret
.invalid:
    xor eax, eax
    ret

__xrt_str_len:
    xor eax, eax
    test rdi, rdi
    jz .done
    mov rax, [rdi]
.done:
    ret

__xrt_str_byte:
    test rdi, rdi
    jz .outside
    cmp rsi, [rdi]
    jae .outside
    movzx eax, byte [rdi+rsi+8]
    ret
.outside:
    mov rax, -1
    ret

__xrt_argc:
    mov rax, [__xrt_arg_count]
    ret

; Copy each requested argument into immutable X string storage once.
__xrt_arg:
    cmp rdi, [__xrt_arg_count]
    jae .outside
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov rax, [__xrt_arg_cache]
    test rax, rax
    jnz .cache_ready
    mov rsi, [__xrt_arg_count]
    shl rsi, 3
    call __xrt_alloc
    mov [__xrt_arg_cache], rax
.cache_ready:
    mov rax, [rax+rbx*8]
    test rax, rax
    jnz .done
    mov r12, [__xrt_argv]
    mov r12, [r12+rbx*8]
    xor r13d, r13d
.count:
    cmp byte [r12+r13], 0
    je .copy
    inc r13
    jmp .count
.copy:
    lea rsi, [r13+8]
    call __xrt_alloc
    mov [rax], r13
    mov rcx, r13
    mov rsi, r12
    lea rdi, [rax+8]
    rep movsb
    mov rdx, [__xrt_arg_cache]
    mov [rdx+rbx*8], rax
.done:
    pop r13
    pop r12
    pop rbx
    ret
.outside:
    xor eax, eax
    ret

; Reserve zeroed anonymous storage. The process owns it until exit.
__xrt_alloc:
    xor edi, edi
    mov edx, 3
    mov r10d, 34
    mov r8, -1
    xor r9d, r9d
    mov eax, 9
    syscall
    cmp rax, -4095
    jae .failed
    ret
.failed:
    mov edi, 1
    jmp __xrt_rt_exit

__xrt_open_read:
    mov r8d, 0x80000             ; O_CLOEXEC | O_RDONLY
    xor r10d, r10d
    jmp __xrt_open_path
__xrt_create_file:
    mov r8d, 0x800c1             ; O_CLOEXEC | O_EXCL | O_CREAT | O_WRONLY
    mov r10d, 0o666
__xrt_open_path:
    test rdi, rdi
    jz .invalid
    mov rdx, [rdi]
    test rdx, rdx
    jz .invalid
    cmp rdx, 4095
    ja .invalid
    lea rsi, [rdi+8]
    mov rdi, rsi
    mov rcx, rdx
    xor eax, eax
    repne scasb
    je .invalid
    sub rsp, 4096
    mov rdi, rsp
    mov rcx, rdx
    rep movsb
    mov byte [rdi], 0
    mov edi, -100
    mov rsi, rsp
    mov edx, r8d
.retry:
    mov eax, 257
    syscall
    cmp rax, -4
    je .retry
    add rsp, 4096
    test rax, rax
    js .invalid
    ret
.invalid:
    mov rax, -1
    ret

__xrt_close_file:
    mov eax, 3
    syscall
    test rax, rax
    sete al
    movzx eax, al
    ret

; A single successful transfer can be shorter than the requested count.
__xrt_read_block:
    xor r8d, r8d
    jmp __xrt_transfer
__xrt_write_block:
    mov r8d, 1
__xrt_transfer:
    test edx, edx
    js .failed
    mov edx, edx
.retry:
    mov eax, r8d
    syscall
    cmp rax, -4
    je .retry
    test rax, rax
    js .failed
    ret
.failed:
    mov rax, -1
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
section .text
