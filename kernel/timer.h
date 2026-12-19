#ifndef FLUIDOS_TIMER_H
#define FLUIDOS_TIMER_H
#include <stdint.h>
#include "tty.h"
#define TIMER_HZ 100
void timer_start(void);
void timer_interrupt(void);
uint64_t timer_ticks(void);
void timer_print_uptime(tty_t *tty);
#endif
