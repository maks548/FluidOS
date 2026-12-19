#include "timer.h"

static volatile uint64_t ticks;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}
static void pic_write(uint16_t port, uint8_t value) {
    outb(port, value);
    outb(0x80, 0);
}

void timer_start(void) {
    /* Remap the legacy PICs, keeping all IRQs masked during setup. */
    pic_write(0x21, 0xff); pic_write(0xa1, 0xff);
    pic_write(0x20, 0x11); pic_write(0xa0, 0x11);
    pic_write(0x21, 0x20); pic_write(0xa1, 0x28);
    pic_write(0x21, 0x04); pic_write(0xa1, 0x02);
    pic_write(0x21, 0x01); pic_write(0xa1, 0x01);
    pic_write(0xa1, 0xff);
    uint16_t divisor = 1193182 / TIMER_HZ;
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)divisor);
    outb(0x40, (uint8_t)(divisor >> 8));
    pic_write(0x21, 0xfc); /* Unmask timer and keyboard IRQs. */
    __asm__ volatile("sti" : : : "memory");
}

void timer_interrupt(void) {
    ++ticks;
    outb(0x20, 0x20);
}

uint64_t timer_ticks(void) { return ticks; }

void timer_print_uptime(tty_t *tty) {
    uint64_t value = timer_ticks();
    uint64_t seconds = value / TIMER_HZ;
    char digits[21];
    unsigned int pos = 20;
    digits[pos] = '\0';
    do { digits[--pos] = (char)('0' + seconds % 10); seconds /= 10; } while (seconds);
    tty_write(tty, "Uptime: ");
    tty_write(tty, digits + pos);
    char fraction[] = {'.', (char)('0' + (value / 10) % 10),
        (char)('0' + value % 10), ' ', 's', '\n', '\0'};
    tty_write(tty, fraction);
}
