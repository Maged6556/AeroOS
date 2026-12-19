.section .text
.code64

.global arch_load_gdt
.type arch_load_gdt, @function
arch_load_gdt:
    lgdt (%rdi)
    pushq $0x08
    leaq 1f(%rip), %rax
    pushq %rax
    lretq
1:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    movw $0x18, %ax
    ltr %ax
    ret
.size arch_load_gdt, .-arch_load_gdt

.macro ISR_NOERR number
.global isr\number
.type isr\number, @function
isr\number:
    pushq $0
    pushq $\number
    jmp isr_common
.endm

.macro ISR_ERROR number
.global isr\number
.type isr\number, @function
isr\number:
    pushq $\number
    jmp isr_common
.endm

ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERROR 8
ISR_NOERR 9
ISR_ERROR 10
ISR_ERROR 11
ISR_ERROR 12
ISR_ERROR 13
ISR_ERROR 14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERROR 17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERROR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERROR 29
ISR_ERROR 30
ISR_NOERR 31

.global isr_unexpected
.type isr_unexpected, @function
isr_unexpected:
    pushq $0
    pushq $255
    jmp isr_common

.type isr_common, @function
isr_common:
    cli
    cld
    movq 0(%rsp), %rdi
    movq 8(%rsp), %rsi
    movq 16(%rsp), %rdx
    movq %cr2, %rcx
    andq $-16, %rsp
    call arch_exception_handler
2:
    hlt
    jmp 2b

.section .note.GNU-stack,"",@progbits
