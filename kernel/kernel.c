#include <stdint.h>
#include "limine.h"

/* Limine scans these marker sections to recognise the kernel protocol. */
__attribute__((used, section(".limine_requests_start"), aligned(8)))
static volatile uint64_t limine_requests_start[] = {
    0xf6b8f4b39de7d1ae,
    0xfab91a6940fcb9cf,
    0x785c6ed015d3e316,
    0x181e920a7852b9d9
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile uint64_t limine_base_revision[] = {
    0xf9562b2d5c95a6c8,
    0x6a7b384944536bdc,
    3
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = {
        0xc7b1dd30df4c8b88,
        0x0a82e883a194f07b,
        0x9d5827dcd881dd75,
        0xa3148604f6fab11b
    },
    .revision = 0,
    .response = 0
};

__attribute__((used, section(".limine_requests_end"), aligned(8)))
static volatile uint64_t limine_requests_end[] = {
    0xadc0e0531bb10d03,
    0x9572709f31764c62
};

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void serial_init(void) {
    const uint16_t port = 0x3f8;
    outb(port + 1, 0x00); /* Disable UART interrupts. */
    outb(port + 3, 0x80); /* Enable divisor latch. */
    outb(port + 0, 0x01); /* Divisor 1: 115200 baud. */
    outb(port + 1, 0x00);
    outb(port + 3, 0x03); /* 8 data bits, no parity, one stop bit. */
    outb(port + 2, 0xc7); /* Enable and clear FIFO. */
    outb(port + 4, 0x0b); /* Enable UART and its transmit path. */
}

static void serial_write(const char *text) {
    while (*text != '\0') {
        if (*text == '\n') {
            outb(0x3f8, '\r');
        }
        outb(0x3f8, (uint8_t)*text);
        ++text;
    }
}

static uint64_t string_length(const char *text) {
    uint64_t length = 0;
    while (text[length] != '\0') {
        ++length;
    }
    return length;
}

/* A tiny hand-written 5x7 font keeps this first graphics step self-contained. */
static uint8_t glyph_row(char character, uint8_t row) {
    static const uint8_t blank[7] = {0, 0, 0, 0, 0, 0, 0};
    static const uint8_t uppercase_f[7] = {31, 16, 16, 30, 16, 16, 16};
    static const uint8_t uppercase_o[7] = {14, 17, 17, 17, 17, 17, 14};
    static const uint8_t uppercase_s[7] = {15, 16, 16, 14, 1, 1, 30};
    static const uint8_t lowercase_a[7] = {0, 0, 14, 1, 15, 17, 15};
    static const uint8_t lowercase_b[7] = {16, 16, 30, 17, 17, 17, 30};
    static const uint8_t lowercase_c[7] = {0, 0, 14, 16, 16, 16, 14};
    static const uint8_t lowercase_d[7] = {1, 1, 15, 17, 17, 17, 15};
    static const uint8_t lowercase_e[7] = {0, 0, 14, 17, 31, 16, 14};
    static const uint8_t lowercase_f[7] = {6, 8, 8, 30, 8, 8, 8};
    static const uint8_t lowercase_g[7] = {0, 15, 17, 17, 15, 1, 14};
    static const uint8_t lowercase_h[7] = {16, 16, 30, 17, 17, 17, 17};
    static const uint8_t lowercase_i[7] = {4, 0, 12, 4, 4, 4, 14};
    static const uint8_t lowercase_k[7] = {16, 16, 18, 20, 24, 20, 18};
    static const uint8_t lowercase_l[7] = {12, 4, 4, 4, 4, 4, 14};
    static const uint8_t lowercase_n[7] = {0, 0, 30, 17, 17, 17, 17};
    static const uint8_t lowercase_o[7] = {0, 0, 14, 17, 17, 17, 14};
    static const uint8_t lowercase_r[7] = {0, 0, 22, 25, 16, 16, 16};
    static const uint8_t lowercase_s[7] = {0, 0, 15, 16, 14, 1, 30};
    static const uint8_t lowercase_t[7] = {8, 8, 30, 8, 8, 9, 6};
    static const uint8_t lowercase_u[7] = {0, 0, 17, 17, 17, 19, 13};

    const uint8_t *glyph = blank;
    switch (character) {
        case 'F': glyph = uppercase_f; break;
        case 'O': glyph = uppercase_o; break;
        case 'S': glyph = uppercase_s; break;
        case 'a': glyph = lowercase_a; break;
        case 'b': glyph = lowercase_b; break;
        case 'c': glyph = lowercase_c; break;
        case 'd': glyph = lowercase_d; break;
        case 'e': glyph = lowercase_e; break;
        case 'f': glyph = lowercase_f; break;
        case 'g': glyph = lowercase_g; break;
        case 'h': glyph = lowercase_h; break;
        case 'i': glyph = lowercase_i; break;
        case 'k': glyph = lowercase_k; break;
        case 'l': glyph = lowercase_l; break;
        case 'n': glyph = lowercase_n; break;
        case 'o': glyph = lowercase_o; break;
        case 'r': glyph = lowercase_r; break;
        case 's': glyph = lowercase_s; break;
        case 't': glyph = lowercase_t; break;
        case 'u': glyph = lowercase_u; break;
        default: break;
    }
    return row < 7 ? glyph[row] : 0;
}

static uint32_t colour(uint8_t red, uint8_t green, uint8_t blue,
                       uint8_t red_bits, uint8_t red_shift,
                       uint8_t green_bits, uint8_t green_shift,
                       uint8_t blue_bits, uint8_t blue_shift) {
    uint32_t red_value = red >> (8 - red_bits);
    uint32_t green_value = green >> (8 - green_bits);
    uint32_t blue_value = blue >> (8 - blue_bits);
    return (red_value << red_shift) | (green_value << green_shift) |
           (blue_value << blue_shift);
}

static void fill_screen(struct limine_framebuffer *framebuffer, uint32_t pixel) {
    volatile uint32_t *pixels = (volatile uint32_t *)framebuffer->address;
    uint64_t pixels_per_row = framebuffer->pitch / sizeof(uint32_t);
    for (uint64_t y = 0; y < framebuffer->height; ++y) {
        for (uint64_t x = 0; x < framebuffer->width; ++x) {
            pixels[y * pixels_per_row + x] = pixel;
        }
    }
}

static void draw_glyph(struct limine_framebuffer *framebuffer, char character,
                       uint64_t x, uint64_t y, uint32_t scale, uint32_t pixel) {
    volatile uint32_t *pixels = (volatile uint32_t *)framebuffer->address;
    uint64_t pixels_per_row = framebuffer->pitch / sizeof(uint32_t);
    for (uint8_t row = 0; row < 7; ++row) {
        uint8_t bits = glyph_row(character, row);
        for (uint8_t column = 0; column < 5; ++column) {
            if ((bits & (1u << (4 - column))) == 0) {
                continue;
            }
            for (uint32_t dy = 0; dy < scale; ++dy) {
                for (uint32_t dx = 0; dx < scale; ++dx) {
                    pixels[(y + row * scale + dy) * pixels_per_row +
                           x + column * scale + dx] = pixel;
                }
            }
        }
    }
}

static void draw_text(struct limine_framebuffer *framebuffer, const char *text,
                      uint64_t x, uint64_t y, uint32_t scale, uint32_t pixel) {
    while (*text != '\0') {
        draw_glyph(framebuffer, *text, x, y, scale, pixel);
        x += 6 * scale;
        ++text;
    }
}

static void fill_rect(struct limine_framebuffer *framebuffer,
                      uint64_t x, uint64_t y, uint64_t width, uint64_t height,
                      uint32_t pixel) {
    volatile uint32_t *pixels = (volatile uint32_t *)framebuffer->address;
    uint64_t pixels_per_row = framebuffer->pitch / sizeof(uint32_t);
    for (uint64_t row = y; row < y + height; ++row) {
        for (uint64_t column = x; column < x + width; ++column) {
            pixels[row * pixels_per_row + column] = pixel;
        }
    }
}

static int valid_framebuffer(const struct limine_framebuffer *framebuffer) {
    return framebuffer != 0 && framebuffer->address != 0 &&
           framebuffer->width > 0 && framebuffer->height > 0 &&
           framebuffer->width >= 400 && framebuffer->height >= 160 &&
           framebuffer->bpp == 32 &&
           framebuffer->memory_model == LIMINE_FRAMEBUFFER_RGB &&
           framebuffer->pitch >= framebuffer->width * sizeof(uint32_t) &&
           framebuffer->red_mask_size > 0 && framebuffer->red_mask_size <= 8 &&
           framebuffer->green_mask_size > 0 && framebuffer->green_mask_size <= 8 &&
           framebuffer->blue_mask_size > 0 && framebuffer->blue_mask_size <= 8 &&
           framebuffer->red_mask_shift + framebuffer->red_mask_size <= 32 &&
           framebuffer->green_mask_shift + framebuffer->green_mask_size <= 32 &&
           framebuffer->blue_mask_shift + framebuffer->blue_mask_size <= 32;
}

static void draw_boot_screen(struct limine_framebuffer *framebuffer) {
    const char *title = "FluidOS kernel reached";
    const char *subtitle = "first boot succeeded";
    uint32_t title_scale = framebuffer->width >= 800 ? 4 : 2;
    uint32_t subtitle_scale = title_scale / 2;
    uint64_t title_width = string_length(title) * 6 * title_scale - title_scale;
    uint64_t subtitle_width = string_length(subtitle) * 6 * subtitle_scale - subtitle_scale;
    uint64_t panel_width = title_width + 64;
    uint64_t panel_height = 136;
    uint64_t panel_x = (framebuffer->width - panel_width) / 2;
    uint64_t panel_y = (framebuffer->height - panel_height) / 2;

    uint32_t background = colour(9, 15, 26,
                                framebuffer->red_mask_size, framebuffer->red_mask_shift,
                                framebuffer->green_mask_size, framebuffer->green_mask_shift,
                                framebuffer->blue_mask_size, framebuffer->blue_mask_shift);
    uint32_t panel = colour(18, 30, 45,
                            framebuffer->red_mask_size, framebuffer->red_mask_shift,
                            framebuffer->green_mask_size, framebuffer->green_mask_shift,
                            framebuffer->blue_mask_size, framebuffer->blue_mask_shift);
    uint32_t accent = colour(72, 220, 190,
                             framebuffer->red_mask_size, framebuffer->red_mask_shift,
                             framebuffer->green_mask_size, framebuffer->green_mask_shift,
                             framebuffer->blue_mask_size, framebuffer->blue_mask_shift);
    uint32_t title_colour = colour(237, 246, 255,
                                   framebuffer->red_mask_size, framebuffer->red_mask_shift,
                                   framebuffer->green_mask_size, framebuffer->green_mask_shift,
                                   framebuffer->blue_mask_size, framebuffer->blue_mask_shift);
    uint32_t subtitle_colour = colour(152, 177, 198,
                                      framebuffer->red_mask_size, framebuffer->red_mask_shift,
                                      framebuffer->green_mask_size, framebuffer->green_mask_shift,
                                      framebuffer->blue_mask_size, framebuffer->blue_mask_shift);

    fill_screen(framebuffer, background);
    fill_rect(framebuffer, panel_x, panel_y, panel_width, panel_height, panel);
    fill_rect(framebuffer, panel_x, panel_y, panel_width, 4, accent);
    draw_text(framebuffer, title,
              (framebuffer->width - title_width) / 2,
              panel_y + 34, title_scale, title_colour);
    draw_text(framebuffer, subtitle,
              (framebuffer->width - subtitle_width) / 2,
              panel_y + 82, subtitle_scale, subtitle_colour);
}

__attribute__((noreturn)) void kernel_main(void) {
    serial_init();
    serial_write("FluidOS kernel reached\n");

    struct limine_framebuffer_response *response = framebuffer_request.response;
    if (response == 0 || response->framebuffer_count == 0 || response->framebuffers == 0 ||
        !valid_framebuffer(response->framebuffers[0])) {
        serial_write("FluidOS: no supported 32-bit RGB framebuffer\n");
    } else {
        draw_boot_screen(response->framebuffers[0]);
    }

    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}
