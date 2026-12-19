#include "ata.h"

/* Primary device on the legacy secondary IDE channel in the QEMU pc machine. */
#define DATA 0x170
#define COUNT 0x172
#define LBA0 0x173
#define LBA1 0x174
#define LBA2 0x175
#define DRIVE 0x176
#define STATUS 0x177
#define CONTROL 0x376
#define TIMEOUT 1000000u
static int present;
static uint32_t sectors;
static uint8_t device_select;

static inline uint8_t in8(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline void out8(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline uint16_t in16(uint16_t port) {
    uint16_t value;
    __asm__ volatile("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline void out16(uint16_t port, uint16_t value) {
    __asm__ volatile("outw %0, %1" : : "a"(value), "Nd"(port));
}
static void delay(void) {
    for (unsigned int i = 0; i < 4; ++i) (void)in8(CONTROL);
}
static int wait_status(int need_data) {
    for (unsigned int i = 0; i < TIMEOUT; ++i) {
        uint8_t status = in8(STATUS);
        if (!status || status == 0xff) return 0;
        if (status & 0x80) continue;
        if (status & 0x21) return 0;
        if (!need_data || (status & 8)) return 1;
    }
    return 0;
}

static int identify_device(uint8_t slave) {
    present = 0;
    device_select = slave ? 0x10 : 0;
    out8(CONTROL, 2); /* Poll status with device interrupts disabled. */
    out8(DRIVE, 0xa0 | device_select);
    delay();
    out8(COUNT, 0); out8(LBA0, 0); out8(LBA1, 0); out8(LBA2, 0);
    out8(STATUS, 0xec);
    if (!wait_status(1) || in8(LBA1) || in8(LBA2)) return 0;
    uint16_t identify[256];
    for (unsigned int i = 0; i < 256; ++i) identify[i] = in16(DATA);
    if (!(identify[49] & (1u << 9))) return 0;
    sectors = (uint32_t)identify[60] | ((uint32_t)identify[61] << 16);
    present = sectors >= 520;
    return present;
}
int ata_init(void) { return identify_device(0); }
int ata_select_install_target(void) { return identify_device(1); }
uint32_t ata_sector_count(void) { return present ? sectors : 0; }

static int select_sector(uint32_t lba, uint8_t command) {
    if (!present || lba >= sectors || lba >= (1u << 28) || !wait_status(0)) return 0;
    out8(DRIVE, (uint8_t)(0xe0 | device_select | (lba >> 24)));
    delay();
    out8(COUNT, 1);
    out8(LBA0, (uint8_t)lba);
    out8(LBA1, (uint8_t)(lba >> 8));
    out8(LBA2, (uint8_t)(lba >> 16));
    out8(STATUS, command);
    delay();
    return wait_status(1);
}
int ata_read(uint32_t lba, void *buffer) {
    uint8_t *bytes = buffer;
    if (!select_sector(lba, 0x20)) return 0;
    for (unsigned int i = 0; i < 256; ++i) {
        uint16_t word = in16(DATA);
        bytes[i * 2] = (uint8_t)word;
        bytes[i * 2 + 1] = (uint8_t)(word >> 8);
    }
    delay();
    return wait_status(0);
}
int ata_write(uint32_t lba, const void *buffer) {
    const uint8_t *bytes = buffer;
    if (!select_sector(lba, 0x30)) return 0;
    for (unsigned int i = 0; i < 256; ++i)
        out16(DATA, (uint16_t)(bytes[i * 2] | ((uint16_t)bytes[i * 2 + 1] << 8)));
    delay();
    return wait_status(0);
}
int ata_flush(void) {
    if (!present || !wait_status(0)) return 0;
    out8(STATUS, 0xe7);
    delay();
    return wait_status(0);
}
