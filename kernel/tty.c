#include "tty.h"

static void copy_line(char *destination, const char *source) {
    uint32_t i = 0;
    while (i < TTY_LINE_CAPACITY && source[i] != '\0') {
        destination[i] = source[i];
        ++i;
    }
    destination[i] = '\0';
}

static uint32_t line_length(const char *line) {
    uint32_t length = 0;
    while (length < TTY_LINE_CAPACITY && line[length] != '\0') ++length;
    return length;
}

void tty_clear(tty_t *tty) {
    for (uint32_t row = 0; row < TTY_ROWS; ++row)
        for (uint32_t col = 0; col < TTY_COLUMNS; ++col)
            tty->cells[row][col] = ' ';
    tty->row = 0;
    tty->column = 0;
    tty->first_row = 0;
    tty->scroll_head = tty->scroll_count = tty->view_offset = 0;
    tty->editing = tty->line_ready = 0;
}

void tty_init(tty_t *tty) {
    tty_clear(tty);
    tty->length = tty->position = tty->drawn_length = 0;
    tty->history_count = tty->history_position = 0;
    tty->line[0] = tty->draft[0] = '\0';
}

static void next_row(tty_t *tty) {
    tty->column = 0;
    if (++tty->row < TTY_ROWS) return;
    for (uint32_t col = 0; col < TTY_COLUMNS; ++col)
        tty->scrollback[tty->scroll_head][col] = tty->cells[0][col];
    tty->scroll_head = (tty->scroll_head + 1) % TTY_SCROLLBACK_ROWS;
    if (tty->scroll_count < TTY_SCROLLBACK_ROWS) ++tty->scroll_count;
    if (tty->view_offset && tty->view_offset < tty->scroll_count) ++tty->view_offset;
    for (uint32_t row = 1; row < TTY_ROWS; ++row)
        for (uint32_t col = 0; col < TTY_COLUMNS; ++col)
            tty->cells[row - 1][col] = tty->cells[row][col];
    for (uint32_t col = 0; col < TTY_COLUMNS; ++col)
        tty->cells[TTY_ROWS - 1][col] = ' ';
    tty->row = TTY_ROWS - 1;
    ++tty->first_row;
}

char tty_view_cell(const tty_t *tty, uint32_t row, uint32_t column) {
    uint32_t index = tty->scroll_count - tty->view_offset + row;
    if (index >= tty->scroll_count) return tty->cells[index - tty->scroll_count][column];
    uint32_t oldest = (tty->scroll_head + TTY_SCROLLBACK_ROWS - tty->scroll_count)
                      % TTY_SCROLLBACK_ROWS;
    return tty->scrollback[(oldest + index) % TTY_SCROLLBACK_ROWS][column];
}

static void put_character(tty_t *tty, char character) {
    if (character == '\n') {
        next_row(tty);
    } else if (character == '\r') {
        tty->column = 0;
    } else if (character >= ' ' && character <= '~') {
        tty->cells[tty->row][tty->column] = character;
        if (++tty->column == TTY_COLUMNS) next_row(tty);
    }
}

void tty_write(tty_t *tty, const char *text) {
    while (*text != '\0') put_character(tty, *text++);
}

void tty_begin_line(tty_t *tty, const char *prompt) {
    tty_write(tty, prompt);
    tty->input_row = tty->first_row + tty->row;
    tty->input_column = tty->column;
    tty->length = tty->position = tty->drawn_length = 0;
    tty->history_position = tty->history_count;
    tty->line[0] = tty->draft[0] = '\0';
    tty->editing = 1;
    tty->line_ready = 0;
}

int tty_read_line(tty_t *tty, char *destination, uint32_t capacity) {
    if (!tty->line_ready || capacity <= tty->length) return 0;
    for (uint32_t i = 0; i <= tty->length; ++i) destination[i] = tty->line[i];
    tty->line_ready = 0;
    return 1;
}

/* The input origin is an absolute row so it survives screen scrolling. */
static void place_input_cursor(tty_t *tty, uint32_t offset) {
    uint32_t column = tty->input_column + offset;
    uint64_t row = tty->input_row + column / TTY_COLUMNS;
    tty->column = column % TTY_COLUMNS;
    tty->row = (uint32_t)(row - tty->first_row);
}

static void redraw_input(tty_t *tty) {
    place_input_cursor(tty, 0);
    for (uint32_t i = 0; i < tty->length; ++i)
        put_character(tty, tty->line[i]);
    for (uint32_t i = tty->length; i < tty->drawn_length; ++i)
        put_character(tty, ' ');
    tty->drawn_length = tty->length;
    place_input_cursor(tty, tty->position);
}

static void remember_line(tty_t *tty) {
    if (tty->length == 0) return;
    if (tty->history_count == TTY_HISTORY_CAPACITY) {
        for (uint32_t i = 1; i < TTY_HISTORY_CAPACITY; ++i)
            copy_line(tty->history[i - 1], tty->history[i]);
        --tty->history_count;
    }
    copy_line(tty->history[tty->history_count++], tty->line);
}

int tty_handle_key(tty_t *tty, key_event_t event) {
    if (!tty->editing) return 0;
    if (event.kind == KEY_PAGE_UP) {
        uint32_t remaining = tty->scroll_count - tty->view_offset;
        tty->view_offset += remaining < TTY_ROWS ? remaining : TTY_ROWS;
        return 0;
    }
    if (event.kind == KEY_PAGE_DOWN) {
        tty->view_offset = tty->view_offset > TTY_ROWS ? tty->view_offset - TTY_ROWS : 0;
        return 0;
    }
    tty->view_offset = 0;
    switch (event.kind) {
        case KEY_ENTER:
            place_input_cursor(tty, tty->length);
            put_character(tty, '\n');
            remember_line(tty);
            tty->editing = 0;
            tty->line_ready = 1;
            return 1;
        case KEY_LEFT:
            if (tty->position > 0) --tty->position;
            break;
        case KEY_RIGHT:
            if (tty->position < tty->length) ++tty->position;
            break;
        case KEY_HOME: tty->position = 0; break;
        case KEY_END: tty->position = tty->length; break;
        case KEY_BACKSPACE:
            if (tty->position == 0) break;
            --tty->position;
            /* Fall through to delete the character at the cursor. */
        case KEY_DELETE:
            if (tty->position < tty->length) {
                for (uint32_t i = tty->position; i < tty->length; ++i)
                    tty->line[i] = tty->line[i + 1];
                --tty->length;
            }
            break;
        case KEY_UP:
            if (tty->history_position == tty->history_count)
                copy_line(tty->draft, tty->line);
            if (tty->history_position > 0) {
                --tty->history_position;
                copy_line(tty->line, tty->history[tty->history_position]);
                tty->length = tty->position = line_length(tty->line);
            }
            break;
        case KEY_DOWN:
            if (tty->history_position < tty->history_count) {
                ++tty->history_position;
                copy_line(tty->line, tty->history_position == tty->history_count
                    ? tty->draft : tty->history[tty->history_position]);
                tty->length = tty->position = line_length(tty->line);
            }
            break;
        case KEY_CHARACTER:
            if (tty->length < TTY_LINE_CAPACITY &&
                event.character >= ' ' && event.character <= '~') {
                for (uint32_t i = tty->length + 1; i > tty->position; --i)
                    tty->line[i] = tty->line[i - 1];
                tty->line[tty->position++] = event.character;
                ++tty->length;
            }
            break;
        default: return 0;
    }
    redraw_input(tty);
    return 0;
}
