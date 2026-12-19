.section .text
.global _start
.type _start, @function
_start:
    cli
    cld
    movq %cr0, %rax
    andq $-13, %rax
    movq %rax, %cr0
    movq %cr4, %rax
    orq $0x600, %rax
    movq %rax, %cr4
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
.global kernel_stack_top
kernel_stack_top:

.section .note.GNU-stack,"",@progbits
