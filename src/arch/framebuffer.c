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
    static const uint8_t d[7] = {30, 17, 17, 17, 17, 17, 30};
    static const uint8_t e[7] = {31, 16, 16, 30, 16, 16, 31};
    static const uint8_t m[7] = {17, 27, 21, 21, 17, 17, 17};
    static const uint8_t o[7] = {14, 17, 17, 17, 17, 17, 14};
    static const uint8_t r[7] = {30, 17, 17, 30, 20, 18, 17};
    static const uint8_t s[7] = {15, 16, 16, 14, 1, 1, 30};
    static const uint8_t t[7] = {31, 4, 4, 4, 4, 4, 4};
    static const uint8_t v[7] = {17, 17, 17, 17, 17, 10, 4};
    static const uint8_t y[7] = {17, 17, 10, 4, 4, 4, 4};

    switch (value) {
    case 'A': return a;
    case 'B': return b;
    case 'D': return d;
    case 'E': return e;
    case 'M': return m;
    case 'O': return o;
    case 'R': return r;
    case 'S': return s;
    case 'T': return t;
    case 'V': return v;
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

void boot_framebuffer_draw_splash(void)
{
    boot_framebuffer_t fb;
    uint64_t scale;
    uint64_t title_width;
    uint64_t status_width;
    uint64_t center_y;

    if (!boot_framebuffer_primary(&fb))
        return;

    fill_rect(&fb, 0, 0, fb.width, fb.height,
              color(&fb, 8, 14, 30));
    fill_rect(&fb, 0, 0, fb.width, fb.height / 90u + 2u,
              color(&fb, 42, 211, 190));

    scale = fb.width / 120u;
    if (scale < 2)
        scale = 2;
    if (scale > 12)
        scale = 12;
    title_width = 7u * 6u * scale;
    status_width = 9u * 6u * (scale / 2u);
    center_y = fb.height / 2u;

    fill_rect(&fb, fb.width / 10u, center_y - 20u * scale,
              fb.width * 8u / 10u, 38u * scale,
              color(&fb, 15, 27, 49));
    fill_rect(&fb, fb.width / 10u, center_y - 20u * scale,
              fb.width * 8u / 10u, 2u,
              color(&fb, 42, 211, 190));
    draw_text(&fb, "AERO OS", (fb.width - title_width) / 2u,
              center_y - 13u * scale, scale,
              color(&fb, 232, 246, 255));
    draw_text(&fb, "VM READY",
              (fb.width - status_width) / 2u,
              center_y + 3u * scale, scale / 2u,
              color(&fb, 42, 211, 190));
}
