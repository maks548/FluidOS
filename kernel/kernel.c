#include <stdint.h>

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

__attribute__((noreturn)) void kernel_main(void) {
    serial_init();
    serial_write("FluidOS kernel reached\n");

    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}
