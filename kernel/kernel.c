#include <stdint.h>
#include "limine.h"
#include "keyboard.h"

#define INPUT_CAPACITY 30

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

/* A compact 5x7 font keeps this early text console self-contained. */
static uint8_t glyph_row(char character, uint8_t row) {
    static const uint8_t font[36][7] = {
        {0, 14, 1, 15, 17, 15, 0},       /* a */
        {16, 16, 30, 17, 17, 30, 0},     /* b */
        {0, 14, 16, 16, 16, 14, 0},      /* c */
        {1, 1, 15, 17, 17, 15, 0},       /* d */
        {0, 14, 17, 31, 16, 14, 0},      /* e */
        {6, 8, 8, 30, 8, 8, 8},          /* f */
        {0, 15, 17, 17, 15, 1, 14},      /* g */
        {16, 16, 30, 17, 17, 17, 0},     /* h */
        {4, 0, 12, 4, 4, 14, 0},          /* i */
        {2, 0, 6, 2, 18, 12, 0},          /* j */
        {16, 16, 18, 20, 24, 20, 18},    /* k */
        {12, 4, 4, 4, 4, 14, 0},          /* l */
        {0, 26, 21, 21, 17, 17, 0},       /* m */
        {0, 30, 17, 17, 17, 17, 0},       /* n */
        {0, 14, 17, 17, 17, 14, 0},       /* o */
        {0, 30, 17, 30, 16, 16, 0},       /* p */
        {0, 15, 17, 15, 1, 1, 0},         /* q */
        {0, 22, 25, 16, 16, 16, 0},       /* r */
        {0, 15, 16, 14, 1, 30, 0},        /* s */
        {8, 8, 30, 8, 8, 9, 6},           /* t */
        {0, 17, 17, 17, 19, 13, 0},       /* u */
        {0, 17, 17, 17, 10, 4, 0},        /* v */
        {0, 17, 17, 21, 21, 10, 0},       /* w */
        {0, 17, 10, 4, 10, 17, 0},        /* x */
        {0, 17, 17, 15, 1, 14, 0},        /* y */
        {0, 31, 2, 4, 8, 31, 0},          /* z */
        {14, 17, 19, 21, 25, 17, 14},     /* 0 */
        {4, 12, 4, 4, 4, 14, 0},          /* 1 */
        {14, 17, 1, 2, 4, 31, 0},         /* 2 */
        {30, 1, 1, 14, 1, 1, 30},         /* 3 */
        {2, 6, 10, 18, 31, 2, 2},         /* 4 */
        {31, 16, 16, 30, 1, 1, 30},       /* 5 */
        {14, 16, 16, 30, 17, 17, 14},     /* 6 */
        {31, 1, 2, 4, 8, 8, 8},           /* 7 */
        {14, 17, 17, 14, 17, 17, 14},     /* 8 */
        {14, 17, 17, 15, 1, 1, 14}        /* 9 */
    };

    if (row >= 7) {
        return 0;
    }
    if (character >= 'A' && character <= 'Z') {
        character = (char)(character - 'A' + 'a');
    }
    if (character >= 'a' && character <= 'z') {
        return font[character - 'a'][row];
    }
    if (character >= '0' && character <= '9') {
        return font[26 + character - '0'][row];
    }
    return 0;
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
           framebuffer->width >= 640 && framebuffer->height >= 220 &&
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

static void draw_keyboard_screen(struct limine_framebuffer *framebuffer,
                                 const char *input, int enter_received) {
    const char *title = "FluidOS keyboard demo";
    const char *subtitle = "type a line and press enter";
    uint32_t title_scale = framebuffer->width >= 800 ? 4 : 2;
    uint32_t subtitle_scale = title_scale / 2;
    uint64_t title_width = string_length(title) * 6 * title_scale - title_scale;
    uint64_t subtitle_width = string_length(subtitle) * 6 * subtitle_scale - subtitle_scale;
    uint64_t panel_width = title_width + 64;
    uint64_t panel_height = 190;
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
    uint32_t input_colour = colour(120, 236, 206,
                                   framebuffer->red_mask_size, framebuffer->red_mask_shift,
                                   framebuffer->green_mask_size, framebuffer->green_mask_shift,
                                   framebuffer->blue_mask_size, framebuffer->blue_mask_shift);

    fill_screen(framebuffer, background);
    fill_rect(framebuffer, panel_x, panel_y, panel_width, panel_height, panel);
    fill_rect(framebuffer, panel_x, panel_y, panel_width, 4, accent);
    draw_text(framebuffer, title,
              (framebuffer->width - title_width) / 2,
              panel_y + 24, title_scale, title_colour);
    draw_text(framebuffer, subtitle,
              (framebuffer->width - subtitle_width) / 2,
              panel_y + 66, subtitle_scale, subtitle_colour);
    draw_text(framebuffer, "input", panel_x + 40, panel_y + 112,
              subtitle_scale, subtitle_colour);

    /* A full redraw keeps cursor and Enter feedback simple in this first demo. */
    fill_rect(framebuffer, panel_x + 104, panel_y + 108, 30 * 12 + 4, 20, panel);
    draw_text(framebuffer, input, panel_x + 104, panel_y + 112, 2, input_colour);
    uint64_t cursor_x = panel_x + 104 + string_length(input) * 12;
    fill_rect(framebuffer, cursor_x, panel_y + 112, 2, 14, accent);
    if (enter_received) {
        draw_text(framebuffer, "enter received", panel_x + 40, panel_y + 154,
                  subtitle_scale, accent);
    }
}

__attribute__((noreturn)) void kernel_main(void) {
    /* Polling is used until the kernel has its own interrupt table and handlers. */
    __asm__ volatile("cli");
    serial_init();
    serial_write("FluidOS kernel reached\n");

    struct limine_framebuffer_response *response = framebuffer_request.response;
    if (response == 0 || response->framebuffer_count == 0 || response->framebuffers == 0 ||
        !valid_framebuffer(response->framebuffers[0])) {
        serial_write("FluidOS: no supported 32-bit RGB framebuffer\n");
        for (;;) {
            __asm__ volatile("cli; hlt");
        }
    }

    struct limine_framebuffer *framebuffer = response->framebuffers[0];
    char input[INPUT_CAPACITY + 1] = {0};
    uint32_t input_length = 0;
    int enter_received = 0;
    draw_keyboard_screen(framebuffer, input, enter_received);

    for (;;) {
        char character;
        if (!keyboard_poll_char(&character)) {
            __asm__ volatile("pause");
            continue;
        }

        if (character == '\b') {
            if (input_length > 0) {
                input[--input_length] = '\0';
                enter_received = 0;
                draw_keyboard_screen(framebuffer, input, enter_received);
            }
        } else if (character == '\n') {
            serial_write("Typed: ");
            serial_write(input);
            serial_write("\n");
            input_length = 0;
            input[0] = '\0';
            enter_received = 1;
            draw_keyboard_screen(framebuffer, input, enter_received);
        } else if (input_length < INPUT_CAPACITY) {
            input[input_length++] = character;
            input[input_length] = '\0';
            enter_received = 0;
            draw_keyboard_screen(framebuffer, input, enter_received);
        }
    }
}
