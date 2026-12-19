#include "arch/boot_caps.h"

static uint32_t channel(uint8_t value, uint8_t size, uint8_t shift)
{
    uint32_t maximum;

    if (size == 0 || size > 8 || shift >= 32)
        return 0;
    maximum = (1u << size) - 1u;
    return (((uint32_t)value * maximum / 255u) << shift);
}

static uint32_t color(const boot_framebuffer_t *fb, uint8_t red,
                      uint8_t green, uint8_t blue)
{
    return channel(red, fb->red_mask_size, fb->red_mask_shift) |
           channel(green, fb->green_mask_size, fb->green_mask_shift) |
           channel(blue, fb->blue_mask_size, fb->blue_mask_shift);
}

static void fill_rect(const boot_framebuffer_t *fb, uint64_t x, uint64_t y,
                      uint64_t width, uint64_t height, uint32_t pixel)
{
    uint64_t end_x = x + width;
    uint64_t end_y = y + height;

    if (end_x < x || end_y < y)
        return;
    if (end_x > fb->width)
        end_x = fb->width;
    if (end_y > fb->height)
        end_y = fb->height;

    for (uint64_t row = y; row < end_y; ++row) {
        volatile uint32_t *line = (volatile uint32_t *)(
            fb->address + row * fb->pitch);
        for (uint64_t column = x; column < end_x; ++column)
            line[column] = pixel;
    }
}

static const uint8_t *glyph(char value)
{
    static const uint8_t a[7] = {14, 17, 17, 31, 17, 17, 17};
    static const uint8_t b[7] = {30, 17, 17, 30, 17, 17, 30};
    static const uint8_t c[7] = {14, 17, 16, 16, 16, 17, 14};
    static const uint8_t d[7] = {30, 17, 17, 17, 17, 17, 30};
    static const uint8_t e[7] = {31, 16, 16, 30, 16, 16, 31};
    static const uint8_t f[7] = {31, 16, 16, 30, 16, 16, 16};
    static const uint8_t h[7] = {17, 17, 17, 31, 17, 17, 17};
    static const uint8_t i[7] = {14, 4, 4, 4, 4, 4, 14};
    static const uint8_t l[7] = {16, 16, 16, 16, 16, 16, 31};
    static const uint8_t n[7] = {17, 25, 25, 21, 19, 19, 17};
    static const uint8_t m[7] = {17, 27, 21, 21, 17, 17, 17};
    static const uint8_t o[7] = {14, 17, 17, 17, 17, 17, 14};
    static const uint8_t p[7] = {30, 17, 17, 30, 16, 16, 16};
    static const uint8_t r[7] = {30, 17, 17, 30, 20, 18, 17};
    static const uint8_t s[7] = {15, 16, 16, 14, 1, 1, 30};
    static const uint8_t t[7] = {31, 4, 4, 4, 4, 4, 4};
    static const uint8_t u[7] = {17, 17, 17, 17, 17, 17, 14};
    static const uint8_t v[7] = {17, 17, 17, 17, 17, 10, 4};
    static const uint8_t w[7] = {17, 17, 17, 21, 21, 21, 10};
    static const uint8_t y[7] = {17, 17, 10, 4, 4, 4, 4};

    switch (value) {
    case 'A': return a;
    case 'B': return b;
    case 'C': return c;
    case 'D': return d;
    case 'E': return e;
    case 'F': return f;
    case 'H': return h;
    case 'I': return i;
    case 'L': return l;
    case 'N': return n;
    case 'M': return m;
    case 'O': return o;
    case 'P': return p;
    case 'R': return r;
    case 'S': return s;
    case 'T': return t;
    case 'U': return u;
    case 'V': return v;
    case 'W': return w;
    case 'Y': return y;
    default: return 0;
    }
}

static void draw_text(const boot_framebuffer_t *fb, const char *text,
                      uint64_t x, uint64_t y, uint64_t scale,
                      uint32_t pixel)
{
    for (uint64_t index = 0; text[index] != '\0'; ++index) {
        const uint8_t *rows = glyph(text[index]);
        if (rows != 0) {
            for (uint64_t row = 0; row < 7; ++row) {
                for (uint64_t column = 0; column < 5; ++column) {
                    if ((rows[row] & (1u << (4u - column))) != 0)
                        fill_rect(fb, x + column * scale, y + row * scale,
                                  scale, scale, pixel);
                }
            }
        }
        x += 6 * scale;
    }
}

static uint64_t text_width(const char *text, uint64_t scale)
{
    uint64_t characters = 0;
    while (text[characters] != '\0')
        ++characters;
    return characters == 0 ? 0 : (characters * 6u - 1u) * scale;
}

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

static int wait_input_clear(void)
{
    for (uint32_t spin = 0; spin < 100000u; ++spin) {
        if ((in8(0x64u) & 2u) == 0)
            return 1;
    }
    return 0;
}

static int wait_output_ready(void)
{
    for (uint32_t spin = 0; spin < 100000u; ++spin) {
        if ((in8(0x64u) & 1u) != 0)
            return 1;
    }
    return 0;
}

static void mouse_init(void)
{
    for (uint32_t i = 0; i < 32u && (in8(0x64u) & 1u) != 0; ++i)
        (void)in8(0x60u);
    if (!wait_input_clear())
        return;
    out8(0x64u, 0xa8u);
    if (!wait_input_clear())
        return;
    out8(0x64u, 0xd4u);
    if (!wait_input_clear())
        return;
    out8(0x60u, 0xf4u);
    if (wait_output_ready())
        (void)in8(0x60u);
}

static void reboot_vm(void)
{
    __asm__ volatile("cli");
    if (wait_input_clear())
        out8(0x64u, 0xfeu);
    for (;;)
        __asm__ volatile("hlt");
}

static void poweroff_vm(void)
{
    __asm__ volatile("cli");
    __asm__ volatile("outw %0, %1" : : "a"((uint16_t)0x2000u), "Nd"((uint16_t)0x0604u));
    __asm__ volatile("outw %0, %1" : : "a"((uint16_t)0x2000u), "Nd"((uint16_t)0xb004u));
    for (;;)
        __asm__ volatile("hlt");
}

static void draw_button(const boot_framebuffer_t *fb, uint64_t x, uint64_t y,
                        uint64_t width, uint64_t height, uint64_t scale,
                        const char *label, int selected)
{
    uint32_t panel = color(fb, selected ? 29u : 20u,
                          selected ? 87u : 34u, selected ? 91u : 56u);
    uint32_t text = color(fb, 232u, 246u, 255u);
    uint64_t text_width = 0;

    for (uint64_t i = 0; label[i] != '\0'; ++i)
        text_width += 6u * scale;
    if (text_width >= 6u * scale)
        text_width -= 6u * scale;
    fill_rect(fb, x, y, width, height, panel);
    if (selected)
        fill_rect(fb, x, y, 4u, height, color(fb, 42u, 211u, 190u));
    draw_text(fb, label, x + (width - text_width) / 2u,
              y + (height - 7u * scale) / 2u, scale, text);
}

static void draw_cursor(const boot_framebuffer_t *fb, uint64_t x, uint64_t y)
{
    uint32_t white = color(fb, 255u, 255u, 255u);
    for (uint64_t row = 0; row < 13u; ++row)
        fill_rect(fb, x, y + row, 1u, row / 2u + 1u, white);
}

static void draw_desktop(const boot_framebuffer_t *fb, uint64_t scale,
                         uint32_t selected, uint32_t status,
                         uint64_t mouse_x, uint64_t mouse_y)
{
    uint64_t cx = fb->width / 2u;
    uint64_t cy = fb->height / 2u;
    uint64_t card_width = fb->width * 7u / 10u;
    uint64_t card_x = (fb->width - card_width) / 2u;
    uint64_t card_y = fb->height / 12u;
    uint64_t button_h = 9u * scale;
    uint64_t gap = 2u * scale;
    uint64_t panel_y = cy + 2u * scale;
    uint64_t button_width = card_width * 3u / 4u;
    uint64_t button_x = cx - button_width / 2u;

    fill_rect(fb, 0, 0, fb->width, fb->height, color(fb, 8u, 14u, 30u));
    fill_rect(fb, 0, 0, fb->width, 5u * scale,
              color(fb, 42u, 211u, 190u));
    fill_rect(fb, card_x, card_y, card_width, fb->height - 2u * card_y,
              color(fb, 15u, 27u, 49u));
    draw_text(fb, "AERO OS", cx - text_width("AERO OS", scale) / 2u,
              card_y + 7u * scale,
              scale, color(fb, 232u, 246u, 255u));
    draw_text(fb, "VM READY", cx - text_width("VM READY", scale / 2u) / 2u,
              card_y + 17u * scale,
              scale / 2u, color(fb, 42u, 211u, 190u));

    draw_button(fb, button_x, panel_y, button_width,
                button_h, scale, "ABOUT", selected == 0u);
    draw_button(fb, button_x, panel_y + button_h + gap,
                button_width, button_h, scale, "RESTART", selected == 1u);
    draw_button(fb, button_x,
                panel_y + 2u * (button_h + gap), button_width,
                button_h, scale, "POWER OFF", selected == 2u);

    if (status != 0)
        draw_text(fb, "SYSTEM READY",
                  cx - text_width("SYSTEM READY", scale / 2u) / 2u,
                  panel_y - 12u * scale, scale / 2u,
                  color(fb, 150u, 225u, 190u));
    else
        draw_text(fb, "SELECT AN OPTION",
                  cx - text_width("SELECT AN OPTION", scale / 2u) / 2u,
                  panel_y - 12u * scale, scale / 2u,
                  color(fb, 150u, 175u, 205u));
    draw_text(fb, "ARROWS ENTER OR MOUSE",
              cx - text_width("ARROWS ENTER OR MOUSE", scale / 2u) / 2u,
              fb->height - 12u * scale, scale / 2u,
              color(fb, 150u, 175u, 205u));
    draw_cursor(fb, mouse_x, mouse_y);
}

void boot_framebuffer_run_ui(void)
{
    boot_framebuffer_t fb;
    uint64_t scale;
    uint64_t mouse_x, mouse_y;
    uint32_t selected = 0;
    uint32_t status = 0;
    uint8_t packet[3];
    uint8_t packet_count = 0;

    if (!boot_framebuffer_primary(&fb) || fb.width < 320u || fb.height < 240u)
        return;

    scale = fb.width / 160u;
    if (scale < 2u)
        scale = 2u;
    if (scale > 8u)
        scale = 8u;
    mouse_x = fb.width / 2u;
    mouse_y = fb.height / 2u;
    mouse_init();
    draw_desktop(&fb, scale, selected, status, mouse_x, mouse_y);

    for (;;) {
        uint8_t controller = in8(0x64u);
        if ((controller & 1u) == 0) {
            __asm__ volatile("pause");
            continue;
        }
        uint8_t value = in8(0x60u);

        if ((controller & 0x20u) != 0) {
            if (packet_count == 0u && (value & 0x08u) == 0)
                continue;
            packet[packet_count++] = value;
            if (packet_count == 3u) {
                int32_t dx = (int8_t)packet[1];
                int32_t dy = (int8_t)packet[2];
                if ((packet[0] & 0x40u) == 0) {
                    if (dx < 0 && (uint64_t)(-dx) > mouse_x)
                        mouse_x = 0;
                    else
                        mouse_x = (uint64_t)((int64_t)mouse_x + dx);
                    if (dy > 0 && (uint64_t)dy > mouse_y)
                        mouse_y = 0;
                    else
                        mouse_y = (uint64_t)((int64_t)mouse_y - dy);
                    if (mouse_x >= fb.width) mouse_x = fb.width - 1u;
                    if (mouse_y >= fb.height) mouse_y = fb.height - 1u;
                }
                if ((packet[0] & 1u) != 0) {
                    uint64_t cx = fb.width / 2u;
                    uint64_t start_y = fb.height / 2u + 2u * scale;
                    uint64_t h = 9u * scale;
                    uint64_t gap = 2u * scale;
                    uint64_t width = fb.width * 7u / 10u * 3u / 4u;
                    int64_t left = (int64_t)(cx - width / 2u);
                    int64_t right = left + (int64_t)width;
                    if ((int64_t)mouse_x >= left && (int64_t)mouse_x < right) {
                        for (uint32_t i = 0; i < 3u; ++i) {
                            uint64_t top = start_y + i * (h + gap);
                            if (mouse_y >= top && mouse_y < top + h)
                                selected = i;
                        }
                        if (mouse_y >= start_y && mouse_y < start_y + h) {
                            status = 1;
                        } else if (mouse_y >= start_y + h + gap &&
                                   mouse_y < start_y + 2u * (h + gap)) {
                            draw_desktop(&fb, scale, selected, status,
                                         mouse_x, mouse_y);
                            reboot_vm();
                        } else if (mouse_y >= start_y + 2u * (h + gap) &&
                                   mouse_y < start_y + 3u * h + 2u * gap) {
                            draw_desktop(&fb, scale, selected, status,
                                         mouse_x, mouse_y);
                            poweroff_vm();
                        }
                    }
                }
                packet_count = 0;
                draw_desktop(&fb, scale, selected, status, mouse_x, mouse_y);
            }
        } else if ((value & 0x80u) == 0) {
            if (value == 0x48u || value == 0x11u) {
                if (selected != 0u) --selected;
                status = 0;
                draw_desktop(&fb, scale, selected, status, mouse_x, mouse_y);
            } else if (value == 0x50u || value == 0x1fu) {
                if (selected < 2u) ++selected;
                status = 0;
                draw_desktop(&fb, scale, selected, status, mouse_x, mouse_y);
            } else if (value == 0x1cu) {
                if (selected == 0u) {
                    status = 1;
                    draw_desktop(&fb, scale, selected, status,
                                 mouse_x, mouse_y);
                } else if (selected == 1u) {
                    reboot_vm();
                } else {
                    poweroff_vm();
                }
            }
        }
    }
}
