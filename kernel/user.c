#include "user.h"
#include "pmm.h"
#include "ramfs.h"
#include "gdt.h"
#include "timer.h"

#define PAGE 4096ULL
#define ADDRESS_MASK 0x000ffffffffff000ULL
#define MAX_PAGES 128
#define MAX_MAPPINGS 64
#define USER_STACK_GUARD_LOW 0x7ff000ULL
#define USER_STACK_BASE 0x800000ULL
#define USER_STACK_PAGES 4
#define USER_STACK_GUARD_HIGH (USER_STACK_BASE + USER_STACK_PAGES * PAGE)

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
extern void user_enter(uint64_t *saved_kernel_rsp, struct exception_frame *frame);
extern __attribute__((noreturn)) void user_return(void);
typedef struct {
    uint64_t root;
    uint64_t owned[MAX_PAGES], mapped[MAX_MAPPINGS];
    unsigned int owned_count, mapped_count;
} address_space_t;
static uint64_t direct;
static address_space_t *active_space;
static int running, exit_code;
static tty_t *output;
typedef enum { PROC_UNUSED, PROC_LOADING, PROC_READY, PROC_RUNNING, PROC_BLOCKED, PROC_EXITED, PROC_FAULTED, PROC_LOAD_FAILED } process_state_t;
typedef struct {
    uint32_t id;
    process_state_t state;
    int code, context_valid;
    uint64_t kernel_rsp, cr3, wake_tick;
    address_space_t space;
    struct exception_frame context;
    char path[40];
} process_record_t;
#define PROCESS_HISTORY 8
static uint8_t process_kernel_stacks[PROCESS_HISTORY][16384] __attribute__((aligned(16)));
static process_record_t processes[PROCESS_HISTORY];
static uint32_t next_process_id = 1;
static process_record_t *active_process;
static uint64_t scheduler_cr3, scheduler_kernel_stack;

static void wake_processes(void) {
    uint64_t now = timer_ticks();
    for (unsigned int i = 0; i < PROCESS_HISTORY; ++i)
        if (processes[i].state == PROC_BLOCKED && now >= processes[i].wake_tick)
            processes[i].state = PROC_READY;
}
void user_timer_tick(void) { wake_processes(); }

struct exception_frame *user_save_context(const struct exception_frame *frame) {
    if (!active_process || !frame || (frame->cs & 3) != 3) return (struct exception_frame *)frame;
    for (unsigned int i = 0; i < 15; ++i) active_process->context.registers[i] = frame->registers[i];
    active_process->context.vector = frame->vector;
    active_process->context.error = frame->error;
    active_process->context.rip = frame->rip;
    active_process->context.cs = frame->cs;
    active_process->context.flags = frame->flags;
    active_process->context.user_rsp = frame->user_rsp;
    active_process->context.user_ss = frame->user_ss;
    active_process->context_valid = 1;
    return &active_process->context;
}

static void copy_path(char *to, const char *from) {
    uint32_t i = 0;
    while (from[i] && i < 39) { to[i] = from[i]; ++i; }
    to[i] = 0;
}
static void print_number(tty_t *tty, uint32_t value) {
    char digits[10]; unsigned int pos = 10;
    do { digits[--pos] = (char)('0' + value % 10); value /= 10; } while (value);
    for (; pos < 10; ++pos) { char text[2] = {digits[pos], 0}; tty_write(tty, text); }
}
static const char *state_name(process_state_t state) {
    switch (state) {
        case PROC_LOADING: return "loading";
        case PROC_READY: return "ready";
        case PROC_RUNNING: return "running";
        case PROC_BLOCKED: return "blocked";
        case PROC_EXITED: return "exited";
        case PROC_FAULTED: return "faulted";
        case PROC_LOAD_FAILED: return "load-failed";
        default: return "unused";
    }
}
void user_process_list(tty_t *tty) {
    int any = 0;
    for (unsigned int i = 0; i < PROCESS_HISTORY; ++i) {
        process_record_t *p = &processes[i];
        if (p->state == PROC_UNUSED) continue;
        any = 1; tty_write(tty, "PID "); print_number(tty, p->id);
        tty_write(tty, "  "); tty_write(tty, state_name(p->state));
        tty_write(tty, "  "); tty_write(tty, p->path);
        if (p->state == PROC_EXITED || p->state == PROC_FAULTED) {
            tty_write(tty, "  code "); print_number(tty, (uint32_t)p->code);
        }
        tty_write(tty, "\n");
    }
    if (!any) tty_write(tty, "No process history.\n");
}
void user_process_wait(tty_t *tty, const char *args) {
    while (*args == ' ') ++args;
    if (!*args) { tty_write(tty, "Usage: wait pid\n"); return; }
    uint32_t id = 0;
    while (*args >= '0' && *args <= '9') { id = id * 10 + (uint32_t)(*args++ - '0'); }
    while (*args == ' ') ++args;
    if (*args) { tty_write(tty, "Usage: wait pid\n"); return; }
    for (unsigned int i = 0; i < PROCESS_HISTORY; ++i) {
        process_record_t *p = &processes[i];
        if (p->state != PROC_UNUSED && p->id == id) {
            tty_write(tty, "Process "); print_number(tty, id); tty_write(tty, " is ");
            tty_write(tty, state_name(p->state)); tty_write(tty, "\n"); return;
        }
    }
    tty_write(tty, "Process not found.\n");
}

void user_init(const struct limine_hhdm_response *hhdm) {
    direct = hhdm ? hhdm->offset : 0;
}
int user_mount_programs(void) {
    return ramfs_mount_program(hello_elf_start, (uint32_t)(hello_elf_end - hello_elf_start));
}
static uint64_t new_page(void) {
    if (!active_space || active_space->owned_count == MAX_PAGES) return 0;
    uint64_t physical = pmm_allocate();
    if (!physical) return 0;
    active_space->owned[active_space->owned_count++] = physical;
    uint64_t *page = (uint64_t *)(direct + physical);
    for (unsigned int i = 0; i < PAGE / 8; ++i) page[i] = 0;
    return physical;
}
static uint64_t *table(uint64_t physical) { return (uint64_t *)(direct + (physical & ADDRESS_MASK)); }
static int map_page(uint64_t root, uint64_t virtual, int writable) {
    if (!active_space || active_space->mapped_count == MAX_MAPPINGS) return 0;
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
    active_space->mapped[active_space->mapped_count++] = virtual;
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
    if (!active_space) return 0;
    for (unsigned int i = 0; i < active_space->mapped_count; ++i)
        if (active_space->mapped[i] == page) return 1;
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
    /* Leave one unmapped page on each side so stack overflow is contained. */
    for (unsigned int i = 0; i < USER_STACK_PAGES; ++i)
        if (!map_page(root, USER_STACK_BASE + i * PAGE, 1)) return 0;
    if (lookup(root, USER_STACK_GUARD_LOW) || lookup(root, USER_STACK_GUARD_HIGH)) return 0;
    *entry = elf->entry;
    return 1;
}

static process_record_t *prepare_process(tty_t *tty, uint32_t cwd, const char *path) {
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
    if (!image) { tty_write(tty, "Not an executable file.\n"); return (process_record_t *)1; }
    if (!direct || running) { tty_write(tty, "User mode unavailable.\n"); return (process_record_t *)1; }
    process_record_t *process = &processes[(next_process_id - 1) % PROCESS_HISTORY];
    if (process->state == PROC_READY || process->state == PROC_RUNNING || process->state == PROC_BLOCKED) {
        tty_write(tty, "Process table is full.\n"); return (process_record_t *)1;
    }
    process->id = next_process_id++;
    process->state = PROC_LOADING;
    process->code = 0;
    process->context_valid = 0;
    copy_path(process->path, path);
    process->space.root = 0;
    process->space.owned_count = 0;
    process->space.mapped_count = 0;
    active_space = &process->space;
    uint64_t old_root;
    __asm__ volatile("mov %%cr3, %0" : "=r"(old_root));
    uint64_t root = new_page(), entry = 0;
    process->space.root = root;
    if (root) {
        uint64_t *old = table(old_root), *fresh = table(root);
        for (unsigned int i = 256; i < 512; ++i) fresh[i] = old[i];
    }
    if (!root || !load_elf(root, image, size, &entry)) {
        process->state = PROC_LOAD_FAILED;
        process->code = -1;
        tty_write(tty, "Cannot load ELF executable.\n");
        while (process->space.owned_count) pmm_release(process->space.owned[--process->space.owned_count]);
        process->space.root = 0;
        active_space = 0;
        return (process_record_t *)1;
    } else {
        process->state = PROC_READY;
        process->cr3 = root;
        process->context_valid = 1;
        for (unsigned int i = 0; i < 15; ++i) process->context.registers[i] = 0;
        process->context.vector = process->context.error = 0;
        process->context.rip = entry;
        process->context.cs = 0x33;
        process->context.flags = 0x202;
        process->context.user_rsp = USER_STACK_GUARD_HIGH;
        process->context.user_ss = 0x2b;
    }
    active_space = 0;
    return process;
}

int user_spawn_path(tty_t *tty, uint32_t cwd, const char *path) {
    process_record_t *process = prepare_process(tty, cwd, path);
    if (!process) return 0;
    if (process == (process_record_t *)1) return 1;
    tty_write(tty, "Spawned PID "); print_number(tty, process->id); tty_write(tty, "\n");
    return 1;
}

static struct exception_frame *schedule_user_frame(struct exception_frame *frame, int rotate) {
    if (!running || !active_process) return frame;
    process_record_t *current = active_process;
    if (frame && (frame->cs & 3) == 3) user_save_context(frame);
    wake_processes();
    uint32_t current_slot = (uint32_t)(current - processes);
    process_record_t *next = 0;
    if (!rotate && current->state == PROC_RUNNING) next = current;
    else {
        for (unsigned int step = 1; step <= PROCESS_HISTORY; ++step) {
            process_record_t *candidate = &processes[(current_slot + step) % PROCESS_HISTORY];
            if ((candidate->state == PROC_READY || candidate->state == PROC_RUNNING) && candidate->context_valid) {
                next = candidate; break;
            }
        }
    }
    if (!next) {
        running = 0; active_process = 0; active_space = 0;
        gdt_set_kernel_stack(scheduler_kernel_stack);
        __asm__ volatile("mov %0, %%cr3" : : "r"(scheduler_cr3) : "memory");
        user_return();
    }
    next->state = PROC_RUNNING;
    active_process = next;
    active_space = &next->space;
    gdt_set_kernel_stack((uint64_t)(process_kernel_stacks[next - processes] + sizeof(process_kernel_stacks[0])));
    __asm__ volatile("mov %0, %%cr3" : : "r"(next->cr3) : "memory");
    return &next->context;
}

struct exception_frame *user_dispatch_frame(struct exception_frame *frame, int rotate) {
    return schedule_user_frame(frame, rotate);
}

void user_start_queue(tty_t *tty) {
    if (running) { tty_write(tty, "Process queue is already running.\n"); return; }
    process_record_t *first = 0;
    for (unsigned int i = 0; i < PROCESS_HISTORY; ++i) {
        if (processes[i].state == PROC_BLOCKED && timer_ticks() >= processes[i].wake_tick)
            processes[i].state = PROC_READY;
        if (processes[i].state == PROC_READY && processes[i].context_valid) { first = &processes[i]; break; }
    }
    if (!first) { tty_write(tty, "No ready processes. Use spawn first.\n"); return; }
    __asm__ volatile("mov %%cr3, %0" : "=r"(scheduler_cr3));
    scheduler_kernel_stack = gdt_kernel_stack();
    output = tty; running = 1; active_process = first;
    active_space = &first->space; first->state = PROC_RUNNING;
    gdt_set_kernel_stack((uint64_t)(process_kernel_stacks[first - processes] + sizeof(process_kernel_stacks[0])));
    __asm__ volatile("mov %0, %%cr3" : : "r"(first->cr3) : "memory");
    user_enter(&first->kernel_rsp, &first->context);
    __asm__ volatile("mov %0, %%cr3" : : "r"(scheduler_cr3) : "memory");
    gdt_set_kernel_stack(scheduler_kernel_stack);
    output = 0;
    for (unsigned int i = 0; i < PROCESS_HISTORY; ++i) {
        process_record_t *p = &processes[i];
        if (p->state != PROC_EXITED && p->state != PROC_FAULTED) continue;
        while (p->space.owned_count) pmm_release(p->space.owned[--p->space.owned_count]);
        p->space.root = 0;
    }
}

int user_run_path(tty_t *tty, uint32_t cwd, const char *path) {
    process_record_t *prepared = prepare_process(tty, cwd, path);
    if (!prepared) return 0;
    if (prepared == (process_record_t *)1) return 1;
    user_start_queue(tty);
    return 1;
}

void user_syscall(struct exception_frame *frame) {
    uint64_t number = frame->registers[14];
    if (!running) { frame->registers[14] = (uint64_t)-1; return; }
    if (number == 2) {
        exit_code = (int)frame->registers[9];
        active_process->code = exit_code;
        active_process->state = exit_code ? PROC_FAULTED : PROC_EXITED;
        return;
    }
    if (number == 3) {
        uint64_t delay = frame->registers[9];
        if (delay) {
            active_process->wake_tick = timer_ticks() + delay;
            active_process->state = PROC_BLOCKED;
        }
        frame->registers[14] = 0;
        return;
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
    if (running && active_process) {
        active_process->code = -1;
        active_process->state = PROC_FAULTED;
    }
}
