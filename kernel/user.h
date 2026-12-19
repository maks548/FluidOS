#ifndef FLUIDOS_USER_H
#define FLUIDOS_USER_H
#include "interrupts.h"
#include "limine.h"
#include "tty.h"
void user_init(const struct limine_hhdm_response *hhdm);
void user_run_hello(tty_t *tty);
void user_syscall(struct exception_frame *frame);
void user_fault(struct exception_frame *frame);
#endif
