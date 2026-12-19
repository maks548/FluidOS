#ifndef FLUIDOS_KEYBOARD_H
#define FLUIDOS_KEYBOARD_H
#include "tty.h"
int keyboard_poll_event(key_event_t *event);
void keyboard_interrupt(void);
#endif
