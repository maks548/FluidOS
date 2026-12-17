#include <stdint.h>
#include "limine.h"
#include "keyboard.h"
#include "shell.h"

#define INPUT_CAPACITY 30
#define HISTORY_LINES 12
#define HISTORY_LINE_CAPACITY 44
#define CONSOLE_PANEL_WIDTH 640
#define CONSOLE_PANEL_HEIGHT 460

static char terminal_history[HISTORY_LINES][HISTORY_LINE_CAPACITY + 1];
static uint32_t terminal_history_count = 0;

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
           framebuffer->width >= CONSOLE_PANEL_WIDTH &&
           framebuffer->height >= CONSOLE_PANEL_HEIGHT + 20 &&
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

static void history_clear(void) {
    terminal_history_count = 0;
    for (uint32_t line = 0; line < HISTORY_LINES; ++line) {
        terminal_history[line][0] = '\0';
    }
}

static void history_add(const char *text) {
    if (terminal_history_count == HISTORY_LINES) {
        for (uint32_t line = 1; line < HISTORY_LINES; ++line) {
            for (uint32_t column = 0; column <= HISTORY_LINE_CAPACITY; ++column) {
                terminal_history[line - 1][column] = terminal_history[line][column];
            }
        }
        terminal_history_count = HISTORY_LINES - 1;
    }

    char *destination = terminal_history[terminal_history_count];
    uint32_t column = 0;
    while (text[column] != '\0' && column < HISTORY_LINE_CAPACITY) {
        destination[column] = text[column];
        ++column;
    }
    destination[column] = '\0';
    ++terminal_history_count;
}

static void history_add_command(const char *command) {
    char line[HISTORY_LINE_CAPACITY + 1];
    const char prefix[] = "cmd ";
    uint32_t column = 0;
    while (prefix[column] != '\0') {
        line[column] = prefix[column];
        ++column;
    }
    uint32_t source = 0;
    while (command[source] != '\0' && column < HISTORY_LINE_CAPACITY) {
        line[column++] = command[source++];
    }
    line[column] = '\0';
    history_add(line);
}

static void execute_command(const char *input) {
    const char *argument;
    shell_command_t command = shell_parse(input, &argument);

    if (command == SHELL_COMMAND_EMPTY) {
        return;
    }

    history_add_command(input);
    switch (command) {
        case SHELL_COMMAND_HELP:
            history_add("commands help clear echo about");
            history_add("example echo hello");
            break;
        case SHELL_COMMAND_CLEAR:
            history_clear();
            break;
        case SHELL_COMMAND_ECHO:
            history_add(argument);
            break;
        case SHELL_COMMAND_ABOUT:
            history_add("FluidOS x86 64 kernel");
            history_add("commands are built into kernel");
            break;
        case SHELL_COMMAND_UNKNOWN:
            history_add("unknown command");
            history_add("type help for commands");
            break;
        case SHELL_COMMAND_EMPTY:
            break;
    }
}

static void draw_console(struct limine_framebuffer *framebuffer, const char *input) {
    const char *title = "FluidOS shell";
    const char *subtitle = "type help for commands";
    uint64_t panel_x = (framebuffer->width - CONSOLE_PANEL_WIDTH) / 2;
    uint64_t panel_y = (framebuffer->height - CONSOLE_PANEL_HEIGHT) / 2;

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
    fill_rect(framebuffer, panel_x, panel_y, CONSOLE_PANEL_WIDTH, CONSOLE_PANEL_HEIGHT, panel);
    fill_rect(framebuffer, panel_x, panel_y, CONSOLE_PANEL_WIDTH, 4, accent);
    draw_text(framebuffer, title, panel_x + 36, panel_y + 24, 4, title_colour);
    draw_text(framebuffer, subtitle, panel_x + 36, panel_y + 62, 2, subtitle_colour);

    for (uint32_t line = 0; line < terminal_history_count; ++line) {
        draw_text(framebuffer, terminal_history[line], panel_x + 36,
                  panel_y + 104 + line * 20, 2, subtitle_colour);
    }

    draw_text(framebuffer, "cmd", panel_x + 36, panel_y + 392, 2, accent);
    draw_text(framebuffer, input, panel_x + 84, panel_y + 392, 2, input_colour);
    uint64_t cursor_x = panel_x + 84 + string_length(input) * 12;
    fill_rect(framebuffer, cursor_x, panel_y + 392, 2, 14, accent);
    draw_text(framebuffer, "enter runs command", panel_x + 36,
              panel_y + 428, 2, subtitle_colour);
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
    draw_console(framebuffer, input);

    for (;;) {
        char character;
        if (!keyboard_poll_char(&character)) {
            __asm__ volatile("pause");
            continue;
        }

        if (character == '\b') {
            if (input_length > 0) {
                input[--input_length] = '\0';
                draw_console(framebuffer, input);
            }
        } else if (character == '\n') {
            execute_command(input);
            serial_write("Command: ");
            serial_write(input);
            serial_write("\n");
            input_length = 0;
            input[0] = '\0';
            draw_console(framebuffer, input);
        } else if (input_length < INPUT_CAPACITY) {
            input[input_length++] = character;
            input[input_length] = '\0';
            draw_console(framebuffer, input);
        }
    }
}
