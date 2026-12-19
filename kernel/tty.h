#ifndef FLUIDOS_TTY_H
#define FLUIDOS_TTY_H

#include <stdint.h>

#define TTY_COLUMNS 80
#define TTY_ROWS 25
#define TTY_LINE_CAPACITY 120
#define TTY_HISTORY_CAPACITY 8
#define TTY_SCROLLBACK_ROWS 128

typedef enum {
    KEY_CHARACTER, KEY_ENTER, KEY_BACKSPACE, KEY_DELETE,
    KEY_LEFT, KEY_RIGHT, KEY_HOME, KEY_END, KEY_UP, KEY_DOWN,
    KEY_F1, KEY_F2, KEY_PAGE_UP, KEY_PAGE_DOWN
} key_kind_t;

typedef struct {
    key_kind_t kind;
    char character;
    int alt, ctrl;
} key_event_t;

typedef struct {
    char cells[TTY_ROWS][TTY_COLUMNS];
    char scrollback[TTY_SCROLLBACK_ROWS][TTY_COLUMNS];
    uint32_t scroll_head, scroll_count, view_offset;
    uint32_t row, column;
    uint64_t first_row;
    char line[TTY_LINE_CAPACITY + 1];
    uint32_t length, position, drawn_length;
    uint64_t input_row;
    uint32_t input_column;
    char history[TTY_HISTORY_CAPACITY][TTY_LINE_CAPACITY + 1];
    uint32_t history_count, history_position;
    char draft[TTY_LINE_CAPACITY + 1];
    int editing, line_ready;
} tty_t;

void tty_init(tty_t *tty);
void tty_clear(tty_t *tty);
void tty_write(tty_t *tty, const char *text);
void tty_begin_line(tty_t *tty, const char *prompt);
/* Returns 1 when a complete line is ready to read. */
int tty_handle_key(tty_t *tty, key_event_t event);
/* Nonblocking canonical read. Capacity must include the terminating null. */
int tty_read_line(tty_t *tty, char *destination, uint32_t capacity);
char tty_view_cell(const tty_t *tty, uint32_t row, uint32_t column);

#endif
