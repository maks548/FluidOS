#include "shell.h"
#include "memory.h"
#include "fs_commands.h"
#include "timer.h"
#include "heap.h"
#include "diskfs.h"
#include "user.h"
#include "installer.h"

typedef void (*command_handler_t)(tty_t *, const char *);
int gui_requested;
static void command_gui(tty_t *tty, const char *args) {
    (void)tty;
    (void)args;
    gui_requested = 1;
}
typedef struct {
    const char *name;
    const char *description;
    command_handler_t run;
} command_entry_t;

static void command_help(tty_t *, const char *);
static void command_clear(tty_t *tty, const char *args) { (void)args; tty_clear(tty); }
static void command_echo(tty_t *tty, const char *args) { tty_write(tty, args); tty_write(tty, "\n"); }
static void command_about(tty_t *tty, const char *args) {
    (void)args;
    tty_write(tty, "FluidOS x86-64 kernel\n");
}
static void command_uname(tty_t *tty, const char *args) {
    (void)args;
    tty_write(tty, "FluidOS x86-64\n");
}
static void command_history(tty_t *tty, const char *args) {
    (void)args;
    for (unsigned int i = 0; i < tty->history_count; ++i) {
        tty_write(tty, tty->history[i]);
        tty_write(tty, "\n");
    }
}
static void command_mem(tty_t *tty, const char *args) { (void)args; memory_print_summary(tty); }
static void command_memmap(tty_t *tty, const char *args) { (void)args; memory_print_map(tty); }
static void command_pages(tty_t *tty, const char *args) { (void)args; memory_print_pages(tty); }
static void command_uptime(tty_t *tty, const char *args) { (void)args; timer_print_uptime(tty); }
static void command_heap(tty_t *tty, const char *args) { (void)args; heap_print(tty); }
static void command_sync(tty_t *tty, const char *args) {
    (void)args;
    tty_write(tty, diskfs_save() ? "Data disk synchronized.\n" : "Data disk unavailable or write failed.\n");
}
static void command_ps(tty_t *tty, const char *args) { (void)args; user_process_list(tty); }
static void command_wait(tty_t *tty, const char *args) { user_process_wait(tty, args); }

static const command_entry_t commands[] = {
    {"gui", "Open the graphical test", command_gui},
    {"help", "List commands", command_help},
    {"clear", "Clear screen and scrollback", command_clear},
    {"echo", "Print text", command_echo},
    {"about", "Describe the kernel", command_about},
    {"uname", "Print system and architecture", command_uname},
    {"history", "List recent commands", command_history},
    {"mem", "Show boot memory summary", command_mem},
    {"memmap", "Show physical memory regions", command_memmap},
    {"pages", "Show physical page allocator counts", command_pages},
    {"uptime", "Show elapsed kernel time", command_uptime},
    {"heap", "Show kernel heap usage", command_heap},
    {"sync", "Save filesystem to data disk", command_sync},
    {"ps", "List recent user process runs", command_ps},
    {"wait", "Inspect a completed process by PID", command_wait},
    {"install", "Install to the dedicated virtual target", installer_command}
};

static void command_help(tty_t *tty, const char *args) {
    (void)args;
    for (unsigned int i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
        tty_write(tty, commands[i].name);
        tty_write(tty, " - ");
        tty_write(tty, commands[i].description);
        tty_write(tty, "\n");
    }
    fs_commands_help(tty);
    tty_write(tty, "edit - Edit a text file\n");
    tty_write(tty, "hello - Run /bin/hello\n");
    tty_write(tty, "spawn path - Prepare a user process\nrun - Start ready processes\n");
}

static char lower(char c) {
    return c >= 'A' && c <= 'Z' ? (char)(c + 'a' - 'A') : c;
}

void shell_prompt(tty_t *tty) {
    tty_begin_line(tty, "fluid> ");
}

void shell_execute(tty_t *tty, uint32_t *cwd, editor_t *editor, const char *input) {
    while (*input == ' ') ++input;
    if (!*input) return;
    const char *end = input;
    while (*end && *end != ' ') ++end;
    const char *args = end;
    while (*args == ' ') ++args;
    if (end - input == 5 && input[0] == 's' && input[1] == 'p' && input[2] == 'a' && input[3] == 'w' && input[4] == 'n') {
        if (!*args || !user_spawn_path(tty, *cwd, args)) tty_write(tty, "Usage: spawn executable-path\n");
        return;
    }
    if (end - input == 3 && input[0] == 'r' && input[1] == 'u' && input[2] == 'n') {
        user_start_queue(tty);
        return;
    }
    if (end - input == 4 && lower(input[0]) == 'e' && lower(input[1]) == 'd' &&
        lower(input[2]) == 'i' && lower(input[3]) == 't') {
        if (!editor_open(editor, *cwd, args)) tty_write(tty, "Usage: edit file-path\n");
        return;
    }
    for (unsigned int i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
        const char *name = commands[i].name;
        const char *word = input;
        while (word < end && *name && lower(*word) == *name) { ++word; ++name; }
        if (word == end && !*name) {
            commands[i].run(tty, args);
            return;
        }
    }
    char name[TTY_LINE_CAPACITY + 1], path[TTY_LINE_CAPACITY + 1];
    uint32_t length = 0;
    while (input < end) {
        path[length] = *input;
        name[length++] = lower(*input++);
    }
    name[length] = '\0';
    path[length] = '\0';
    if (fs_command_run(tty, cwd, name, args)) return;
    if (user_run_path(tty, *cwd, path)) return;
    tty_write(tty, "Unknown command. Type help for commands.\n");
}
