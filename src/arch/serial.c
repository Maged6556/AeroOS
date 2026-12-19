#include "arch/serial.h"

#define COM1 0x3f8u
#define UART_LSR 5u
#define UART_SCR 7u

static inline void out8(uint16_t port, uint8_t value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t in8(uint16_t port)
{
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

int serial_com1_init(void)
{
    out8(COM1 + 1u, 0x00u);
    out8(COM1 + UART_SCR, 0x55u);
    if (in8(COM1 + UART_SCR) != 0x55u)
        return 0;
    out8(COM1 + UART_SCR, 0xaau);
    if (in8(COM1 + UART_SCR) != 0xaau)
        return 0;

    out8(COM1 + 3u, 0x80u);
    out8(COM1 + 0u, 0x01u);
    out8(COM1 + 1u, 0x00u);
    out8(COM1 + 3u, 0x03u);
    out8(COM1 + 2u, 0xc7u);
    out8(COM1 + 4u, 0x0bu);
    return 1;
}

static int serial_com1_putc(char ch)
{
    uint32_t spin;

    for (spin = 0; spin < 100000u; ++spin) {
        if ((in8(COM1 + UART_LSR) & 0x20u) != 0) {
            out8(COM1, (uint8_t)ch);
            return 1;
        }
    }
    return 0;
}

void serial_com1_write(const char *text)
{
    if (text == 0)
        return;

    while (*text != '\0') {
        if (!serial_com1_putc(*text++))
            return;
    }
}
