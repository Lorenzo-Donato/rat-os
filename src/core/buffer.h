#ifndef RATOS_BUFFER_H
#define RATOS_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The text that the player edits in RatStudio: lines of UTF-8, a cursor
 * counted in codepoints, and undo by snapshot. Pure logic, no window, so
 * the same rules run in the editor and in tests. */

#define BUFFER_MAX_LINES 512
#define BUFFER_LINE_BYTES 256
#define BUFFER_UNDO_DEPTH 64

typedef struct {
    char text[BUFFER_LINE_BYTES];
} BufferLine;

typedef struct {
    BufferLine lines[BUFFER_MAX_LINES];
    int count;
    int row;   /* cursor line */
    int col;   /* cursor column, in codepoints */
    /* snapshots for undo: each is the text and cursor before an edit */
    BufferLine *undo_lines;
    int *undo_counts;
    int *undo_rows;
    int *undo_cols;
    int undo_len;
    bool dirty;
} Buffer;

bool buffer_init(Buffer *buf);
void buffer_free(Buffer *buf);

/* Replaces the whole text. Lines are split on '\n'; a '\r' before it is dropped. */
bool buffer_set_text(Buffer *buf, const char *text);

/* Writes the text as "\n"-separated lines into out (NUL-terminated).
 * Returns the number of bytes needed, excluding the NUL. */
size_t buffer_get_text(const Buffer *buf, char *out, size_t size);

int buffer_line_count(const Buffer *buf);
int buffer_line_length(const Buffer *buf, int row);  /* codepoints */
const char *buffer_line(const Buffer *buf, int row);

/* Edits. Each one that changes text pushes an undo snapshot first. */
bool buffer_insert_codepoint(Buffer *buf, uint32_t cp);
bool buffer_newline(Buffer *buf);  /* keeps the indentation of the line above */
bool buffer_backspace(Buffer *buf);
bool buffer_delete(Buffer *buf);
bool buffer_undo(Buffer *buf);

/* Cursor movement; never changes text. */
void buffer_move_left(Buffer *buf);
void buffer_move_right(Buffer *buf);
void buffer_move_up(Buffer *buf);
void buffer_move_down(Buffer *buf);
void buffer_move_home(Buffer *buf);
void buffer_move_end(Buffer *buf);

#endif
