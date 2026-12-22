#include "core/buffer.h"

#include <stdlib.h>
#include <string.h>

#include "term/utf8.h"

static const TextPos nowhere = {-1, -1};

static bool same(TextPos a, TextPos b)
{
    return a.row == b.row && a.col == b.col;
}

static bool before(TextPos a, TextPos b)
{
    return a.row < b.row || (a.row == b.row && a.col < b.col);
}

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

/* --- reading ------------------------------------------------------------------ */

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

const char *buffer_line(const Buffer *buf, int row)
{
    return row < 0 || row >= buf->count ? "" : buf->lines[row].text;
}

int buffer_line_length(const Buffer *buf, int row)
{
    return (int)utf8_length(buffer_line(buf, row));
}

uint32_t buffer_char(const Buffer *buf, TextPos at)
{
    const char *line = buffer_line(buf, at.row);
    uint32_t cp = 0;
    return utf8_decode(line + byte_offset(line, at.col), &cp) > 0 ? cp : 0;
}

TextPos buffer_cursor(const Buffer *buf)
{
    return (TextPos){buf->row, buf->col};
}

/* --- history ------------------------------------------------------------------ */

static void history_clear(History *h)
{
    for (int i = 0; i < h->count; i++) {
        free(h->at[i].text);
    }
    h->count = 0;
}

static bool snapshot_take(const Buffer *buf, Snapshot *s)
{
    size_t need = buffer_get_text(buf, NULL, 0) + 1;
    s->text = malloc(need);
    s->cursor = buffer_cursor(buf);
    if (s->text != NULL) {
        buffer_get_text(buf, s->text, need);
    }
    return s->text != NULL;
}

/* Takes ownership of the text; the oldest one goes when it is full. */
static void history_push(History *h, Snapshot s)
{
    if (h->count == BUFFER_UNDO_DEPTH) {
        free(h->at[0].text);
        memmove(h->at, h->at + 1, sizeof h->at[0] * (BUFFER_UNDO_DEPTH - 1));
        h->count--;
    }
    h->at[h->count++] = s;
}

/* --- the one edit --------------------------------------------------------------- */

/* Checks that prefix + text + suffix fits the line and file limits. */
static bool fits(const Buffer *buf, int rows_removed, size_t prefix, const char *text, size_t suffix)
{
    size_t len = prefix;
    int added = 0;
    for (const char *p = text; *p != 0; p++) {
        if (*p == '\n') {
            added++;
            len = 0;
        } else if (*p != '\r' && ++len >= BUFFER_LINE_BYTES) {
            return false;
        }
    }
    return len + suffix < BUFFER_LINE_BYTES && buf->count - rows_removed + added <= BUFFER_MAX_LINES;
}

static int count_newlines(const char *text)
{
    int n = 0;
    for (const char *p = text; *p != 0; p++) {
        n += *p == '\n';
    }
    return n;
}

/* Changes the text without history. The cursor ends after the new text. */
static bool apply(Buffer *buf, TextPos from, TextPos to, const char *text)
{
    size_t start = byte_offset(buf->lines[from.row].text, from.col);
    char suffix[BUFFER_LINE_BYTES];
    const char *rest = buf->lines[to.row].text + byte_offset(buf->lines[to.row].text, to.col);
    size_t suffix_len = strlen(rest);
    memcpy(suffix, rest, suffix_len + 1);
    if (!fits(buf, to.row - from.row, start, text, suffix_len)) {
        return false;
    }
    int added = count_newlines(text);
    int tail = to.row + 1; /* lines after the range */
    memmove(&buf->lines[from.row + added + 1], &buf->lines[tail], sizeof(BufferLine) * (size_t)(buf->count - tail));
    buf->count += added - (to.row - from.row);

    int row = from.row;
    size_t len = start;
    for (const char *p = text; *p != 0; p++) {
        if (*p == '\n') {
            buf->lines[row].text[len] = 0;
            row++;
            len = 0;
        } else if (*p != '\r') {
            buf->lines[row].text[len++] = *p;
        }
    }
    buf->lines[row].text[len] = 0;
    buf->row = row;
    buf->col = (int)utf8_length(buf->lines[row].text);
    memcpy(buf->lines[row].text + len, suffix, suffix_len + 1);
    buf->selecting = false;
    return true;
}

static bool edit(Buffer *buf, TextPos from, TextPos to, const char *text, bool same_step)
{
    Snapshot s = {NULL, {0, 0}};
    bool saved = !same_step && snapshot_take(buf, &s);
    if (!apply(buf, from, to, text)) {
        free(s.text);
        return false;
    }
    if (saved) {
        history_push(&buf->undo, s);
    }
    history_clear(&buf->redo);
    buf->word_end = nowhere;
    buf->dirty = true;
    return true;
}

bool buffer_replace(Buffer *buf, TextPos from, TextPos to, const char *text)
{
    if (same(from, to) && text[0] == 0) {
        return false;
    }
    return edit(buf, from, to, text, false);
}

static bool step_back(Buffer *buf, History *from, History *to)
{
    if (from->count == 0) {
        return false;
    }
    Snapshot now;
    if (snapshot_take(buf, &now)) {
        history_push(to, now);
    }
    Snapshot s = from->at[--from->count];
    TextPos end = {buf->count - 1, buffer_line_length(buf, buf->count - 1)};
    apply(buf, (TextPos){0, 0}, end, s.text);
    buf->row = s.cursor.row;
    buf->col = s.cursor.col;
    buf->word_end = nowhere;
    buf->dirty = true;
    free(s.text);
    return true;
}

bool buffer_undo(Buffer *buf)
{
    return step_back(buf, &buf->undo, &buf->redo);
}

bool buffer_redo(Buffer *buf)
{
    return step_back(buf, &buf->redo, &buf->undo);
}

/* --- life --------------------------------------------------------------------- */

bool buffer_init(Buffer *buf)
{
    memset(buf, 0, sizeof *buf);
    buf->count = 1;
    buf->word_end = nowhere;
    return true;
}

void buffer_free(Buffer *buf)
{
    history_clear(&buf->undo);
    history_clear(&buf->redo);
    memset(buf, 0, sizeof *buf);
}

bool buffer_set_text(Buffer *buf, const char *text)
{
    bool whole = true;
    size_t len = 0;
    buf->count = 1;
    for (const char *p = text; *p != 0 && whole; p++) {
        if (*p == '\n') {
            whole = buf->count < BUFFER_MAX_LINES;
            if (whole) {
                buf->lines[buf->count - 1].text[len] = 0;
                buf->count++;
                len = 0;
            }
        } else if (*p != '\r') {
            whole = len + 1 < BUFFER_LINE_BYTES;
            if (whole) {
                buf->lines[buf->count - 1].text[len++] = *p;
            }
        }
    }
    buf->lines[buf->count - 1].text[len] = 0;
    buf->row = 0;
    buf->col = 0;
    buf->selecting = false;
    buf->word_end = nowhere;
    buf->dirty = false;
    history_clear(&buf->undo);
    history_clear(&buf->redo);
    return whole;
}

/* --- selection ------------------------------------------------------------------ */

bool buffer_selection(const Buffer *buf, TextPos *from, TextPos *to)
{
    TextPos cursor = buffer_cursor(buf);
    bool forward = buf->selecting && before(buf->anchor, cursor);
    *from = buf->selecting && forward ? buf->anchor : cursor;
    *to = buf->selecting && !forward ? buf->anchor : cursor;
    return buf->selecting && !same(buf->anchor, cursor);
}

void buffer_select_all(Buffer *buf)
{
    buf->selecting = true;
    buf->anchor = (TextPos){0, 0};
    buf->row = buf->count - 1;
    buf->col = buffer_line_length(buf, buf->row);
}

size_t buffer_copy(const Buffer *buf, char *out, size_t size)
{
    TextPos from;
    TextPos to;
    bool whole_line = !buffer_selection(buf, &from, &to);
    if (whole_line) {
        from.col = 0;
        to.col = buffer_line_length(buf, to.row);
    }
    size_t n = 0;
    for (int r = from.row; r <= to.row; r++) {
        const char *line = buf->lines[r].text;
        size_t a = r == from.row ? byte_offset(line, from.col) : 0;
        size_t b = r == to.row ? byte_offset(line, to.col) : strlen(line);
        bool newline = r < to.row || whole_line;
        for (size_t i = a; i < b + (newline ? 1 : 0); i++) {
            if (n + 1 < size) {
                out[n] = i < b ? line[i] : '\n';
            }
            n++;
        }
    }
    if (size > 0) {
        out[n < size ? n : size - 1] = 0;
    }
    return n;
}

/* --- basic edits ---------------------------------------------------------------- */

bool buffer_insert_text(Buffer *buf, const char *text)
{
    TextPos from;
    TextPos to;
    buffer_selection(buf, &from, &to);
    return buffer_replace(buf, from, to, text);
}

static bool word_char(uint32_t cp)
{
    return (cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z') || (cp >= '0' && cp <= '9') || cp == '_' || cp > 127;
}

void buffer_select_word(Buffer *buf)
{
    TextPos left = buffer_cursor(buf), right = left;
    if (!word_char(buffer_char(buf, left))) return;
    while (left.col > 0 && word_char(buffer_char(buf, (TextPos){left.row, left.col - 1}))) left.col--;
    while (word_char(buffer_char(buf, right))) right.col++;
    buffer_move_to(buf, left, false);
    buffer_move_to(buf, right, true);
}

bool buffer_insert_codepoint(Buffer *buf, uint32_t cp)
{
    char text[8];
    text[utf8_encode(cp, text)] = 0;
    TextPos from;
    TextPos to;
    bool selected = buffer_selection(buf, &from, &to);
    bool same_word = word_char(cp) && !selected && same(buf->word_end, from);
    if (!edit(buf, from, to, text, same_word)) {
        return false;
    }
    if (word_char(cp)) {
        buf->word_end = buffer_cursor(buf);
    }
    return true;
}

/* Deletes the selection, or from the cursor to where it would move. */
static bool erase_towards(Buffer *buf, void (*move)(Buffer *, bool))
{
    TextPos from;
    TextPos to;
    if (!buffer_selection(buf, &from, &to)) {
        TextPos cursor = buffer_cursor(buf);
        move(buf, false);
        TextPos other = buffer_cursor(buf);
        buf->row = cursor.row;
        buf->col = cursor.col;
        from = before(other, cursor) ? other : cursor;
        to = before(other, cursor) ? cursor : other;
    }
    return buffer_replace(buf, from, to, "");
}

bool buffer_backspace(Buffer *buf)
{
    return erase_towards(buf, buffer_move_left);
}

bool buffer_delete(Buffer *buf)
{
    return erase_towards(buf, buffer_move_right);
}

/* --- cursor --------------------------------------------------------------------- */

static int clamp(int v, int max)
{
    return v < 0 ? 0 : v > max ? max : v;
}

void buffer_move_to(Buffer *buf, TextPos at, bool select)
{
    if (select && !buf->selecting) {
        buf->anchor = buffer_cursor(buf);
    }
    buf->selecting = select;
    buf->row = clamp(at.row, buf->count - 1);
    buf->col = clamp(at.col, buffer_line_length(buf, buf->row));
}

/* Without Shift, an arrow first leaves the selection by that side. */
static bool leave_selection(Buffer *buf, bool to_start, bool select)
{
    TextPos from;
    TextPos to;
    if (select || !buffer_selection(buf, &from, &to)) {
        return false;
    }
    buffer_move_to(buf, to_start ? from : to, false);
    return true;
}

void buffer_move_left(Buffer *buf, bool select)
{
    if (leave_selection(buf, true, select)) {
        return;
    }
    TextPos at = {buf->row, buf->col - 1};
    if (buf->col == 0 && buf->row > 0) {
        at = (TextPos){buf->row - 1, BUFFER_LINE_BYTES};
    }
    buffer_move_to(buf, at, select);
}

void buffer_move_right(Buffer *buf, bool select)
{
    if (leave_selection(buf, false, select)) {
        return;
    }
    TextPos at = {buf->row, buf->col + 1};
    if (buf->col == buffer_line_length(buf, buf->row) && buf->row + 1 < buf->count) {
        at = (TextPos){buf->row + 1, 0};
    }
    buffer_move_to(buf, at, select);
}

void buffer_move_up(Buffer *buf, bool select)
{
    buffer_move_to(buf, (TextPos){buf->row - 1, buf->row > 0 ? buf->col : 0}, select);
}

void buffer_move_down(Buffer *buf, bool select)
{
    bool last = buf->row == buf->count - 1;
    buffer_move_to(buf, (TextPos){buf->row + 1, last ? BUFFER_LINE_BYTES : buf->col}, select);
}

void buffer_move_home(Buffer *buf, bool select)
{
    int first = (int)strspn(buf->lines[buf->row].text, " ");
    buffer_move_to(buf, (TextPos){buf->row, buf->col == first ? 0 : first}, select);
}

void buffer_move_end(Buffer *buf, bool select)
{
    buffer_move_to(buf, (TextPos){buf->row, BUFFER_LINE_BYTES}, select);
}

void buffer_move_word(Buffer *buf, int dir, bool select)
{
    TextPos at = buffer_cursor(buf);
    int len = buffer_line_length(buf, at.row);
    if ((dir < 0 && at.col == 0) || (dir > 0 && at.col == len)) {
        (dir < 0 ? buffer_move_left : buffer_move_right)(buf, select);
        return;
    }
    /* the character about to be crossed is at col - 1 going left */
    int ahead = dir < 0 ? -1 : 0;
    bool in_word = false;
    while (dir < 0 ? at.col > 0 : at.col < len) {
        bool word = word_char(buffer_char(buf, (TextPos){at.row, at.col + ahead}));
        if (in_word && !word) {
            break;
        }
        in_word = word;
        at.col += dir;
    }
    buffer_move_to(buf, at, select);
}
