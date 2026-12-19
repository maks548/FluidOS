#ifndef FLUIDOS_FS_COMMANDS_H
#define FLUIDOS_FS_COMMANDS_H
#include "tty.h"
void fs_commands_help(tty_t *tty);
int fs_command_run(tty_t *tty, uint32_t *cwd, const char *name, const char *args);
#endif
