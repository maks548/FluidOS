#include <stdint.h>
#include "keyboard.h"

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static volatile uint8_t scan_queue[256];
static volatile uint8_t queue_head, queue_tail;

void keyboard_interrupt(void) {
    uint8_t status = inb(0x64);
    if (status & 1u) {
        uint8_t scan = inb(0x60);
        uint8_t next = (uint8_t)(queue_head + 1);
        if (!(status & 0x20u) && next != queue_tail) {
            scan_queue[queue_head] = scan;
            queue_head = next;
        }
    }
    __asm__ volatile("outb %0, %1" : : "a"((uint8_t)0x20), "Nd"((uint16_t)0x20));
}

/* Translated PS/2 Set 1, US layout. */
static const char normal[128] = {
    [0x02]='1', [0x03]='2', [0x04]='3', [0x05]='4', [0x06]='5',
    [0x07]='6', [0x08]='7', [0x09]='8', [0x0a]='9', [0x0b]='0',
    [0x0c]='-', [0x0d]='=', [0x10]='q', [0x11]='w', [0x12]='e',
    [0x13]='r', [0x14]='t', [0x15]='y', [0x16]='u', [0x17]='i',
    [0x18]='o', [0x19]='p', [0x1a]='[', [0x1b]=']', [0x1e]='a',
    [0x1f]='s', [0x20]='d', [0x21]='f', [0x22]='g', [0x23]='h',
    [0x24]='j', [0x25]='k', [0x26]='l', [0x27]=';', [0x28]='\'',
    [0x29]='`', [0x2b]='\\', [0x2c]='z', [0x2d]='x', [0x2e]='c',
    [0x2f]='v', [0x30]='b', [0x31]='n', [0x32]='m', [0x33]=',',
    [0x34]='.', [0x35]='/', [0x39]=' '
};
static const char shifted[128] = {
    [0x02]='!', [0x03]='@', [0x04]='#', [0x05]='$', [0x06]='%',
    [0x07]='^', [0x08]='&', [0x09]='*', [0x0a]='(', [0x0b]=')',
    [0x0c]='_', [0x0d]='+', [0x1a]='{', [0x1b]='}', [0x27]=':',
    [0x28]='"', [0x29]='~', [0x2b]='|', [0x33]='<', [0x34]='>',
    [0x35]='?'
};

int keyboard_poll_event(key_event_t *event) {
    static int left_shift, right_shift, left_alt, right_alt, left_ctrl, right_ctrl, extended;
    if (queue_tail == queue_head) return 0;
    uint8_t scan = scan_queue[queue_tail];
    queue_tail = (uint8_t)(queue_tail + 1);
    if (scan == 0xe0) { extended = 1; return 0; }
    if (scan == 0xe1) { extended = 0; return 0; }
    int was_extended = extended;
    extended = 0;
    uint8_t key = scan & 0x7fu;
    int released = (scan & 0x80u) != 0;
    if (!was_extended && key == 0x2a) { left_shift = !released; return 0; }
    if (!was_extended && key == 0x36) { right_shift = !released; return 0; }
    if (key == 0x38) {
        if (was_extended) right_alt = !released;
        else left_alt = !released;
        return 0;
    }
    if (key == 0x1d) {
        if (was_extended) right_ctrl = !released;
        else left_ctrl = !released;
        return 0;
    }
    if (released) return 0;
    event->alt = left_alt || right_alt;
    event->ctrl = left_ctrl || right_ctrl;
    event->character = 0;
    if (was_extended) {
        switch (key) {
            case 0x4b: event->kind = KEY_LEFT; break;
            case 0x4d: event->kind = KEY_RIGHT; break;
            case 0x48: event->kind = KEY_UP; break;
            case 0x50: event->kind = KEY_DOWN; break;
            case 0x47: event->kind = KEY_HOME; break;
            case 0x4f: event->kind = KEY_END; break;
            case 0x53: event->kind = KEY_DELETE; break;
            case 0x49:
                if (!left_shift && !right_shift) return 0;
                event->kind = KEY_PAGE_UP; break;
            case 0x51:
                if (!left_shift && !right_shift) return 0;
                event->kind = KEY_PAGE_DOWN; break;
            case 0x1c: event->kind = KEY_ENTER; break;
            default: return 0;
        }
        return 1;
    }
    switch (key) {
        case 0x1c: event->kind = KEY_ENTER; return 1;
        case 0x0e: event->kind = KEY_BACKSPACE; return 1;
        case 0x3b: event->kind = KEY_F1; return 1;
        case 0x3c: event->kind = KEY_F2; return 1;
        default: break;
    }
    char value = normal[key];
    if (!value) return 0;
    if (left_shift || right_shift) {
        if (value >= 'a' && value <= 'z') value = (char)(value - 'a' + 'A');
        else if (shifted[key]) value = shifted[key];
    }
    event->kind = KEY_CHARACTER;
    event->character = value;
    return 1;
}
