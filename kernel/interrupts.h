#ifndef FLUIDOS_INTERRUPTS_H
#define FLUIDOS_INTERRUPTS_H
void interrupts_init(void);
int interrupts_breakpoint_check(void);
void kernel_log(const char *text);
#endif
