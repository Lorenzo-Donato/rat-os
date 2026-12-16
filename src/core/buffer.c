#include "core/buffer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "term/utf8.h"

/* Byte offset of codepoint index col inside s. */
static size_t byte_offset(const char *s, int col)
{
    size_t off = 0;
    uint32_t cp;
    for (int i = 0; i < col; i++) {
        size_t used = utf8_decode(s + off, &cp);
        if (used == 0) {
            break;
        }
        off += used;
    }
    return off;
}

/* Appends tail to line; the caller has checked there is room. */
static void append_line(BufferLine *line, const char *tail)
{
    size_t len = strlen(line->text);
    size_t n = strlen(tail);
    memcpy(line->text + len, tail, n + 1);
}

static int line_bytes(const Buffer *buf, int row)
{
    return (int)strlen(buf->lines[row].text);
}

bool buffer_init(Buffer *buf)
{
    memset(buf, 0, sizeof *buf);
    buf->undo_lines = calloc(BUFFER_UNDO_DEPTH * (size_t)BUFFER_MAX_LINES, sizeof(BufferLine));
    buf->undo_counts = calloc(BUFFER_UNDO_DEPTH, sizeof(int));
    buf->undo_rows = calloc(BUFFER_UNDO_DEPTH, sizeof(int));
    buf->undo_cols = calloc(BUFFER_UNDO_DEPTH, sizeof(int));
    if (buf->undo_lines == NULL || buf->undo_counts == NULL || buf->undo_rows == NULL || buf->undo_cols == NULL) {
        buffer_free(buf);
        return false;
    }
    buf->count = 1;
    return true;
}

void buffer_free(Buffer *buf)
{
    free(buf->undo_lines);
    free(buf->undo_counts);
    free(buf->undo_rows);
    free(buf->undo_cols);
    memset(buf, 0, sizeof *buf);
}

/* Saves the current state so the next edit can be undone. The oldest
 * snapshot is dropped when the history is full. */
static void push_undo(Buffer *buf)
{
    if (buf->undo_len == BUFFER_UNDO_DEPTH) {
        memmove(buf->undo_lines, buf->undo_lines + BUFFER_MAX_LINES,
                sizeof(BufferLine) * BUFFER_MAX_LINES * (BUFFER_UNDO_DEPTH - 1));
        memmove(buf->undo_counts, buf->undo_counts + 1, sizeof(int) * (BUFFER_UNDO_DEPTH - 1));
        memmove(buf->undo_rows, buf->undo_rows + 1, sizeof(int) * (BUFFER_UNDO_DEPTH - 1));
        memmove(buf->undo_cols, buf->undo_cols + 1, sizeof(int) * (BUFFER_UNDO_DEPTH - 1));
        buf->undo_len--;
    }
    int slot = buf->undo_len;
    memcpy(buf->undo_lines + (size_t)slot * BUFFER_MAX_LINES, buf->lines, sizeof(BufferLine) * (size_t)buf->count);
    buf->undo_counts[slot] = buf->count;
    buf->undo_rows[slot] = buf->row;
    buf->undo_cols[slot] = buf->col;
    buf->undo_len++;
    buf->dirty = true;
}

bool buffer_set_text(Buffer *buf, const char *text)
{
    buf->count = 1;
    buf->row = 0;
    buf->col = 0;
    buf->lines[0].text[0] = 0;
    size_t len = 0;
    for (const char *p = text; *p != 0; p++) {
        if (*p == '\r') {
            continue;
        }
        if (*p == '\n') {
            if (buf->count == BUFFER_MAX_LINES) {
                return false;
            }
            buf->lines[buf->count].text[0] = 0;
            buf->count++;
            len = 0;
            continue;
        }
        if (len + 1 >= BUFFER_LINE_BYTES) {
            return false; /* line too long for the editor */
        }
        buf->lines[buf->count - 1].text[len++] = *p;
        buf->lines[buf->count - 1].text[len] = 0;
    }
    buf->dirty = false;
    buf->undo_len = 0;
    return true;
}

size_t buffer_get_text(const Buffer *buf, char *out, size_t size)
{
    size_t need = 0;
    for (int r = 0; r < buf->count; r++) {
        size_t n = strlen(buf->lines[r].text);
        if (out != NULL && need + n < size) {
            memcpy(out + need, buf->lines[r].text, n);
        }
        need += n;
        if (r + 1 < buf->count) {
            if (out != NULL && need + 1 < size) {
                out[need] = '\n';
            }
            need++;
        }
    }
    if (out != NULL && size > 0) {
        out[need < size ? need : size - 1] = 0;
    }
    return need;
}

int buffer_line_count(const Buffer *buf)
{
    return buf->count;
}

int buffer_line_length(const Buffer *buf, int row)
{
    if (row < 0 || row >= buf->count) {
        return 0;
    }
    return (int)utf8_length(buf->lines[row].text);
}

const char *buffer_line(const Buffer *buf, int row)
{
    if (row < 0 || row >= buf->count) {
        return "";
    }
    return buf->lines[row].text;
}

bool buffer_insert_codepoint(Buffer *buf, uint32_t cp)
{
    char enc[8];
    size_t n = utf8_encode(cp, enc);
    int bytes = line_bytes(buf, buf->row);
    if (bytes + (int)n >= BUFFER_LINE_BYTES) {
        return false;
    }
    push_undo(buf);
    char *line = buf->lines[buf->row].text;
    size_t at = byte_offset(line, buf->col);
    memmove(line + at + n, line + at, (size_t)bytes - at + 1);
    memcpy(line + at, enc, n);
    buf->col++;
    return true;
}

bool buffer_newline(Buffer *buf)
{
    if (buf->count == BUFFER_MAX_LINES) {
        return false;
    }
    push_undo(buf);
    char *line = buf->lines[buf->row].text;
    size_t at = byte_offset(line, buf->col);

    /* keep the indentation of the line we split */
    char indent[BUFFER_LINE_BYTES];
    size_t ind = 0;
    while (line[ind] == ' ' && ind < sizeof indent - 1) {
        indent[ind] = ' ';
        ind++;
    }
    indent[ind] = 0;

    for (int r = buf->count; r > buf->row + 1; r--) {
        buf->lines[r] = buf->lines[r - 1];
    }
    buf->count++;
    BufferLine *next = &buf->lines[buf->row + 1];
    snprintf(next->text, sizeof next->text, "%s%s", indent, line + at);
    line[at] = 0;
    buf->row++;
    buf->col = (int)ind;
    return true;
}

bool buffer_backspace(Buffer *buf)
{
    if (buf->col == 0 && buf->row == 0) {
        return false;
    }
    push_undo(buf);
    if (buf->col > 0) {
        char *line = buf->lines[buf->row].text;
        size_t from = byte_offset(line, buf->col - 1);
        size_t to = byte_offset(line, buf->col);
        memmove(line + from, line + to, strlen(line + to) + 1);
        buf->col--;
        return true;
    }
    /* join with the line above */
    int above = buf->row - 1;
    int above_len = buffer_line_length(buf, above);
    size_t room = BUFFER_LINE_BYTES - strlen(buf->lines[above].text) - 1;
    if (strlen(buf->lines[buf->row].text) > room) {
        buf->undo_len--; /* nothing changed: drop the snapshot again */
        return false;
    }
    append_line(&buf->lines[above], buf->lines[buf->row].text);
    for (int r = buf->row; r + 1 < buf->count; r++) {
        buf->lines[r] = buf->lines[r + 1];
    }
    buf->count--;
    buf->row = above;
    buf->col = above_len;
    return true;
}

bool buffer_delete(Buffer *buf)
{
    int len = buffer_line_length(buf, buf->row);
    if (buf->col == len && buf->row + 1 >= buf->count) {
        return false;
    }
    push_undo(buf);
    if (buf->col < len) {
        char *line = buf->lines[buf->row].text;
        size_t from = byte_offset(line, buf->col);
        size_t to = byte_offset(line, buf->col + 1);
        memmove(line + from, line + to, strlen(line + to) + 1);
        return true;
    }
    /* join the next line into this one */
    size_t room = BUFFER_LINE_BYTES - strlen(buf->lines[buf->row].text) - 1;
    if (strlen(buf->lines[buf->row + 1].text) > room) {
        buf->undo_len--;
        return false;
    }
    append_line(&buf->lines[buf->row], buf->lines[buf->row + 1].text);
    for (int r = buf->row + 1; r + 1 < buf->count; r++) {
        buf->lines[r] = buf->lines[r + 1];
    }
    buf->count--;
    return true;
}

bool buffer_undo(Buffer *buf)
{
    if (buf->undo_len == 0) {
        return false;
    }
    buf->undo_len--;
    int slot = buf->undo_len;
    buf->count = buf->undo_counts[slot];
    memcpy(buf->lines, buf->undo_lines + (size_t)slot * BUFFER_MAX_LINES, sizeof(BufferLine) * (size_t)buf->count);
    buf->row = buf->undo_rows[slot];
    buf->col = buf->undo_cols[slot];
    return true;
}

void buffer_move_left(Buffer *buf)
{
    if (buf->col > 0) {
        buf->col--;
    } else if (buf->row > 0) {
        buf->row--;
        buf->col = buffer_line_length(buf, buf->row);
    }
}

void buffer_move_right(Buffer *buf)
{
    if (buf->col < buffer_line_length(buf, buf->row)) {
        buf->col++;
    } else if (buf->row + 1 < buf->count) {
        buf->row++;
        buf->col = 0;
    }
}

void buffer_move_up(Buffer *buf)
{
    if (buf->row > 0) {
        buf->row--;
        int len = buffer_line_length(buf, buf->row);
        if (buf->col > len) {
            buf->col = len;
        }
    }
}

void buffer_move_down(Buffer *buf)
{
    if (buf->row + 1 < buf->count) {
        buf->row++;
        int len = buffer_line_length(buf, buf->row);
        if (buf->col > len) {
            buf->col = len;
        }
    }
}

void buffer_move_home(Buffer *buf)
{
    buf->col = 0;
}

void buffer_move_end(Buffer *buf)
{
    buf->col = buffer_line_length(buf, buf->row);
}
