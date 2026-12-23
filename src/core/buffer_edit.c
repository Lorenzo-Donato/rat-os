#include <stdio.h>
#include <string.h>

#include "core/buffer.h"
#include "core/buffer_parts.h"
#include "core/highlight.h"

char buffer_work[WORK_BYTES]; /* the new text of several lines */

int buffer_indent_of(const char *line)
{
    return (int)strspn(line, " ");
}

/* --- pairs ---------------------------------------------------------------------- */

static uint32_t closer_of(uint32_t cp)
{
    return cp == '(' ? ')' : cp == '[' ? ']' : cp == '{' ? '}' : cp == '"' ? '"' : 0;
}

/* True if the cursor sits where code is written, not a comment or text. */
static bool in_code(const Buffer *buf)
{
    Highlight h = highlight_at(buf, buffer_cursor(buf));
    return h != HL_COMMENT && h != HL_STRING;
}

/* A } typed alone on a line goes back one level of indentation. If the
 * editor already wrote the } of this block right below, steps over it. */
static bool close_block(Buffer *buf)
{
    const char *line = buffer_line(buf, buf->row);
    const char *below = buffer_line(buf, buf->row + 1);
    if (buf->selecting || buf->col < BUFFER_INDENT || buffer_indent_of(line) < buf->col || line[buf->col] != 0) {
        return false;
    }
    int indent = buf->col - BUFFER_INDENT;
    if (buffer_indent_of(below) == indent && below[indent] == '}') {
        char closing[BUFFER_LINE_BYTES];
        snprintf(closing, sizeof closing, "%*s}", indent, "");
        return buffer_replace(buf, (TextPos){buf->row, 0}, (TextPos){buf->row + 1, indent + 1}, closing);
    }
    return buffer_replace(buf, (TextPos){buf->row, indent}, buffer_cursor(buf), "}");
}

bool buffer_type(Buffer *buf, uint32_t cp)
{
    TextPos from;
    TextPos to;
    bool selected = buffer_selection(buf, &from, &to);
    uint32_t next = buffer_char(buf, to);
    bool closes = cp == ')' || cp == ']' || cp == '}' || cp == '"';
    if (!selected && closes && next == cp) {
        buffer_move_right(buf, false); /* it was already written */
        return true;
    }
    if (cp == '}' && close_block(buf)) {
        return true;
    }
    uint32_t closer = closer_of(cp);
    bool room = next == 0 || next == ' ' || next == ')' || next == ']' || next == ';' || next == ',' || next == '}';
    if (closer != 0 && !selected && room && in_code(buf)) {
        char pair[3] = {(char)cp, (char)closer, 0};
        if (!buffer_insert_text(buf, pair)) {
            return false;
        }
        buffer_move_left(buf, false);
        return true;
    }
    return buffer_insert_codepoint(buf, cp);
}

bool buffer_newline(Buffer *buf)
{
    TextPos from;
    TextPos to;
    buffer_selection(buf, &from, &to);
    const char *line = buffer_line(buf, from.row);
    int indent = buffer_indent_of(line) < from.col ? buffer_indent_of(line) : from.col;
    uint32_t previous = from.col > 0 ? buffer_char(buf, (TextPos){from.row, from.col - 1}) : 0;
    bool opens = previous == '{' || (previous == ':' && buffer_is_case(line));
    bool split = previous == '{' && buffer_char(buf, to) == '}';
    char text[BUFFER_LINE_BYTES * 2 + 8];
    int inner = indent + (opens ? BUFFER_INDENT : 0);
    if (split) { /* {|} becomes a block with an empty line inside */
        snprintf(text, sizeof text, "\n%*s\n%*s", inner, "", indent, "");
    } else {
        snprintf(text, sizeof text, "\n%*s", inner, "");
    }
    if (!buffer_replace(buf, from, to, text)) {
        return false;
    }
    if (split) {
        buffer_move_to(buf, (TextPos){from.row + 1, inner}, false);
    }
    return true;
}

bool buffer_erase(Buffer *buf)
{
    TextPos at = buffer_cursor(buf);
    TextPos from;
    TextPos to;
    if (buffer_selection(buf, &from, &to) || at.col == 0) {
        return buffer_backspace(buf);
    }
    uint32_t previous = buffer_char(buf, (TextPos){at.row, at.col - 1});
    uint32_t next = buffer_char(buf, at);
    if (next != 0 && closer_of(previous) == next) {
        return buffer_replace(buf, (TextPos){at.row, at.col - 1}, (TextPos){at.row, at.col + 1}, "");
    }
    if (buffer_indent_of(buffer_line(buf, at.row)) >= at.col) {
        int col = (at.col - 1) / BUFFER_INDENT * BUFFER_INDENT;
        return buffer_replace(buf, (TextPos){at.row, col}, at, "");
    }
    return buffer_backspace(buf);
}

bool buffer_erase_word(Buffer *buf)
{
    TextPos from;
    TextPos to;
    if (!buffer_selection(buf, &from, &to)) {
        buffer_move_word(buf, -1, true);
    }
    return buffer_backspace(buf);
}

bool buffer_cut(Buffer *buf)
{
    TextPos from;
    TextPos to;
    return buffer_selection(buf, &from, &to) ? buffer_backspace(buf) : buffer_delete_lines(buf);
}

/* --- whole lines ---------------------------------------------------------------- */

typedef struct {
    int first;
    int last;
} Span;

/* The lines of the selection; one it only touches at column 0 is out. */
static Span selected_lines(const Buffer *buf)
{
    TextPos from;
    TextPos to;
    bool selected = buffer_selection(buf, &from, &to);
    Span s = {from.row, to.row};
    if (selected && to.col == 0 && to.row > from.row) {
        s.last--;
    }
    return s;
}

void buffer_work_add(size_t *used, const char *text)
{
    size_t n = strlen(text);
    if (*used + n < sizeof buffer_work) {
        memcpy(buffer_work + *used, text, n + 1);
        *used += n;
    }
}

static void work_add_lines(const Buffer *buf, size_t *used, int first, int last)
{
    for (int r = first; r <= last; r++) {
        buffer_work_add(used, *used > 0 ? "\n" : "");
        buffer_work_add(used, buffer_line(buf, r));
    }
}

/* Replaces whole lines by work[], keeping cursor and selection on their
 * text: the caller says how many rows and columns they moved. */
static bool replace_lines(Buffer *buf, Span s, int rows, int cols)
{
    TextPos cursor = buffer_cursor(buf);
    TextPos anchor = buf->anchor;
    bool selecting = buf->selecting;
    if (!buffer_replace(buf, (TextPos){s.first, 0}, (TextPos){s.last, BUFFER_LINE_BYTES}, buffer_work)) {
        return false;
    }
    if (selecting) {
        buffer_move_to(buf, (TextPos){anchor.row + rows, anchor.col > 0 ? anchor.col + cols : 0}, false);
    }
    buffer_move_to(buf, (TextPos){cursor.row + rows, cursor.col > 0 ? cursor.col + cols : 0}, selecting);
    return true;
}

bool buffer_move_lines(Buffer *buf, int dir)
{
    Span s = selected_lines(buf);
    int other = dir < 0 ? s.first - 1 : s.last + 1;
    if (other < 0 || other >= buf->count) {
        return false;
    }
    char neighbor[BUFFER_LINE_BYTES + 1];
    size_t used = 0;
    if (dir < 0) {
        work_add_lines(buf, &used, s.first, s.last);
        snprintf(neighbor, sizeof neighbor, "\n%s", buffer_line(buf, other));
        buffer_work_add(&used, neighbor);
        s.first--;
    } else {
        snprintf(neighbor, sizeof neighbor, "%s\n", buffer_line(buf, other));
        buffer_work_add(&used, neighbor);
        for (int r = s.first; r <= s.last; r++) {
            buffer_work_add(&used, buffer_line(buf, r));
            buffer_work_add(&used, r < s.last ? "\n" : "");
        }
        s.last++;
    }
    return replace_lines(buf, s, dir, 0);
}

bool buffer_duplicate_lines(Buffer *buf)
{
    Span s = selected_lines(buf);
    size_t used = 0;
    for (int copy = 0; copy < 2; copy++) {
        for (int r = s.first; r <= s.last; r++) {
            buffer_work_add(&used, copy + (r - s.first) > 0 ? "\n" : "");
            buffer_work_add(&used, buffer_line(buf, r));
        }
    }
    return replace_lines(buf, s, s.last - s.first + 1, 0);
}

bool buffer_delete_lines(Buffer *buf)
{
    Span s = selected_lines(buf);
    TextPos from = {s.first, 0};
    TextPos to = {s.last + 1, 0};
    if (s.last + 1 >= buf->count) { /* the last line takes the break before it */
        to = (TextPos){s.last, buffer_line_length(buf, s.last)};
        from = s.first > 0 ? (TextPos){s.first - 1, buffer_line_length(buf, s.first - 1)} : from;
    }
    return buffer_replace(buf, from, to, "");
}

bool buffer_blank(const char *line)
{
    return line[strspn(line, " ")] == 0;
}

bool buffer_toggle_comment(Buffer *buf)
{
    Span s = selected_lines(buf);
    bool commented = true;
    int indent = BUFFER_LINE_BYTES;
    for (int r = s.first; r <= s.last; r++) {
        const char *line = buffer_line(buf, r);
        if (!buffer_blank(line)) {
            commented = commented && strncmp(line + buffer_indent_of(line), "//", 2) == 0;
            indent = buffer_indent_of(line) < indent ? buffer_indent_of(line) : indent;
        }
    }
    if (indent == BUFFER_LINE_BYTES) {
        return false; /* only blank lines */
    }
    size_t used = 0;
    for (int r = s.first; r <= s.last; r++) {
        const char *line = buffer_line(buf, r);
        char now[BUFFER_LINE_BYTES + 4];
        if (buffer_blank(line)) {
            snprintf(now, sizeof now, "%s", line);
        } else if (commented) {
            const char *rest = line + buffer_indent_of(line) + 2;
            snprintf(now, sizeof now, "%*s%s", buffer_indent_of(line), "", rest + (rest[0] == ' '));
        } else {
            snprintf(now, sizeof now, "%.*s// %s", indent, line, line + indent);
        }
        buffer_work_add(&used, r > s.first ? "\n" : "");
        buffer_work_add(&used, now);
    }
    return replace_lines(buf, s, 0, commented ? -3 : 3);
}

bool buffer_indent(Buffer *buf, int dir)
{
    TextPos from;
    TextPos to;
    bool selected = buffer_selection(buf, &from, &to);
    if (!selected && dir > 0) {
        char spaces[BUFFER_INDENT + 1];
        snprintf(spaces, sizeof spaces, "%*s", BUFFER_INDENT - buf->col % BUFFER_INDENT, "");
        return buffer_insert_text(buf, spaces);
    }
    Span s = selected_lines(buf);
    size_t used = 0;
    for (int r = s.first; r <= s.last; r++) {
        const char *line = buffer_line(buf, r);
        int cut = dir > 0 ? 0 : buffer_indent_of(line) < BUFFER_INDENT ? buffer_indent_of(line) : BUFFER_INDENT;
        char now[BUFFER_LINE_BYTES + BUFFER_INDENT];
        snprintf(now, sizeof now, "%*s%s", dir > 0 && !buffer_blank(line) ? BUFFER_INDENT : 0, "", line + cut);
        buffer_work_add(&used, r > s.first ? "\n" : "");
        buffer_work_add(&used, now);
    }
    return replace_lines(buf, s, 0, dir * BUFFER_INDENT);
}
