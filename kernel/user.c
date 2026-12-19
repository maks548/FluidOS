#include "user.h"
#include "pmm.h"
#include "ramfs.h"

#define PAGE 4096ULL
#define ADDRESS_MASK 0x000ffffffffff000ULL
#define MAX_PAGES 128
#define MAX_MAPPINGS 64
#define STACK_BASE 0x800000ULL

struct elf_header {
    uint8_t ident[16];
    uint16_t type, machine;
    uint32_t version;
    uint64_t entry, phoff, shoff;
    uint32_t flags;
    uint16_t ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
};
struct program_header {
    uint32_t type, flags;
    uint64_t offset, vaddr, paddr, filesz, memsz, align;
};
extern const uint8_t hello_elf_start[], hello_elf_end[];
extern void user_enter(uint64_t entry, uint64_t stack);
extern __attribute__((noreturn)) void user_return(void);
static uint64_t direct, owned[MAX_PAGES], mapped[MAX_MAPPINGS];
static unsigned int owned_count, mapped_count;
static int running, exit_code;
static tty_t *output;

void user_init(const struct limine_hhdm_response *hhdm) {
    direct = hhdm ? hhdm->offset : 0;
}
int user_mount_programs(void) {
    return ramfs_mount_program(hello_elf_start, (uint32_t)(hello_elf_end - hello_elf_start));
}
static uint64_t new_page(void) {
    if (owned_count == MAX_PAGES) return 0;
    uint64_t physical = pmm_allocate();
    if (!physical) return 0;
    owned[owned_count++] = physical;
    uint64_t *page = (uint64_t *)(direct + physical);
    for (unsigned int i = 0; i < PAGE / 8; ++i) page[i] = 0;
    return physical;
}
static uint64_t *table(uint64_t physical) { return (uint64_t *)(direct + (physical & ADDRESS_MASK)); }
static int map_page(uint64_t root, uint64_t virtual, int writable) {
    if (mapped_count == MAX_MAPPINGS) return 0;
    uint64_t *current = table(root);
    for (int shift = 39; shift >= 21; shift -= 9) {
        unsigned int index = (unsigned int)((virtual >> shift) & 511);
        if (!(current[index] & 1)) {
            uint64_t next = new_page();
            if (!next) return 0;
            current[index] = next | 7;
        }
        current = table(current[index]);
    }
    unsigned int index = (unsigned int)((virtual >> 12) & 511);
    if (current[index] & 1) return 0;
    uint64_t physical = new_page();
    if (!physical) return 0;
    current[index] = physical | 5 | (writable ? 2 : 0);
    mapped[mapped_count++] = virtual;
    return 1;
}
static uint64_t lookup(uint64_t root, uint64_t virtual) {
    uint64_t *current = table(root);
    for (int shift = 39; shift >= 12; shift -= 9) {
        uint64_t entry = current[(virtual >> shift) & 511];
        if (!(entry & 1)) return 0;
        if (shift == 12) return (entry & ADDRESS_MASK) + (virtual & (PAGE - 1));
        current = table(entry);
    }
    return 0;
}
static int readable(uint64_t address) {
    uint64_t page = address & ~(PAGE - 1);
    for (unsigned int i = 0; i < mapped_count; ++i) if (mapped[i] == page) return 1;
    return 0;
}
static int load_elf(uint64_t root, const uint8_t *image, uint64_t size, uint64_t *entry) {
    if (size < sizeof(struct elf_header)) return 0;
    const struct elf_header *elf = (const struct elf_header *)image;
    if (elf->ident[0] != 0x7f || elf->ident[1] != 'E' || elf->ident[2] != 'L' ||
        elf->ident[3] != 'F' || elf->ident[4] != 2 || elf->ident[5] != 1 ||
        elf->type != 2 || elf->machine != 62 || elf->phentsize != sizeof(struct program_header) ||
        elf->phoff > size || elf->phnum > (size - elf->phoff) / sizeof(struct program_header)) return 0;
    int entry_mapped = 0;
    for (unsigned int i = 0; i < elf->phnum; ++i) {
        const struct program_header *ph = (const struct program_header *)(image + elf->phoff) + i;
        if (ph->type != 1 || !ph->memsz) continue;
        if (ph->filesz > ph->memsz || ph->offset > size || ph->filesz > size - ph->offset ||
            ph->vaddr < 0x400000 || ph->vaddr >= 0x700000 || ph->memsz > 0x700000 - ph->vaddr)
            return 0;
        uint64_t end = ph->vaddr + ph->memsz;
        for (uint64_t v = ph->vaddr & ~(PAGE - 1); v < end; v += PAGE)
            if (!map_page(root, v, !!(ph->flags & 2))) return 0;
        for (uint64_t j = 0; j < ph->filesz; ++j) {
            uint64_t physical = lookup(root, ph->vaddr + j);
            if (!physical) return 0;
            *(uint8_t *)(direct + physical) = image[ph->offset + j];
        }
        if ((ph->flags & 1) && elf->entry >= ph->vaddr && elf->entry < end) entry_mapped = 1;
    }
    if (!entry_mapped) return 0;
    for (unsigned int i = 0; i < 4; ++i)
        if (!map_page(root, STACK_BASE + i * PAGE, 1)) return 0;
    *entry = elf->entry;
    return 1;
}

int user_run_path(tty_t *tty, uint32_t cwd, const char *path) {
    char absolute[TTY_LINE_CAPACITY + 6];
    int has_slash = 0;
    for (unsigned int i = 0; path[i]; ++i) if (path[i] == '/') has_slash = 1;
    if (!has_slash) {
        const char prefix[] = "/bin/";
        unsigned int i = 0;
        while (prefix[i]) { absolute[i] = prefix[i]; ++i; }
        unsigned int j = 0;
        while (path[j] && i < sizeof(absolute) - 1) absolute[i++] = path[j++];
        absolute[i] = 0;
        path = absolute;
    }
    uint32_t index, size;
    if (ramfs_lookup(cwd, path, &index) != FS_OK) return 0;
    const uint8_t *image = ramfs_bytes(index, &size);
    if (!image) { tty_write(tty, "Not an executable file.\n"); return 1; }
    if (!direct || running) { tty_write(tty, "User mode unavailable.\n"); return 1; }
    uint64_t old_root;
    __asm__ volatile("mov %%cr3, %0" : "=r"(old_root));
    owned_count = mapped_count = 0;
    uint64_t root = new_page(), entry = 0;
    if (root) {
        uint64_t *old = table(old_root), *fresh = table(root);
        for (unsigned int i = 256; i < 512; ++i) fresh[i] = old[i];
    }
    if (!root || !load_elf(root, image, size, &entry)) {
        tty_write(tty, "Cannot load ELF executable.\n");
    } else {
        output = tty;
        running = 1;
        exit_code = 0;
        __asm__ volatile("mov %0, %%cr3" : : "r"(root) : "memory");
        user_enter(entry, STACK_BASE + 4 * PAGE);
        __asm__ volatile("mov %0, %%cr3" : : "r"(old_root) : "memory");
        running = 0;
        output = 0;
        if (exit_code) tty_write(tty, "User program exited with an error.\n");
    }
    while (owned_count) pmm_release(owned[--owned_count]);
    mapped_count = 0;
    return 1;
}

void user_syscall(struct exception_frame *frame) {
    uint64_t number = frame->registers[14];
    if (!running) { frame->registers[14] = (uint64_t)-1; return; }
    if (number == 2) {
        exit_code = (int)frame->registers[9];
        user_return();
    }
    if (number == 1) {
        uint64_t address = frame->registers[9], length = frame->registers[10];
        if (length > 4096 || address > UINT64_MAX - length) {
            frame->registers[14] = (uint64_t)-1; return;
        }
        for (uint64_t i = 0; i < length; ++i)
            if (!readable(address + i)) { frame->registers[14] = (uint64_t)-1; return; }
        for (uint64_t i = 0; i < length; ++i) {
            char text[2] = {(char)*(const uint8_t *)(address + i), 0};
            tty_write(output, text);
        }
        frame->registers[14] = length;
        return;
    }
    frame->registers[14] = (uint64_t)-1;
}

void user_fault(struct exception_frame *frame) {
    (void)frame;
    if (running) { exit_code = -1; user_return(); }
}
