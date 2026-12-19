#ifndef FLUIDOS_SHELL_H
#define FLUIDOS_SHELL_H
#include "tty.h"

typedef enum {
    SHELL_COMMAND_EMPTY,
    SHELL_COMMAND_HELP,
    SHELL_COMMAND_CLEAR,
    SHELL_COMMAND_ECHO,
    SHELL_COMMAND_ABOUT,
    SHELL_COMMAND_UNKNOWN
} shell_command_t;

shell_command_t shell_parse(const char *input, const char **argument);
void shell_execute(tty_t *tty, const char *input);
void shell_prompt(tty_t *tty);

#endif
