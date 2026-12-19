#include "arch/interrupts.h"
#include "core/panic.h"

#include <stdint.h>

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} descriptor_pointer_t;

typedef struct __attribute__((packed)) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t attributes;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} idt_gate_t;

typedef struct __attribute__((packed)) {
    uint32_t reserved0;
    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved1;
    uint64_t ist1;
    uint64_t ist2;
    uint64_t ist3;
    uint64_t ist4;
    uint64_t ist5;
    uint64_t ist6;
    uint64_t ist7;
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iomap_base;
} tss_t;

extern void arch_load_gdt(const descriptor_pointer_t *pointer);
extern uint8_t kernel_stack_top[];
extern void isr0(void);
extern void isr1(void);
extern void isr2(void);
extern void isr3(void);
extern void isr4(void);
extern void isr5(void);
extern void isr6(void);
extern void isr7(void);
extern void isr8(void);
extern void isr9(void);
extern void isr10(void);
extern void isr11(void);
extern void isr12(void);
extern void isr13(void);
extern void isr14(void);
extern void isr15(void);
extern void isr16(void);
extern void isr17(void);
extern void isr18(void);
extern void isr19(void);
extern void isr20(void);
extern void isr21(void);
extern void isr22(void);
extern void isr23(void);
extern void isr24(void);
extern void isr25(void);
extern void isr26(void);
extern void isr27(void);
extern void isr28(void);
extern void isr29(void);
extern void isr30(void);
extern void isr31(void);
extern void isr_unexpected(void);

static uint64_t gdt[5] __attribute__((aligned(16)));
static idt_gate_t idt[256] __attribute__((aligned(16)));
static tss_t tss;
static uint8_t double_fault_stack[16384] __attribute__((aligned(16)));

static void idt_set_gate(uint8_t vector, void (*handler)(void), uint8_t ist)
{
    uint64_t address = (uint64_t)(uintptr_t)handler;
    idt_gate_t *gate = &idt[vector];

    gate->offset_low = (uint16_t)address;
    gate->selector = 0x08u;
    gate->ist = ist & 7u;
    gate->attributes = 0x8eu;
    gate->offset_mid = (uint16_t)(address >> 16);
    gate->offset_high = (uint32_t)(address >> 32);
    gate->reserved = 0;
}

static void gdt_set_tss(uint64_t base, uint32_t limit)
{
    gdt[3] = (limit & 0xffffu) |
             ((base & 0xffffffu) << 16) |
             (0x89ull << 40) |
             (((uint64_t)limit & 0xf0000u) << 32) |
             ((base & 0xff000000ull) << 32);
    gdt[4] = base >> 32;
}

void arch_exception_handler(uint64_t vector, uint64_t error,
                            uint64_t rip, uint64_t cr2)
{
    static const char *const reasons[32] = {
        "Divide error", "Debug exception", "Non-maskable interrupt",
        "Breakpoint", "Overflow", "Bound range exceeded",
        "Invalid opcode", "Device not available", "Double fault",
        "Coprocessor segment overrun", "Invalid TSS", "Segment not present",
        "Stack-segment fault", "General protection fault", "Page fault",
        "Reserved exception", "x87 floating-point exception",
        "Alignment check", "Machine check", "SIMD floating-point exception",
        "Virtualization exception", "Control protection exception",
        "Reserved exception", "Reserved exception", "Reserved exception",
        "Reserved exception", "Reserved exception", "Reserved exception",
        "Hypervisor injection exception", "VMM communication exception",
        "Security exception", "Reserved exception"
    };

    if (vector < 32u)
        aero_panic(reasons[vector], rip, cr2, error);
    aero_panic("Unexpected interrupt", rip, cr2, error);
}

void arch_interrupts_init(void)
{
    static void (*const exception_stubs[32])(void) = {
        isr0, isr1, isr2, isr3, isr4, isr5, isr6, isr7,
        isr8, isr9, isr10, isr11, isr12, isr13, isr14, isr15,
        isr16, isr17, isr18, isr19, isr20, isr21, isr22, isr23,
        isr24, isr25, isr26, isr27, isr28, isr29, isr30, isr31
    };
    descriptor_pointer_t gdtr;
    descriptor_pointer_t idtr;

    __asm__ volatile("cli");
    gdt[1] = 0x00af9a000000ffffull;
    gdt[2] = 0x00cf92000000ffffull;
    tss.rsp0 = (uint64_t)(uintptr_t)kernel_stack_top;
    tss.ist1 = (uint64_t)(uintptr_t)double_fault_stack +
               sizeof(double_fault_stack);
    tss.iomap_base = sizeof(tss);
    gdt_set_tss((uint64_t)(uintptr_t)&tss, sizeof(tss) - 1u);

    gdtr.limit = sizeof(gdt) - 1u;
    gdtr.base = (uint64_t)(uintptr_t)gdt;
    arch_load_gdt(&gdtr);

    for (uint32_t vector = 0; vector < 256u; ++vector)
        idt_set_gate((uint8_t)vector, isr_unexpected, 0);
    for (uint32_t vector = 0; vector < 32u; ++vector)
        idt_set_gate((uint8_t)vector, exception_stubs[vector],
                     vector == 8u ? 1u : 0u);

    idtr.limit = sizeof(idt) - 1u;
    idtr.base = (uint64_t)(uintptr_t)idt;
    __asm__ volatile("lidt %0" : : "m"(idtr));
}
