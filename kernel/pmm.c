#include "pmm.h"

/* Manage only physical addresses below 4 GiB in this first allocator. */
#define PAGE_COUNT (1u << 20)
static uint8_t usable[PAGE_COUNT / 8];
static uint8_t allocated[PAGE_COUNT / 8];
static uint32_t total, free_count, search_hint;

static int bit_get(const uint8_t *bits, uint32_t page) {
    return (bits[page / 8] >> (page % 8)) & 1;
}
static void bit_set(uint8_t *bits, uint32_t page) {
    bits[page / 8] |= (uint8_t)(1u << (page % 8));
}
static void bit_clear(uint8_t *bits, uint32_t page) {
    bits[page / 8] &= (uint8_t)~(1u << (page % 8));
}

void pmm_init(const struct limine_memmap_response *map) {
    for (uint32_t i = 0; i < PAGE_COUNT / 8; ++i) usable[i] = allocated[i] = 0;
    total = free_count = 0;
    search_hint = 1;
    if (!map || !map->entries) return;
    const uint64_t limit = (uint64_t)PAGE_COUNT * PMM_PAGE_SIZE;
    for (uint64_t i = 0; i < map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];
        if (!entry || entry->type != LIMINE_MEMMAP_USABLE || entry->base >= limit) continue;
        uint64_t end = entry->length > limit - entry->base ? limit : entry->base + entry->length;
        uint64_t first = (entry->base + PMM_PAGE_SIZE - 1) / PMM_PAGE_SIZE;
        if (first == 0) first = 1;
        uint64_t last = end / PMM_PAGE_SIZE;
        for (uint64_t page = first; page < last; ++page) {
            if (!bit_get(usable, (uint32_t)page)) {
                bit_set(usable, (uint32_t)page);
                ++total;
            }
        }
    }
    free_count = total;
}

uint64_t pmm_allocate(void) {
    if (!free_count) return 0;
    for (uint32_t i = 0; i < PAGE_COUNT; ++i) {
        uint32_t page = (search_hint + i) % PAGE_COUNT;
        if (bit_get(usable, page) && !bit_get(allocated, page)) {
            bit_set(allocated, page);
            --free_count;
            search_hint = (page + 1) % PAGE_COUNT;
            return (uint64_t)page * PMM_PAGE_SIZE;
        }
    }
    return 0;
}

int pmm_release(uint64_t address) {
    if (!address || address % PMM_PAGE_SIZE || address >= (uint64_t)PAGE_COUNT * PMM_PAGE_SIZE)
        return 0;
    uint32_t page = (uint32_t)(address / PMM_PAGE_SIZE);
    if (!bit_get(usable, page) || !bit_get(allocated, page)) return 0;
    bit_clear(allocated, page);
    ++free_count;
    if (page < search_hint) search_hint = page;
    return 1;
}

uint64_t pmm_total_pages(void) { return total; }
uint64_t pmm_free_pages(void) { return free_count; }
