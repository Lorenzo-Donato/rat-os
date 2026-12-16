#include <stdio.h>
#include <string.h>

#include "core/buffer.h"
#include "core/highlight.h"
#include "term/utf8.h"

/* What a modern code editor does for the writer, on top of the plain
 * edits of buffer.c. */

#define WORK_BYTES (BUFFER_MAX_LINES * BUFFER_LINE_BYTES)

static char work[WORK_BYTES]; /* the new text of several lines */

static int indent_of(const char *line)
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
    if (buf->selecting || buf->col < BUFFER_INDENT || indent_of(line) < buf->col || line[buf->col] != 0) {
        return false;
    }
    int indent = buf->col - BUFFER_INDENT;
    if (indent_of(below) == indent && below[indent] == '}') {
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

static bool is_case(const char *line);

bool buffer_newline(Buffer *buf)
{
    TextPos from;
    TextPos to;
    buffer_selection(buf, &from, &to);
    const char *line = buffer_line(buf, from.row);
    int indent = indent_of(line) < from.col ? indent_of(line) : from.col;
    uint32_t previous = from.col > 0 ? buffer_char(buf, (TextPos){from.row, from.col - 1}) : 0;
    bool opens = previous == '{' || (previous == ':' && is_case(line));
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
    if (indent_of(buffer_line(buf, at.row)) >= at.col) {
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

static void work_add(size_t *used, const char *text)
{
    size_t n = strlen(text);
    if (*used + n < sizeof work) {
        memcpy(work + *used, text, n + 1);
        *used += n;
    }
}

static void work_add_lines(const Buffer *buf, size_t *used, int first, int last)
{
    for (int r = first; r <= last; r++) {
        work_add(used, *used > 0 ? "\n" : "");
        work_add(used, buffer_line(buf, r));
    }
}

/* Replaces whole lines by work[], keeping cursor and selection on their
 * text: the caller says how many rows and columns they moved. */
static bool replace_lines(Buffer *buf, Span s, int rows, int cols)
{
    TextPos cursor = buffer_cursor(buf);
    TextPos anchor = buf->anchor;
    bool selecting = buf->selecting;
    if (!buffer_replace(buf, (TextPos){s.first, 0}, (TextPos){s.last, BUFFER_LINE_BYTES}, work)) {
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
        work_add(&used, neighbor);
        s.first--;
    } else {
        snprintf(neighbor, sizeof neighbor, "%s\n", buffer_line(buf, other));
        work_add(&used, neighbor);
        for (int r = s.first; r <= s.last; r++) {
            work_add(&used, buffer_line(buf, r));
            work_add(&used, r < s.last ? "\n" : "");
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
            work_add(&used, copy + (r - s.first) > 0 ? "\n" : "");
            work_add(&used, buffer_line(buf, r));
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

static bool blank(const char *line)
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
        if (!blank(line)) {
            commented = commented && strncmp(line + indent_of(line), "//", 2) == 0;
            indent = indent_of(line) < indent ? indent_of(line) : indent;
        }
    }
    if (indent == BUFFER_LINE_BYTES) {
        return false; /* only blank lines */
    }
    size_t used = 0;
    for (int r = s.first; r <= s.last; r++) {
        const char *line = buffer_line(buf, r);
        char now[BUFFER_LINE_BYTES + 4];
        if (blank(line)) {
            snprintf(now, sizeof now, "%s", line);
        } else if (commented) {
            const char *rest = line + indent_of(line) + 2;
            snprintf(now, sizeof now, "%*s%s", indent_of(line), "", rest + (rest[0] == ' '));
        } else {
            snprintf(now, sizeof now, "%.*s// %s", indent, line, line + indent);
        }
        work_add(&used, r > s.first ? "\n" : "");
        work_add(&used, now);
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
        int cut = dir > 0 ? 0 : indent_of(line) < BUFFER_INDENT ? indent_of(line) : BUFFER_INDENT;
        char now[BUFFER_LINE_BYTES + BUFFER_INDENT];
        snprintf(now, sizeof now, "%*s%s", dir > 0 && !blank(line) ? BUFFER_INDENT : 0, "", line + cut);
        work_add(&used, r > s.first ? "\n" : "");
        work_add(&used, now);
    }
    return replace_lines(buf, s, 0, dir * BUFFER_INDENT);
}

/* --- format --------------------------------------------------------------------- */

/* Braces outside comments and strings: how much the line opens, and
 * whether it begins by closing. */
static void count_braces(const char *line, const unsigned char *kinds, int *opens, bool *closes_first)
{
    *opens = 0;
    *closes_first = line[indent_of(line)] == '}';
    for (size_t i = 0; line[i] != 0; i++) {
        if (kinds[i] == HL_TEXT) {
            *opens += line[i] == '{' ? 1 : line[i] == '}' ? -1 : 0;
        }
    }
}

/* Builds the tidy text, line by line, and remembers where the cursor's
 * line went. */
typedef struct {
    size_t used;
    int rows;
    int cursor_row;  /* in the old text */
    int cursor_now;
} Tidy;

static void tidy_line(Tidy *t, int indent, const char *text)
{
    char line[BUFFER_LINE_BYTES * 2];
    snprintf(line, sizeof line, "%*s%s", text[0] != 0 ? indent : 0, "", text);
    work_add(&t->used, t->rows++ > 0 ? "\n" : "");
    work_add(&t->used, line);
}

/* A comment of its own, as // lines that fit the editor. */
static void tidy_comment(Tidy *t, int indent, const char *text)
{
    char line[BUFFER_LINE_BYTES * 2] = "//";
    size_t width = 2;
    bool any = false;
    while (*(text += strspn(text, " ")) != 0) {
        size_t n = strcspn(text, " ");
        char word[BUFFER_LINE_BYTES];
        snprintf(word, sizeof word, "%.*s", (int)n, text);
        text += n;
        size_t w = utf8_length(word);
        if (any && (size_t)indent + width + 1 + w > BUFFER_FORMAT_WIDTH) {
            tidy_line(t, indent, line);
            snprintf(line, sizeof line, "//");
            width = 2;
        }
        size_t at = strlen(line);
        snprintf(line + at, sizeof line - at, " %s", word);
        width += 1 + w;
        any = true;
    }
    if (any) {
        tidy_line(t, indent, line);
    }
}

/* The words of a line that is only a comment: without the marks of a
 * block, or the slashes. */
static void comment_words(const char *line, char *out, size_t size)
{
    line += indent_of(line);
    line += strncmp(line, "//", 2) == 0 || strncmp(line, "/*", 2) == 0 ? 2 : line[0] == '*' && line[1] != '/' ? 1 : 0;
    snprintf(out, size, "%s", line);
    size_t n = strlen(out);
    while (n > 0 && out[n - 1] == ' ') {
        out[--n] = 0;
    }
    if (n >= 2 && strcmp(out + n - 2, "*/") == 0) {
        out[n - 2] = 0;
    }
}

static bool only_comment(const char *line, const unsigned char *kinds)
{
    for (int i = indent_of(line); line[i] != 0; i++) {
        if (kinds[i] != HL_COMMENT && line[i] != ' ') {
            return false;
        }
    }
    return !blank(line);
}

/* True if the comment that starts on this line can become // lines: no
 * code shares its lines, and no \\ would glue the next line to it. */
static bool comment_alone(const Buffer *buf, int row)
{
    bool open = false;
    do {
        const char *line = buffer_line(buf, row++);
        unsigned char kinds[BUFFER_LINE_BYTES] = {0};
        highlight_line(line, kinds, &open, NULL, 0);
        if ((!only_comment(line, kinds) && !blank(line)) || strchr(line, '\\') != NULL) {
            return false;
        }
    } while (open && row < buf->count);
    return !open;
}

/* A line of a comment that can be rewritten. A // line that fits only
 * moves: commented code keeps its shape. */
static void tidy_comment_line(Tidy *t, int indent, const char *line)
{
    const char *text = line + indent_of(line);
    if (strncmp(text, "//", 2) == 0 && (size_t)indent + utf8_length(text) <= BUFFER_FORMAT_WIDTH) {
        tidy_line(t, indent, text);
    } else if (text[0] == 0 || strcmp(text, "*") == 0) {
        tidy_line(t, indent, "//");
    } else {
        char words[BUFFER_LINE_BYTES];
        comment_words(line, words, sizeof words);
        tidy_comment(t, indent, words);
    }
}

/* Where the comment after the code begins, or -1. */
static int trailing_comment(const char *line, const unsigned char *kinds)
{
    for (int i = indent_of(line); line[i] != 0; i++) {
        if (kinds[i] == HL_COMMENT) {
            return i > indent_of(line) ? i : -1;
        }
    }
    return -1;
}

/* Code, maybe with a comment after it. If both do not fit, the comment
 * goes to the line above. */
static void tidy_code(Tidy *t, int indent, const char *line, const unsigned char *kinds)
{
    const char *text = line + indent_of(line);
    int at = trailing_comment(line, kinds);
    size_t n = strlen(line);
    bool closed = at >= 0 && (strncmp(line + at, "//", 2) == 0 || (n >= 2 && strcmp(line + n - 2, "*/") == 0));
    if (closed && strchr(text + at - indent_of(line), '\\') == NULL &&
        (size_t)indent + utf8_length(text) > BUFFER_FORMAT_WIDTH) {
        char code[BUFFER_LINE_BYTES];
        char words[BUFFER_LINE_BYTES];
        comment_words(line + at, words, sizeof words);
        tidy_comment(t, indent, words);
        snprintf(code, sizeof code, "%.*s", at - indent_of(line), text);
        size_t end = strlen(code);
        while (end > 0 && code[end - 1] == ' ') {
            code[--end] = 0;
        }
        text = code;
        tidy_line(t, indent, text);
        return;
    }
    tidy_line(t, indent, text);
}

enum { MOST_LEVELS = 64 };

static bool starts_with_word(const char *line, const char *word)
{
    const char *p = line + indent_of(line);
    size_t n = strlen(word);
    return strncmp(p, word, n) == 0 && strchr(" (:{", p[n]) != NULL;
}

static bool is_case(const char *line)
{
    return starts_with_word(line, "case") || starts_with_word(line, "default");
}

/* Inside a switch, what follows a case goes one step further in. */
static int switch_steps(const bool *in_switch, int level, const char *line)
{
    int steps = 0;
    for (int i = 1; i <= level && i < MOST_LEVELS; i++) {
        steps += in_switch[i];
    }
    return steps - (level > 0 && level < MOST_LEVELS && in_switch[level] && is_case(line));
}

bool buffer_format(Buffer *buf)
{
    static char before[WORK_BYTES];
    Tidy t = {.cursor_row = buf->row};
    int depth = 0;
    bool in_switch[MOST_LEVELS] = {false};
    bool comment = false;
    bool rewrite = false; /* the comment this line belongs to */
    work[0] = 0;
    for (int r = 0; r < buf->count; r++) {
        const char *line = buffer_line(buf, r);
        unsigned char kinds[BUFFER_LINE_BYTES] = {0};
        bool inside = comment;
        highlight_line(line, kinds, &comment, NULL, 0);
        rewrite = inside ? rewrite : only_comment(line, kinds) && comment_alone(buf, r);
        int opens;
        bool closes_first;
        count_braces(line, kinds, &opens, &closes_first);
        int level = depth - (closes_first && kinds[indent_of(line)] == HL_TEXT ? 1 : 0);
        level += switch_steps(in_switch, level, line);
        depth = depth + opens < 0 ? 0 : depth + opens;
        if (opens > 0 && depth < MOST_LEVELS) {
            in_switch[depth] = starts_with_word(line, "switch");
        }
        int indent = (level < 0 ? 0 : level) * BUFFER_INDENT;
        t.cursor_now = r == t.cursor_row ? t.rows : t.cursor_now;
        if (rewrite) {
            tidy_comment_line(&t, indent, line);
        } else if (inside) {
            tidy_line(&t, 0, line); /* shared with code: as it is */
        } else if (blank(line)) {
            tidy_line(&t, 0, "");
        } else {
            tidy_code(&t, indent, line, kinds);
        }
    }
    TextPos cursor = buffer_cursor(buf);
    int from_word = cursor.col - indent_of(buffer_line(buf, cursor.row));
    TextPos end = {buf->count - 1, BUFFER_LINE_BYTES};
    if (buffer_get_text(buf, before, sizeof before) >= sizeof before || strcmp(before, work) == 0 ||
        !buffer_replace(buf, (TextPos){0, 0}, end, work)) {
        return false;
    }
    int indent = indent_of(buffer_line(buf, t.cursor_now));
    buffer_move_to(buf, (TextPos){t.cursor_now, indent + (from_word > 0 ? from_word : 0)}, false);
    return true;
}

/* --- brackets ------------------------------------------------------------------- */

static unsigned char all_kinds[BUFFER_MAX_LINES][BUFFER_LINE_BYTES];

static int bracket_dir(char c)
{
    return c == '(' || c == '[' || c == '{' ? 1 : c == ')' || c == ']' || c == '}' ? -1 : 0;
}

static bool bracket_at(const Buffer *buf, int row, int byte)
{
    return byte >= 0 && bracket_dir(buffer_line(buf, row)[byte]) != 0 && all_kinds[row][byte] == HL_TEXT;
}

static int byte_of(const char *line, int col)
{
    size_t n = 0;
    uint32_t cp;
    for (int c = 0; c < col && line[n] != 0; c++) {
        n += utf8_decode(line + n, &cp);
    }
    return (int)n;
}

static TextPos pos_of(const Buffer *buf, int row, int byte)
{
    const char *line = buffer_line(buf, row);
    int col = 0;
    uint32_t cp;
    for (size_t n = 0; (int)n < byte; col++) {
        n += utf8_decode(line + n, &cp);
    }
    return (TextPos){row, col};
}

static char partner(char c)
{
    static const char pairs[] = "()[]{}";
    return pairs[(strchr(pairs, c) - pairs) ^ 1];
}

bool buffer_matching_bracket(const Buffer *buf, TextPos *here, TextPos *there)
{
    bool in_comment = false;
    for (int r = 0; r < buf->count; r++) {
        highlight_line(buffer_line(buf, r), all_kinds[r], &in_comment, NULL, 0);
    }
    int start = byte_of(buffer_line(buf, buf->row), buf->col);
    if (!bracket_at(buf, buf->row, start) && !bracket_at(buf, buf->row, --start)) {
        return false;
    }
    *here = pos_of(buf, buf->row, start);
    char open = buffer_line(buf, buf->row)[start];
    char close = partner(open);
    int dir = bracket_dir(open);
    int depth = 0;
    for (int r = buf->row; r >= 0 && r < buf->count; r += dir) {
        const char *line = buffer_line(buf, r);
        int len = (int)strlen(line);
        for (int i = r == buf->row ? start : dir > 0 ? 0 : len - 1; i >= 0 && i < len; i += dir) {
            if ((line[i] == open || line[i] == close) && bracket_at(buf, r, i)) {
                depth += line[i] == open ? 1 : -1;
                if (depth == 0) {
                    *there = pos_of(buf, r, i);
                    return true;
                }
            }
        }
    }
    return false;
}
