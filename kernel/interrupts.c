#include <stdint.h>
#include "interrupts.h"
#include "timer.h"
#include "keyboard.h"
#include "user.h"

struct idt_gate {
    uint16_t offset_low, selector;
    uint8_t ist, attributes;
    uint16_t offset_middle;
    uint32_t offset_high, reserved;
} __attribute__((packed));

struct idt_pointer {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

extern const uint64_t exception_vectors[32];
extern void timer_irq_entry(void);
extern void keyboard_irq_entry(void);
extern void syscall_entry(void);
static struct idt_gate idt[256] __attribute__((aligned(16)));
static volatile unsigned int breakpoint_count;

static void log_hex(uint64_t value) {
    char buffer[19] = "0x";
    const char digits[] = "0123456789abcdef";
    for (unsigned int i = 0; i < 16; ++i)
        buffer[2 + i] = digits[(value >> ((15 - i) * 4)) & 15];
    buffer[18] = '\0';
    kernel_log(buffer);
}

struct exception_frame *exception_dispatch(struct exception_frame *frame) {
    if (frame->vector == 128 && (frame->cs & 3) == 3) {
        user_syscall(frame);
        return user_dispatch_frame(frame, 0);
    }
    if (frame->vector == 32) {
        timer_interrupt();
        user_timer_tick();
        return (frame->cs & 3) == 3 ? user_dispatch_frame(frame, 1) : frame;
    }
    if (frame->vector == 33) {
        keyboard_interrupt();
        return (frame->cs & 3) == 3 ? user_dispatch_frame(frame, 0) : frame;
    }
    if ((frame->cs & 3) == 3 && frame->vector < 32) {
        user_fault(frame);
        return user_dispatch_frame(frame, 0);
    }
    if (frame->vector == 3) {
        ++breakpoint_count;
        return frame;
    }
    kernel_log("CPU exception ");
    log_hex(frame->vector);
    kernel_log(" error ");
    log_hex(frame->error);
    kernel_log(" rip ");
    log_hex(frame->rip);
    if (frame->vector == 14) {
        uint64_t address;
        __asm__ volatile("mov %%cr2, %0" : "=r"(address));
        kernel_log(" cr2 ");
        log_hex(address);
    }
    kernel_log("\n");
    for (;;) __asm__ volatile("cli; hlt");
}

void interrupts_init(void) {
    uint16_t selector;
    __asm__ volatile("mov %%cs, %0" : "=r"(selector));
    for (unsigned int i = 0; i < 256; ++i) {
        idt[i].offset_low = idt[i].selector = idt[i].offset_middle = 0;
        idt[i].ist = idt[i].attributes = 0;
        idt[i].offset_high = idt[i].reserved = 0;
    }
    for (unsigned int i = 0; i <= 33; ++i) {
        uint64_t address = i == 32 ? (uint64_t)timer_irq_entry :
                           i == 33 ? (uint64_t)keyboard_irq_entry : exception_vectors[i];
        idt[i].offset_low = (uint16_t)address;
        idt[i].selector = selector;
        idt[i].attributes = 0x8e;
        if (i == 8) idt[i].ist = 1;
        idt[i].offset_middle = (uint16_t)(address >> 16);
        idt[i].offset_high = (uint32_t)(address >> 32);
    }
    uint64_t syscall = (uint64_t)syscall_entry;
    idt[128].offset_low = (uint16_t)syscall;
    idt[128].selector = selector;
    idt[128].attributes = 0xee;
    idt[128].offset_middle = (uint16_t)(syscall >> 16);
    idt[128].offset_high = (uint32_t)(syscall >> 32);
    struct idt_pointer pointer = {sizeof(idt) - 1, (uint64_t)idt};
    __asm__ volatile("lidt %0" : : "m"(pointer) : "memory");
}

int interrupts_breakpoint_check(void) {
    unsigned int before = breakpoint_count;
    __asm__ volatile("int3" : : : "memory");
    return breakpoint_count == before + 1;
}
