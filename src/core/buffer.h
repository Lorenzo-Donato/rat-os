#ifndef RATOS_BUFFER_H
#define RATOS_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The text that the player edits: lines of UTF-8, a cursor and a
 * selection counted in codepoints, undo and redo. Pure logic, no window,
 * so the same rules run in the editor and in tests. Every edit is one
 * replacement of a range, so limits and history are checked in a single
 * place: an edit that does not fit changes nothing and returns false.
 * The conveniences built on top (pairs, whole lines, indentation) are in
 * buffer_edit.c. */

#define BUFFER_MAX_LINES 512
#define BUFFER_LINE_BYTES 256
#define BUFFER_UNDO_DEPTH 64
#define BUFFER_INDENT 4
#define BUFFER_FORMAT_WIDTH 52 /* RatStudio shows this much beside the mission */

typedef struct {
    char text[BUFFER_LINE_BYTES];
} BufferLine;

typedef struct {
    int row;
    int col;
} TextPos;

typedef struct {
    char *text;
    TextPos cursor;
} Snapshot;

typedef struct {
    Snapshot at[BUFFER_UNDO_DEPTH];
    int count;
} History;

typedef struct {
    BufferLine lines[BUFFER_MAX_LINES];
    int count;
    int row;   /* cursor line */
    int col;   /* cursor column, in codepoints */
    bool selecting;
    TextPos anchor;     /* the other end of the selection */
    History undo;
    History redo;
    TextPos word_end;   /* typing here continues the same undo step */
    bool dirty;
} Buffer;

bool buffer_init(Buffer *buf);
void buffer_free(Buffer *buf);

/* Replaces the whole text and forgets the history. Lines are split on
 * '\n'; '\r' is dropped. Returns false if it did not all fit. */
bool buffer_set_text(Buffer *buf, const char *text);

/* Writes the text as "\n"-separated lines into out (NUL-terminated).
 * Returns the number of bytes needed, excluding the NUL. */
size_t buffer_get_text(const Buffer *buf, char *out, size_t size);

int buffer_line_count(const Buffer *buf);
int buffer_line_length(const Buffer *buf, int row);  /* codepoints */
const char *buffer_line(const Buffer *buf, int row);
uint32_t buffer_char(const Buffer *buf, TextPos at); /* 0 at the end of the line */
TextPos buffer_cursor(const Buffer *buf);

/* --- edits: one undo step each, replacing the selection if there is one --- */
bool buffer_replace(Buffer *buf, TextPos from, TextPos to, const char *text);
bool buffer_insert_text(Buffer *buf, const char *text);
bool buffer_insert_codepoint(Buffer *buf, uint32_t cp); /* a typed word is one step */
bool buffer_backspace(Buffer *buf);
bool buffer_delete(Buffer *buf);
bool buffer_undo(Buffer *buf);
bool buffer_redo(Buffer *buf);

/* --- cursor: never changes text. With select, the selection grows --- */
void buffer_move_to(Buffer *buf, TextPos at, bool select);
void buffer_move_left(Buffer *buf, bool select);
void buffer_move_right(Buffer *buf, bool select);
void buffer_move_up(Buffer *buf, bool select);
void buffer_move_down(Buffer *buf, bool select);
void buffer_move_home(Buffer *buf, bool select); /* the first word, then column 0 */
void buffer_move_end(Buffer *buf, bool select);
void buffer_move_word(Buffer *buf, int dir, bool select);

/* --- selection --- */
bool buffer_selection(const Buffer *buf, TextPos *from, TextPos *to); /* false if empty */
void buffer_select_all(Buffer *buf);
void buffer_select_word(Buffer *buf);
size_t buffer_copy(const Buffer *buf, char *out, size_t size); /* the selection, or the line */

/* --- code conveniences (buffer_edit.c) --- */
bool buffer_type(Buffer *buf, uint32_t cp);  /* closes (, [, { and " by itself */
bool buffer_newline(Buffer *buf);            /* keeps the indentation; opens a block after { */
bool buffer_erase(Buffer *buf);              /* Backspace: a whole pair or a step of indentation */
bool buffer_erase_word(Buffer *buf);
bool buffer_cut(Buffer *buf);                /* the selection, or the line */
bool buffer_indent(Buffer *buf, int dir);    /* the selected lines, or at the cursor */
bool buffer_move_lines(Buffer *buf, int dir);
bool buffer_duplicate_lines(Buffer *buf);
bool buffer_delete_lines(Buffer *buf);
bool buffer_toggle_comment(Buffer *buf);
bool buffer_format(Buffer *buf);             /* indents by the braces; comments become // lines that fit */

/* The bracket that pairs with the one at (or just before) the cursor. */
bool buffer_matching_bracket(const Buffer *buf, TextPos *here, TextPos *there);

#endif
