#ifndef FLUIDOS_SHELL_H
#define FLUIDOS_SHELL_H
#include "tty.h"
void shell_execute(tty_t *tty, const char *input);
void shell_prompt(tty_t *tty);
#endif
