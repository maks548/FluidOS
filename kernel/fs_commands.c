#include "fs_commands.h"
#include "ramfs.h"
#include "diskfs.h"

typedef void (*fs_handler_t)(tty_t *, uint32_t *, const char *);
typedef struct { const char *name, *description; fs_handler_t run; } fs_command_t;

static int equal(const char *a, const char *b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static void report(tty_t *tty, fs_result_t result) {
    if (result != FS_OK) {
        tty_write(tty, "Error: ");
        tty_write(tty, ramfs_error(result));
        tty_write(tty, "\n");
    }
}
static void report_change(tty_t *tty, fs_result_t result) {
    report(tty, result);
    if (result == FS_OK && !diskfs_save())
        tty_write(tty, "Warning: changes are only in RAM.\n");
}

/* Paths are a single word. The rest of the line is file content for write. */
static const char *split_path(const char *args, char *path) {
    uint32_t i = 0;
    while (*args == ' ') ++args;
    while (*args && *args != ' ' && i < TTY_LINE_CAPACITY) path[i++] = *args++;
    path[i] = '\0';
    while (*args == ' ') ++args;
    return args;
}

static void print_path(tty_t *tty, uint32_t cwd) {
    uint32_t chain[RAMFS_NODES], count = 0;
    while (cwd != RAMFS_ROOT && count < RAMFS_NODES) {
        const fs_node_t *node = ramfs_node(cwd);
        if (!node) break;
        chain[count++] = cwd;
        cwd = node->parent;
    }
    if (!count) tty_write(tty, "/");
    while (count) {
        tty_write(tty, "/");
        tty_write(tty, ramfs_node(chain[--count])->name);
    }
}

static void cmd_pwd(tty_t *tty, uint32_t *cwd, const char *args) {
    (void)args;
    print_path(tty, *cwd);
    tty_write(tty, "\n");
}
static void cmd_cd(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    split_path(args, path);
    uint32_t index;
    fs_result_t result = ramfs_lookup(*cwd, *path ? path : "/", &index);
    if (result == FS_OK && !ramfs_node(index)->directory) result = FS_NOT_DIRECTORY;
    if (result == FS_OK) {
        ramfs_change_directory(*cwd, index);
        *cwd = index;
    }
    report(tty, result);
}
static void cmd_ls(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    split_path(args, path);
    uint32_t index;
    fs_result_t result = ramfs_lookup(*cwd, *path ? path : ".", &index);
    if (result == FS_OK && !ramfs_node(index)->directory) result = FS_NOT_DIRECTORY;
    if (result != FS_OK) { report(tty, result); return; }
    for (uint32_t i = 1; i < RAMFS_VISIBLE_NODES; ++i) {
        const fs_node_t *node = ramfs_node(i);
        if (!node || node->parent != index) continue;
        tty_write(tty, node->name);
        if (node->directory) tty_write(tty, "/");
        tty_write(tty, "\n");
    }
}
static void cmd_mkdir(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    split_path(args, path);
    report_change(tty, ramfs_create(*cwd, path, 1));
}
static void cmd_touch(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    split_path(args, path);
    fs_result_t result = ramfs_create(*cwd, path, 0);
    report_change(tty, result == FS_EXISTS ? FS_OK : result);
}
static void cmd_cat(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    split_path(args, path);
    uint32_t index;
    fs_result_t result = ramfs_lookup(*cwd, path, &index);
    if (result == FS_OK && ramfs_node(index)->directory) result = FS_IS_DIRECTORY;
    if (result != FS_OK) { report(tty, result); return; }
    if (ramfs_is_program(index)) { tty_write(tty, "Binary executable.\n"); return; }
    tty_write(tty, ramfs_node(index)->data);
    tty_write(tty, "\n");
}
static void cmd_write(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    const char *content = split_path(args, path);
    report_change(tty, ramfs_write(*cwd, path, content, 0));
}
static int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static void decode_hex(tty_t *tty, uint32_t *cwd, const char *args, int append) {
    char path[TTY_LINE_CAPACITY + 1];
    const char *hex = split_path(args, path);
    uint8_t bytes[RAMFS_FILE_SIZE];
    uint32_t count = 0;
    while (hex[0] && hex[1]) {
        int high = hex_value(hex[0]), low = hex_value(hex[1]);
        if (high < 0 || low < 0 || count == RAMFS_FILE_SIZE) { tty_write(tty, "Invalid or oversized hex data.\n"); return; }
        bytes[count++] = (uint8_t)((high << 4) | low);
        hex += 2;
    }
    if (!path[0] || !count || *hex) { tty_write(tty, "Usage: writehex path even-length-hex\n"); return; }
    report_change(tty, append ? ramfs_append_bytes(*cwd, path, bytes, count) :
                                ramfs_write_bytes(*cwd, path, bytes, count));
}
static void cmd_writehex(tty_t *tty, uint32_t *cwd, const char *args) { decode_hex(tty, cwd, args, 0); }
static void cmd_appendhex(tty_t *tty, uint32_t *cwd, const char *args) { decode_hex(tty, cwd, args, 1); }
static void cmd_append(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    const char *content = split_path(args, path);
    report_change(tty, ramfs_write(*cwd, path, content, 1));
}
static void cmd_rm(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    split_path(args, path);
    report_change(tty, ramfs_remove(*cwd, path));
}
static void cmd_rmdir(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1];
    split_path(args, path);
    report_change(tty, ramfs_rmdir(*cwd, path));
}
static void cmd_cp(tty_t *tty, uint32_t *cwd, const char *args) {
    char source[TTY_LINE_CAPACITY + 1], destination[TTY_LINE_CAPACITY + 1];
    const char *rest = split_path(args, source);
    split_path(rest, destination);
    report_change(tty, ramfs_copy(*cwd, source, destination));
}
static void cmd_mv(tty_t *tty, uint32_t *cwd, const char *args) {
    char source[TTY_LINE_CAPACITY + 1], destination[TTY_LINE_CAPACITY + 1];
    const char *rest = split_path(args, source);
    split_path(rest, destination);
    report_change(tty, ramfs_move(*cwd, source, destination));
}
static void cmd_stat(tty_t *tty, uint32_t *cwd, const char *args) {
    char path[TTY_LINE_CAPACITY + 1], digits[11];
    split_path(args, path);
    uint32_t index;
    fs_result_t result = ramfs_lookup(*cwd, path, &index);
    if (result != FS_OK) { report(tty, result); return; }
    const fs_node_t *node = ramfs_node(index);
    tty_write(tty, node->directory ? "Type: directory\n" :
              ramfs_is_program(index) ? "Type: executable\n" : "Type: file\n");
    tty_write(tty, "Size: ");
    uint32_t value = node->size, pos = 10;
    digits[pos] = '\0';
    do { digits[--pos] = (char)('0' + value % 10); value /= 10; } while (value);
    tty_write(tty, digits + pos);
    tty_write(tty, " bytes\n");
}
static const fs_command_t commands[] = {
    {"pwd", "Show current directory", cmd_pwd},
    {"ls", "List directory", cmd_ls},
    {"cd", "Change directory", cmd_cd},
    {"mkdir", "Create directory", cmd_mkdir},
    {"touch", "Create empty file", cmd_touch},
    {"cat", "Read text file", cmd_cat},
    {"write", "Write text: write path text", cmd_write},
    {"writehex", "Write binary bytes from hexadecimal input", cmd_writehex},
    {"appendhex", "Append binary bytes from hexadecimal input", cmd_appendhex},
    {"append", "Append text: append path text", cmd_append},
    {"rm", "Remove file", cmd_rm},
    {"rmdir", "Remove empty directory", cmd_rmdir},
    {"cp", "Copy file: cp source destination", cmd_cp},
    {"mv", "Move or rename: mv source destination", cmd_mv},
    {"stat", "Show file or directory information", cmd_stat}
};

void fs_commands_help(tty_t *tty) {
    for (uint32_t i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
        tty_write(tty, commands[i].name);
        tty_write(tty, " - ");
        tty_write(tty, commands[i].description);
        tty_write(tty, "\n");
    }
}

int fs_command_run(tty_t *tty, uint32_t *cwd, const char *name, const char *args) {
    for (uint32_t i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
        if (equal(name, commands[i].name)) {
            commands[i].run(tty, cwd, args);
            return 1;
        }
    }
    return 0;
}
