#include "shell.h"

static char lowercase_ascii(char value) {
    if (value >= 'A' && value <= 'Z') {
        return (char)(value - 'A' + 'a');
    }
    return value;
}

static int equals_command(const char *input, const char *command) {
    while (*input != '\0' && *command != '\0') {
        if (lowercase_ascii(*input) != *command) {
            return 0;
        }
        ++input;
        ++command;
    }
    return *input == '\0' && *command == '\0';
}

shell_command_t shell_parse(const char *input, const char **argument) {
    *argument = input;
    if (*input == '\0') {
        return SHELL_COMMAND_EMPTY;
    }
    if (equals_command(input, "help")) {
        return SHELL_COMMAND_HELP;
    }
    if (equals_command(input, "clear")) {
        return SHELL_COMMAND_CLEAR;
    }
    if (equals_command(input, "about")) {
        return SHELL_COMMAND_ABOUT;
    }

    const char *cursor = input;
    const char expected[] = "echo";
    for (unsigned int index = 0; index < 4; ++index) {
        if (*cursor == '\0' || lowercase_ascii(*cursor) != expected[index]) {
            return SHELL_COMMAND_UNKNOWN;
        }
        ++cursor;
    }
    if (*cursor == '\0' || *cursor == ' ') {
        *argument = *cursor == ' ' ? cursor + 1 : cursor;
        return SHELL_COMMAND_ECHO;
    }

    return SHELL_COMMAND_UNKNOWN;
}

void shell_prompt(tty_t *tty) {
    tty_begin_line(tty, "fluid> ");
}

void shell_execute(tty_t *tty, const char *input) {
    const char *argument;
    switch (shell_parse(input, &argument)) {
        case SHELL_COMMAND_EMPTY: break;
        case SHELL_COMMAND_HELP:
            tty_write(tty, "Commands: help, clear, echo, about\nExample: echo hello\n");
            break;
        case SHELL_COMMAND_CLEAR: tty_clear(tty); break;
        case SHELL_COMMAND_ECHO:
            tty_write(tty, argument);
            tty_write(tty, "\n");
            break;
        case SHELL_COMMAND_ABOUT:
            tty_write(tty, "FluidOS x86-64 kernel\nCommands are built into the kernel\n");
            break;
        case SHELL_COMMAND_UNKNOWN:
            tty_write(tty, "Unknown command. Type help for commands.\n");
            break;
    }
}
