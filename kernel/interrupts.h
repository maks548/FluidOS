#ifndef FLUIDOS_INTERRUPTS_H
#define FLUIDOS_INTERRUPTS_H
#include <stdint.h>
struct exception_frame {
    uint64_t registers[15];
    uint64_t vector, error, rip, cs, flags, user_rsp, user_ss;
};
struct exception_frame *exception_dispatch(struct exception_frame *frame);
void interrupts_init(void);
int interrupts_breakpoint_check(void);
void kernel_log(const char *text);
#endif
