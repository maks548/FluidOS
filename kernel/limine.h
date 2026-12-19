/* SPDX-License-Identifier: 0BSD
 * Minimal Limine protocol declarations used by this kernel.
 * Field layout and request IDs follow the official 0BSD header:
 * https://github.com/limine-bootloader/limine-protocol/blob/trunk/include/limine.h
 */
#ifndef FLUIDOS_LIMINE_H
#define FLUIDOS_LIMINE_H

#include <stdint.h>

#define LIMINE_FRAMEBUFFER_RGB 1

struct limine_framebuffer {
    void *address;
    uint64_t width;
    uint64_t height;
    uint64_t pitch;
    uint16_t bpp;
    uint8_t memory_model;
    uint8_t red_mask_size;
    uint8_t red_mask_shift;
    uint8_t green_mask_size;
    uint8_t green_mask_shift;
    uint8_t blue_mask_size;
    uint8_t blue_mask_shift;
    uint8_t unused[7];
    uint64_t edid_size;
    void *edid;
    uint64_t mode_count;
    void *modes;
    uint64_t upright_rotation;
};

struct limine_framebuffer_response {
    uint64_t revision;
    uint64_t framebuffer_count;
    struct limine_framebuffer **framebuffers;
};

struct limine_framebuffer_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_framebuffer_response *response;
};

#define LIMINE_MEMMAP_USABLE 0
struct limine_memmap_entry {
    uint64_t base, length, type;
};
struct limine_memmap_response {
    uint64_t revision, entry_count;
    struct limine_memmap_entry **entries;
};
struct limine_memmap_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_memmap_response *response;
};
struct limine_hhdm_response { uint64_t revision, offset; };
struct limine_hhdm_request {
    uint64_t id[4], revision;
    struct limine_hhdm_response *response;
};
struct limine_file_prefix { uint64_t revision; void *address; uint64_t size; };
struct limine_executable_file_response {
    uint64_t revision;
    struct limine_file_prefix *executable_file;
};
struct limine_executable_file_request {
    uint64_t id[4], revision;
    struct limine_executable_file_response *response;
};

#endif
