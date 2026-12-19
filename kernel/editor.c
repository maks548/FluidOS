#include "editor.h"
#include "diskfs.h"

#define EDIT_ROWS (TTY_ROWS - 2)

static void visual_position(const editor_t *editor, uint32_t offset,
                            uint32_t *row, uint32_t *col) {
    *row = *col = 0;
    for (uint32_t i = 0; i < offset; ++i) {
        if (editor->text[i] == '\n') { ++*row; *col = 0; }
        else if (++*col == TTY_COLUMNS) { ++*row; *col = 0; }
    }
}

int editor_open(editor_t *editor, uint32_t cwd, const char *path) {
    uint32_t length = 0, index;
    while (path[length] && path[length] != ' ' && length < TTY_LINE_CAPACITY) ++length;
    if (!length || path[length]) return 0;
    fs_result_t result = ramfs_lookup(cwd, path, &index);
    if (result != FS_OK && result != FS_NOT_FOUND) return 0;
    if (result == FS_OK && (ramfs_node(index)->directory || ramfs_is_program(index))) return 0;
    for (uint32_t i = 0; i <= length; ++i) editor->path[i] = path[i];
    editor->cwd = cwd;
    editor->length = result == FS_OK ? ramfs_node(index)->size : 0;
    for (uint32_t i = 0; i < editor->length; ++i)
        editor->text[i] = ramfs_node(index)->data[i];
    editor->text[editor->length] = 0;
    editor->cursor = editor->top = 0;
    editor->active = 1;
    editor->dirty = editor->confirm_quit = 0;
    editor->message = "Ctrl+S save   Ctrl+Q exit";
    return 1;
}

static void move_vertical(editor_t *editor, int direction) {
    uint32_t row, col;
    visual_position(editor, editor->cursor, &row, &col);
    if (!row && direction < 0) return;
    uint32_t target = direction < 0 ? row - 1 : row + 1;
    uint32_t best = editor->cursor, distance = TTY_COLUMNS + 1;
    for (uint32_t i = 0; i <= editor->length; ++i) {
        uint32_t r, c;
        visual_position(editor, i, &r, &c);
        if (r != target) continue;
        uint32_t delta = c > col ? c - col : col - c;
        if (delta < distance) { distance = delta; best = i; }
    }
    editor->cursor = best;
}

void editor_key(editor_t *editor, key_event_t event) {
    if (!editor->active) return;
    if (event.ctrl && event.kind == KEY_CHARACTER) {
        char key = event.character;
        if (key >= 'A' && key <= 'Z') key += 'a' - 'A';
        if (key == 's') {
            fs_result_t result = ramfs_write(editor->cwd, editor->path, editor->text, 0);
            if (result != FS_OK) editor->message = ramfs_error(result);
            else if (!diskfs_save()) editor->message = "Saved in RAM; disk unavailable";
            else { editor->dirty = 0; editor->message = "Saved to disk"; }
            editor->confirm_quit = 0;
        } else if (key == 'q') {
            if (editor->dirty && !editor->confirm_quit) {
                editor->confirm_quit = 1;
                editor->message = "Unsaved changes. Ctrl+Q again to discard";
            } else editor->active = 0;
        }
        return;
    }
    editor->confirm_quit = 0;
    editor->message = "Ctrl+S save   Ctrl+Q exit";
    switch (event.kind) {
        case KEY_LEFT: if (editor->cursor) --editor->cursor; return;
        case KEY_RIGHT: if (editor->cursor < editor->length) ++editor->cursor; return;
        case KEY_UP: move_vertical(editor, -1); return;
        case KEY_DOWN: move_vertical(editor, 1); return;
        case KEY_HOME:
            while (editor->cursor && editor->text[editor->cursor - 1] != '\n') --editor->cursor;
            return;
        case KEY_END:
            while (editor->cursor < editor->length && editor->text[editor->cursor] != '\n') ++editor->cursor;
            return;
        case KEY_BACKSPACE:
            if (!editor->cursor) return;
            --editor->cursor;
            /* Fall through. */
        case KEY_DELETE:
            if (editor->cursor == editor->length) return;
            for (uint32_t i = editor->cursor; i < editor->length; ++i)
                editor->text[i] = editor->text[i + 1];
            --editor->length;
            editor->dirty = 1;
            return;
        case KEY_ENTER: case KEY_CHARACTER: {
            if (editor->length == RAMFS_FILE_SIZE) {
                editor->message = "File limit reached"; return;
            }
            char character = event.kind == KEY_ENTER ? '\n' : event.character;
            for (uint32_t i = editor->length + 1; i > editor->cursor; --i)
                editor->text[i] = editor->text[i - 1];
            editor->text[editor->cursor++] = character;
            ++editor->length;
            editor->dirty = 1;
            return;
        }
        default: return;
    }
}

static void screen_text(tty_t *screen, uint32_t row, const char *text, uint32_t col) {
    while (*text && col < TTY_COLUMNS) screen->cells[row][col++] = *text++;
}

void editor_draw(editor_t *editor, tty_t *screen) {
    uint32_t row, col;
    visual_position(editor, editor->cursor, &row, &col);
    if (row < editor->top) editor->top = row;
    if (row >= editor->top + EDIT_ROWS) editor->top = row - EDIT_ROWS + 1;
    tty_init(screen);
    screen_text(screen, 0, "Edit: ", 0);
    screen_text(screen, 0, editor->path, 6);
    if (editor->dirty) screen->cells[0][TTY_COLUMNS - 1] = '*';
    uint32_t r = 0, c = 0;
    for (uint32_t i = 0; i < editor->length; ++i) {
        char ch = editor->text[i];
        if (ch == '\n') { ++r; c = 0; continue; }
        if (r >= editor->top && r < editor->top + EDIT_ROWS)
            screen->cells[1 + r - editor->top][c] = ch;
        if (++c == TTY_COLUMNS) { ++r; c = 0; }
    }
    screen_text(screen, TTY_ROWS - 1, editor->message, 0);
    screen->row = 1 + row - editor->top;
    screen->column = col;
}
