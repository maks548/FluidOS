#include "memory.h"
#include "pmm.h"

static const struct limine_memmap_response *memory_map;
static void write_number(tty_t *tty, uint64_t value, unsigned int base);

void memory_init(const struct limine_memmap_response *map) {
    memory_map = map;
    pmm_init(map);
}

void memory_print_pages(tty_t *tty) {
    tty_write(tty, "Managed 4 KiB pages: ");
    write_number(tty, pmm_total_pages(), 10);
    tty_write(tty, "\nFree pages: ");
    write_number(tty, pmm_free_pages(), 10);
    tty_write(tty, "\nPhysical range: below 4 GiB\n");
}

static void write_number(tty_t *tty, uint64_t value, unsigned int base) {
    const char digits[] = "0123456789abcdef";
    char buffer[65];
    unsigned int pos = 64;
    buffer[pos] = '\0';
    do {
        buffer[--pos] = digits[value % base];
        value /= base;
    } while (value);
    tty_write(tty, buffer + pos);
}

static int map_available(void) {
    return memory_map && memory_map->entries && memory_map->entry_count;
}

void memory_print_summary(tty_t *tty) {
    if (!map_available()) {
        tty_write(tty, "Memory map unavailable.\n");
        return;
    }
    uint64_t usable = 0;
    for (uint64_t i = 0; i < memory_map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = memory_map->entries[i];
        if (entry && entry->type == LIMINE_MEMMAP_USABLE &&
            UINT64_MAX - usable >= entry->length) usable += entry->length;
    }
    tty_write(tty, "Usable RAM at boot: ");
    write_number(tty, usable / (1024 * 1024), 10);
    tty_write(tty, " MiB\nMap entries: ");
    write_number(tty, memory_map->entry_count, 10);
    tty_write(tty, "\n");
}

void memory_print_map(tty_t *tty) {
    static const char *const types[] = {
        "usable", "reserved", "ACPI reclaimable", "ACPI NVS", "bad",
        "bootloader reclaimable", "kernel/modules", "framebuffer", "reserved mapped"
    };
    if (!map_available()) {
        tty_write(tty, "Memory map unavailable.\n");
        return;
    }
    for (uint64_t i = 0; i < memory_map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = memory_map->entries[i];
        if (!entry) continue;
        tty_write(tty, "0x");
        write_number(tty, entry->base, 16);
        tty_write(tty, " size 0x");
        write_number(tty, entry->length, 16);
        tty_write(tty, " ");
        tty_write(tty, entry->type < sizeof(types) / sizeof(types[0]) ? types[entry->type] : "unknown");
        tty_write(tty, "\n");
    }
}
