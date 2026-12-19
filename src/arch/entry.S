.section .text
.global _start
.type _start, @function
_start:
    cli
    cld
    leaq kernel_stack_top(%rip), %rsp
    andq $-16, %rsp
    xorq %rbp, %rbp
    call kernel_main
1:
    cli
    hlt
    jmp 1b
.size _start, .-_start

.section .bss
.align 16
kernel_stack_bottom:
    .skip 65536
kernel_stack_top:

.section .note.GNU-stack,"",@progbits
