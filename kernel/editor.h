#ifndef FLUIDOS_EDITOR_H
#define FLUIDOS_EDITOR_H
#include "tty.h"
#include "ramfs.h"

typedef struct {
    char text[RAMFS_FILE_SIZE + 1], path[TTY_LINE_CAPACITY + 1];
    uint32_t length, cursor, top, cwd;
    int active, dirty, confirm_quit;
    const char *message;
} editor_t;

int editor_open(editor_t *editor, uint32_t cwd, const char *path);
void editor_key(editor_t *editor, key_event_t event);
void editor_draw(editor_t *editor, tty_t *screen);
#endif
