#ifndef FLUIDOS_SHELL_H
#define FLUIDOS_SHELL_H
extern int gui_requested;
#include "tty.h"
#include "editor.h"
void shell_execute(tty_t *tty, uint32_t *cwd, editor_t *editor, const char *input);
void shell_prompt(tty_t *tty);
#endif
