#include <stdint.h>
#include "ata.h"
#include "ramfs.h"
#include "diskfs.h"

#define SECTOR 512
#define PAYLOAD_SECTORS ((RAMFS_IMAGE_SIZE + SECTOR - 1) / SECTOR)
static const uint32_t slots[2] = {8, 264};
static uint8_t payload[PAYLOAD_SECTORS * SECTOR];
static uint8_t header[SECTOR];
static const uint8_t magic[8] = {'F','L','U','I','D','F','S','1'};
static int enabled, active_slot;
static uint64_t generation;

static void put(uint8_t *p, uint64_t value, unsigned int bytes) {
    for (unsigned int i = 0; i < bytes; ++i) p[i] = (uint8_t)(value >> (i * 8));
}
static uint64_t get(const uint8_t *p, unsigned int bytes) {
    uint64_t value = 0;
    for (unsigned int i = 0; i < bytes; ++i) value |= (uint64_t)p[i] << (i * 8);
    return value;
}
static uint32_t checksum(const uint8_t *data, uint32_t size) {
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < size; ++i) hash = (hash ^ data[i]) * 16777619u;
    return hash;
}
static int read_payload(unsigned int slot) {
    for (unsigned int i = 0; i < PAYLOAD_SECTORS; ++i)
        if (!ata_read(slots[slot] + 1 + i, payload + i * SECTOR)) return 0;
    return 1;
}
static int header_valid(void) {
    for (unsigned int i = 0; i < 8; ++i) if (header[i] != magic[i]) return 0;
    return get(header + 8, 4) == 1 && get(header + 20, 4) == RAMFS_IMAGE_SIZE &&
           get(header + 28, 4) == checksum(header, 28);
}
static int header_blank(void) {
    for (unsigned int i = 0; i < SECTOR; ++i) if (header[i]) return 0;
    return 1;
}

void diskfs_init(void) {
    enabled = 0; active_slot = -1; generation = 0;
    if (!ata_init()) return;
    if (!ata_read(0, header)) return;
    const uint8_t disk_marker[9] = {'F','L','U','I','D','D','I','S','K'};
    for (unsigned int i = 0; i < sizeof(disk_marker); ++i)
        if (header[i] != disk_marker[i]) return;
    int blank = 0;
    for (unsigned int slot = 0; slot < 2; ++slot) {
        if (!ata_read(slots[slot], header)) return;
        if (header_blank()) { ++blank; continue; }
        if (!header_valid()) continue;
        uint64_t gen = get(header + 12, 8);
        uint32_t hash = (uint32_t)get(header + 24, 4);
        if (!read_payload(slot) || checksum(payload, RAMFS_IMAGE_SIZE) != hash) continue;
        if ((active_slot < 0 || gen > generation) && ramfs_import(payload)) {
            active_slot = (int)slot;
            generation = gen;
        }
    }
    /* Never initialize an unrecognized disk with no valid snapshot. */
    enabled = active_slot >= 0 || blank == 2;
}

int diskfs_available(void) { return enabled; }
int diskfs_loaded(void) { return active_slot >= 0; }

int diskfs_save(void) {
    if (!enabled || generation == UINT64_MAX) return 0;
    unsigned int slot = active_slot == 0 ? 1 : 0;
    ramfs_export(payload);
    for (unsigned int i = RAMFS_IMAGE_SIZE; i < sizeof(payload); ++i) payload[i] = 0;
    uint32_t hash = checksum(payload, RAMFS_IMAGE_SIZE);
    for (unsigned int i = 0; i < PAYLOAD_SECTORS; ++i)
        if (!ata_write(slots[slot] + 1 + i, payload + i * SECTOR)) return 0;
    if (!ata_flush()) return 0;
    for (unsigned int i = 0; i < SECTOR; ++i) header[i] = 0;
    for (unsigned int i = 0; i < 8; ++i) header[i] = magic[i];
    put(header + 8, 1, 4);
    put(header + 12, generation + 1, 8);
    put(header + 20, RAMFS_IMAGE_SIZE, 4);
    put(header + 24, hash, 4);
    put(header + 28, checksum(header, 28), 4);
    if (!ata_write(slots[slot], header) || !ata_flush()) return 0;
    active_slot = (int)slot;
    ++generation;
    return 1;
}
