#include "core/panic.h"

#include "arch/serial.h"

static void write_hex64(uint64_t value)
{
    static const char digits[] = "0123456789abcdef";
    char text[17];
    uint32_t i;

    for (i = 0; i < 16; ++i) {
        uint32_t shift = (15u - i) * 4u;
        text[i] = digits[(value >> shift) & 0x0fu];
    }
    text[16] = '\0';
    serial_com1_write(text);
}

_Noreturn void aero_panic(const char *reason, uint64_t rip,
                          uint64_t cr2, uint64_t error_code)
{
    (void)serial_com1_init();
    serial_com1_write("\r\nAeroOS PANIC: ");
    serial_com1_write(reason != 0 ? reason : "unspecified");
    serial_com1_write("\r\nRIP=0x");
    write_hex64(rip);
    serial_com1_write(" CR2=0x");
    write_hex64(cr2);
    serial_com1_write(" err_code=0x");
    write_hex64(error_code);
    serial_com1_write("\r\nSystem halted.\r\n");
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}
