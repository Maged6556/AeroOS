.section .text
.global aero_asm_rdtsc_raw
.type aero_asm_rdtsc_raw, @function
aero_asm_rdtsc_raw:
    rdtsc
    shlq $32, %rdx
    orq %rdx, %rax
    ret
.size aero_asm_rdtsc_raw, .-aero_asm_rdtsc_raw

.section .note.GNU-stack,"",@progbits
