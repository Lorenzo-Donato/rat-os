/* The bracket that closes, or opens, the one at the cursor. */
#include <string.h>

#include "core/buffer.h"
#include "core/highlight.h"
#include "term/utf8.h"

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
