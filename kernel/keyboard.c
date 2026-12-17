#include <stdint.h>
#include "keyboard.h"

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

/* Set 1 scan codes produced by the PC's translated PS/2 controller. */
static const char keymap[128] = {
    [0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4',
    [0x06] = '5', [0x07] = '6', [0x08] = '7', [0x09] = '8',
    [0x0a] = '9', [0x0b] = '0',
    [0x10] = 'q', [0x11] = 'w', [0x12] = 'e', [0x13] = 'r',
    [0x14] = 't', [0x15] = 'y', [0x16] = 'u', [0x17] = 'i',
    [0x18] = 'o', [0x19] = 'p',
    [0x1e] = 'a', [0x1f] = 's', [0x20] = 'd', [0x21] = 'f',
    [0x22] = 'g', [0x23] = 'h', [0x24] = 'j', [0x25] = 'k',
    [0x26] = 'l',
    [0x2c] = 'z', [0x2d] = 'x', [0x2e] = 'c', [0x2f] = 'v',
    [0x30] = 'b', [0x31] = 'n', [0x32] = 'm',
    [0x39] = ' ',
    [0x0e] = '\b', [0x1c] = '\n'
};

int keyboard_poll_char(char *character) {
    static int left_shift = 0;
    static int right_shift = 0;
    static int extended_scan = 0;

    uint8_t status = inb(0x64);
    if ((status & 1u) == 0) {
        return 0;
    }

    uint8_t scan = inb(0x60);

    /* Mouse data also uses port 0x60; ignore it in this keyboard-only step. */
    if ((status & 0x20u) != 0) {
        return 0;
    }
    if (scan == 0xe0) {
        extended_scan = 1;
        return 0;
    }
    if (extended_scan) {
        extended_scan = 0;
        return 0;
    }

    uint8_t key = scan & 0x7fu;
    int is_release = (scan & 0x80u) != 0;
    if (key == 0x2a) {
        left_shift = !is_release;
        return 0;
    }
    if (key == 0x36) {
        right_shift = !is_release;
        return 0;
    }
    if (is_release) {
        return 0;
    }

    char value = keymap[key];
    if (value == '\0') {
        return 0;
    }
    if ((left_shift || right_shift) && value >= 'a' && value <= 'z') {
        value = (char)(value - 'a' + 'A');
    }
    *character = value;
    return 1;
}
