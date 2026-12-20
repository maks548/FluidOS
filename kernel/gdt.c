#include <stdint.h>
#include "gdt.h"

struct task_state {
    uint32_t reserved0;
    uint64_t rsp[3], reserved1, ist[7], reserved2;
    uint16_t reserved3, io_map_base;
} __attribute__((packed));
struct table_pointer {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static uint64_t gdt[7] __attribute__((aligned(16)));
static struct task_state tss;
static uint8_t kernel_stack[16384] __attribute__((aligned(16)));
static uint8_t double_fault_stack[16384] __attribute__((aligned(16)));
extern void gdt_load(const struct table_pointer *pointer);

void gdt_init(void) {
    gdt[0] = 0;
    gdt[1] = 0x00af9a000000ffffULL;
    gdt[2] = 0x00cf92000000ffffULL;
    tss.rsp[0] = (uint64_t)(kernel_stack + sizeof(kernel_stack));
    tss.ist[0] = (uint64_t)(double_fault_stack + sizeof(double_fault_stack));
    tss.io_map_base = sizeof(tss);
    uint64_t base = (uint64_t)&tss;
    uint64_t limit = sizeof(tss) - 1;
    gdt[3] = (limit & 0xffff) | ((base & 0xffffff) << 16) |
             (0x89ULL << 40) | (((limit >> 16) & 0xf) << 48) |
             (((base >> 24) & 0xff) << 56);
    gdt[4] = base >> 32;
    gdt[5] = 0x00cff2000000ffffULL; /* User data, selector 0x2b. */
    gdt[6] = 0x00affa000000ffffULL; /* User code, selector 0x33. */
    struct table_pointer pointer = {sizeof(gdt) - 1, (uint64_t)gdt};
    gdt_load(&pointer);
}

int gdt_check(void) {
    uint16_t code, task;
    __asm__ volatile("mov %%cs, %0" : "=r"(code));
    __asm__ volatile("str %0" : "=r"(task));
    return code == 0x08 && task == 0x18;
}

uint64_t gdt_kernel_stack(void) { return tss.rsp[0]; }

void gdt_set_kernel_stack(uint64_t stack_top) {
    tss.rsp[0] = stack_top;
}
