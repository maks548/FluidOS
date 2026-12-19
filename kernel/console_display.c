#include <stdint.h>
#include "limine.h"
#include "tty.h"
#include "console_display.h"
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
        static const uint8_t capitals[26][7] = {
            {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
            {14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
            {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
            {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
            {14,4,4,4,4,4,14},{7,2,2,2,18,18,12},
            {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
            {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},
            {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
            {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
            {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
            {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},
            {17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
            {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
        };
        return capitals[character - 'A'][row];
    }
    if (character >= 'a' && character <= 'z') {
        return font[character - 'a'][row];
    }
    if (character >= '0' && character <= '9') {
        return font[26 + character - '0'][row];
    }
    switch (character) {
        case '!': return ((const uint8_t[]){4,4,4,4,4,0,4})[row];
        case '"': return ((const uint8_t[]){10,10,10,0,0,0,0})[row];
        case '#': return ((const uint8_t[]){10,31,10,10,31,10,0})[row];
        case '$': return ((const uint8_t[]){4,15,20,14,5,30,4})[row];
        case '%': return ((const uint8_t[]){25,26,2,4,8,11,19})[row];
        case '&': return ((const uint8_t[]){12,18,20,8,21,18,13})[row];
        case '\'': return ((const uint8_t[]){4,4,8,0,0,0,0})[row];
        case '(': return ((const uint8_t[]){2,4,8,8,8,4,2})[row];
        case ')': return ((const uint8_t[]){8,4,2,2,2,4,8})[row];
        case '*': return ((const uint8_t[]){0,21,14,31,14,21,0})[row];
        case '+': return ((const uint8_t[]){0,4,4,31,4,4,0})[row];
        case ',': return ((const uint8_t[]){0,0,0,0,0,4,8})[row];
        case '-': return ((const uint8_t[]){0,0,0,31,0,0,0})[row];
        case '.': return ((const uint8_t[]){0,0,0,0,0,0,4})[row];
        case '/': return ((const uint8_t[]){1,2,2,4,8,8,16})[row];
        case ':': return ((const uint8_t[]){0,4,0,0,4,0,0})[row];
        case ';': return ((const uint8_t[]){0,4,0,0,4,4,8})[row];
        case '<': return ((const uint8_t[]){2,4,8,16,8,4,2})[row];
        case '=': return ((const uint8_t[]){0,0,31,0,31,0,0})[row];
        case '>': return ((const uint8_t[]){8,4,2,1,2,4,8})[row];
        case '?': return ((const uint8_t[]){14,17,1,2,4,0,4})[row];
        case '@': return ((const uint8_t[]){14,17,23,21,23,16,14})[row];
        case '[': return ((const uint8_t[]){14,8,8,8,8,8,14})[row];
        case ']': return ((const uint8_t[]){14,2,2,2,2,2,14})[row];
        case '\\': return ((const uint8_t[]){16,8,8,4,2,2,1})[row];
        case '^': return ((const uint8_t[]){4,10,17,0,0,0,0})[row];
        case '_': return ((const uint8_t[]){0,0,0,0,0,0,31})[row];
        case '`': return ((const uint8_t[]){8,4,2,0,0,0,0})[row];
        case '{': return ((const uint8_t[]){3,4,4,8,4,4,3})[row];
        case '|': return ((const uint8_t[]){4,4,4,4,4,4,4})[row];
        case '}': return ((const uint8_t[]){24,4,4,2,4,4,24})[row];
        case '~': return ((const uint8_t[]){0,0,9,22,0,0,0})[row];
        default: return 0;
    }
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

int console_display_supported(const struct limine_framebuffer *fb) {
    return fb && fb->address && fb->width >= 560 && fb->height >= 260 &&
        fb->bpp == 32 && fb->memory_model == LIMINE_FRAMEBUFFER_RGB &&
        fb->pitch % 4 == 0 && fb->pitch >= fb->width * 4 &&
        fb->red_mask_size > 0 && fb->red_mask_size <= 8 &&
        fb->green_mask_size > 0 && fb->green_mask_size <= 8 &&
        fb->blue_mask_size > 0 && fb->blue_mask_size <= 8 &&
        fb->red_mask_shift + fb->red_mask_size <= 32 &&
        fb->green_mask_shift + fb->green_mask_size <= 32 &&
        fb->blue_mask_shift + fb->blue_mask_size <= 32;
}

static uint32_t gui_colour(struct limine_framebuffer *fb, uint8_t r, uint8_t g, uint8_t b) {
    return colour(r, g, b, fb->red_mask_size, fb->red_mask_shift,
                  fb->green_mask_size, fb->green_mask_shift, fb->blue_mask_size, fb->blue_mask_shift);
}

static void gui_text(struct limine_framebuffer *fb, const char *text, uint64_t x,
                     uint64_t y, uint32_t scale, uint32_t pixel) {
    while (*text && x + 5 * scale <= fb->width && y + 7 * scale <= fb->height) {
        draw_glyph(fb, *text++, x, y, scale, pixel);
        x += 6 * scale;
    }
}

/* Small framebuffer smoke test. All coordinates fit the minimum supported display. */
void console_display_gui(struct limine_framebuffer *fb, int selected) {
    uint32_t background = gui_colour(fb, 15, 23, 42);
    uint32_t panel = gui_colour(fb, 30, 41, 59);
    uint32_t accent = gui_colour(fb, 20, 184, 166);
    uint32_t white = gui_colour(fb, 241, 245, 249);
    uint64_t x = (fb->width - 520) / 2, y = (fb->height - 220) / 2;
    fill_screen(fb, background);
    fill_rect(fb, 0, 0, fb->width, 32, panel);
    gui_text(fb, "FluidOS", 12, 9, 2, white);
    fill_rect(fb, x + 4, y + 4, 520, 220, gui_colour(fb, 8, 15, 28));
    fill_rect(fb, x, y, 520, 220, panel);
    fill_rect(fb, x, y, 520, 5, accent);
    gui_text(fb, "FluidOS GUI", x + 22, y + 22, 3, white);
    gui_text(fb, "Framebuffer test", x + 22, y + 58, 2, white);
    gui_text(fb, selected ? "Button works!" : "Press Enter to test the button", x + 22, y + 86, 2, white);
    fill_rect(fb, x + 22, y + 120, 156, 36, accent);
    gui_text(fb, "Test button", x + 33, y + 129, 2, background);
    gui_text(fb, "Q - terminal", x + 22, y + 181, 2, white);
}

void console_display_render(struct limine_framebuffer *fb, const tty_t *tty,
                            unsigned int number, int refresh) {
    static char previous[TTY_ROWS][TTY_COLUMNS];
    static uint32_t previous_row, previous_column;
    static int initialized;
    (void)number;
    uint32_t scale = fb->width >= 1136 && fb->height >= 516 ? 2 : 1;
    uint32_t cell_width = 7 * scale, cell_height = 10 * scale;
    uint64_t x = fb->width >= TTY_COLUMNS * cell_width + 16 ? 8 : 0;
    uint64_t y = fb->height >= TTY_ROWS * cell_height + 16 ? 8 : 0;
    uint32_t background = colour(0, 0, 0, fb->red_mask_size, fb->red_mask_shift,
        fb->green_mask_size, fb->green_mask_shift, fb->blue_mask_size, fb->blue_mask_shift);
    uint32_t foreground = colour(220, 220, 220, fb->red_mask_size, fb->red_mask_shift,
        fb->green_mask_size, fb->green_mask_shift, fb->blue_mask_size, fb->blue_mask_shift);
    uint32_t accent = foreground;
    if (refresh || !initialized) {
        fill_screen(fb, background);
        initialized = 1;
        refresh = 1;
    }
    for (uint32_t row = 0; row < TTY_ROWS; ++row) {
        for (uint32_t col = 0; col < TTY_COLUMNS; ++col) {
            char character = tty_view_cell(tty, row, col);
            int cursor = !tty->view_offset && row == tty->row && col == tty->column;
            int old_cursor = row == previous_row && col == previous_column;
            if (!refresh && previous[row][col] == character &&
                cursor == old_cursor) continue;
            uint64_t cell_x = x + col * cell_width;
            uint64_t cell_y = y + row * cell_height;
            fill_rect(fb, cell_x, cell_y, cell_width, cell_height, background);
            draw_glyph(fb, character, cell_x + scale, cell_y + scale,
                       scale, foreground);
            if (cursor) fill_rect(fb, cell_x, cell_y + 9 * scale,
                                  cell_width, scale, accent);
            previous[row][col] = character;
        }
    }
    previous_row = tty->view_offset ? TTY_ROWS : tty->row;
    previous_column = tty->column;
}

