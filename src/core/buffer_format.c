/* The formatter: spaces and indentation, never the words. */
#include <stdio.h>
#include <string.h>

#include "core/buffer.h"
#include "core/buffer_parts.h"
#include "core/highlight.h"
#include "term/utf8.h"

/* --- format --------------------------------------------------------------------- */

/* Braces outside comments and strings: how much the line opens, and
 * whether it begins by closing. */
static void count_braces(const char *line, const unsigned char *kinds, int *opens, bool *closes_first)
{
    *opens = 0;
    *closes_first = line[buffer_indent_of(line)] == '}';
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
    buffer_work_add(&t->used, t->rows++ > 0 ? "\n" : "");
    buffer_work_add(&t->used, line);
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
    line += buffer_indent_of(line);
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
    for (int i = buffer_indent_of(line); line[i] != 0; i++) {
        if (kinds[i] != HL_COMMENT && line[i] != ' ') {
            return false;
        }
    }
    return !buffer_blank(line);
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
        if ((!only_comment(line, kinds) && !buffer_blank(line)) || strchr(line, '\\') != NULL) {
            return false;
        }
    } while (open && row < buf->count);
    return !open;
}

/* A line of a comment that can be rewritten. A // line that fits only
 * moves: commented code keeps its shape. */
static void tidy_comment_line(Tidy *t, int indent, const char *line)
{
    const char *text = line + buffer_indent_of(line);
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
    for (int i = buffer_indent_of(line); line[i] != 0; i++) {
        if (kinds[i] == HL_COMMENT) {
            return i > buffer_indent_of(line) ? i : -1;
        }
    }
    return -1;
}

/* Code, maybe with a comment after it. If both do not fit, the comment
 * goes to the line above. */
static void tidy_code(Tidy *t, int indent, const char *line, const unsigned char *kinds)
{
    const char *text = line + buffer_indent_of(line);
    int at = trailing_comment(line, kinds);
    size_t n = strlen(line);
    bool closed = at >= 0 && (strncmp(line + at, "//", 2) == 0 || (n >= 2 && strcmp(line + n - 2, "*/") == 0));
    if (closed && strchr(text + at - buffer_indent_of(line), '\\') == NULL &&
        (size_t)indent + utf8_length(text) > BUFFER_FORMAT_WIDTH) {
        char code[BUFFER_LINE_BYTES];
        char words[BUFFER_LINE_BYTES];
        comment_words(line + at, words, sizeof words);
        tidy_comment(t, indent, words);
        snprintf(code, sizeof code, "%.*s", at - buffer_indent_of(line), text);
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
    const char *p = line + buffer_indent_of(line);
    size_t n = strlen(word);
    return strncmp(p, word, n) == 0 && strchr(" (:{", p[n]) != NULL;
}

bool buffer_is_case(const char *line)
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
    return steps - (level > 0 && level < MOST_LEVELS && in_switch[level] && buffer_is_case(line));
}

bool buffer_format(Buffer *buf)
{
    static char before[WORK_BYTES];
    Tidy t = {.cursor_row = buf->row};
    int depth = 0;
    bool in_switch[MOST_LEVELS] = {false};
    bool comment = false;
    bool rewrite = false; /* the comment this line belongs to */
    buffer_work[0] = 0;
    for (int r = 0; r < buf->count; r++) {
        const char *line = buffer_line(buf, r);
        unsigned char kinds[BUFFER_LINE_BYTES] = {0};
        bool inside = comment;
        highlight_line(line, kinds, &comment, NULL, 0);
        rewrite = inside ? rewrite : only_comment(line, kinds) && comment_alone(buf, r);
        int opens;
        bool closes_first;
        count_braces(line, kinds, &opens, &closes_first);
        int level = depth - (closes_first && kinds[buffer_indent_of(line)] == HL_TEXT ? 1 : 0);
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
        } else if (buffer_blank(line)) {
            tidy_line(&t, 0, "");
        } else {
            tidy_code(&t, indent, line, kinds);
        }
    }
    TextPos cursor = buffer_cursor(buf);
    int from_word = cursor.col - buffer_indent_of(buffer_line(buf, cursor.row));
    TextPos end = {buf->count - 1, BUFFER_LINE_BYTES};
    if (buffer_get_text(buf, before, sizeof before) >= sizeof before || strcmp(before, buffer_work) == 0 ||
        !buffer_replace(buf, (TextPos){0, 0}, end, buffer_work)) {
        return false;
    }
    int indent = buffer_indent_of(buffer_line(buf, t.cursor_now));
    buffer_move_to(buf, (TextPos){t.cursor_now, indent + (from_word > 0 ? from_word : 0)}, false);
    return true;
}
