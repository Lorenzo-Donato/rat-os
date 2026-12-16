#include "core/wrap.h"

#include "core/buffer.h"
#include "term/utf8.h"

/* Where to cut the text from start on, at most room ahead: after the last
 * space, or else after a comma or an opening parenthesis. */
static int cut(const uint32_t *cp, int start, int room)
{
    for (int i = start + room; i > start + room / 3; i--) {
        if (cp[i - 1] == ' ') {
            return i;
        }
    }
    for (int i = start + room; i > start + room / 3; i--) {
        if (cp[i - 1] == ',' || cp[i - 1] == '(') {
            return i;
        }
    }
    return start + room;
}

int wrap_line(const char *line, int cols, WrapPiece out[WRAP_PIECES])
{
    uint32_t cp[BUFFER_LINE_BYTES];
    int total = 0;
    for (size_t used; total < BUFFER_LINE_BYTES && (used = utf8_decode(line, &cp[total])) > 0; line += used) {
        total++;
    }
    int lead = 0;
    while (lead < total && cp[lead] == ' ') {
        lead++;
    }
    bool comment = lead + 1 < total && cp[lead] == '/' && cp[lead + 1] == '/';
    int hang = lead + (comment ? 3 : BUFFER_INDENT); /* under the words of a comment */
    hang = hang < cols / 2 ? hang : cols / 2;
    int count = 0;
    int start = 0;
    int indent = 0;
    int room = cols - 1 < 8 ? 8 : cols - 1;
    while (total - start > room - indent && count < WRAP_PIECES - 1) {
        int end = cut(cp, start, room - indent);
        out[count++] = (WrapPiece){start, end - start, indent};
        start = end;
        indent = hang < room - 4 ? hang : 0;
    }
    out[count++] = (WrapPiece){start, total - start, indent};
    return count;
}

int wrap_piece_of(const WrapPiece *pieces, int count, int col)
{
    int i = 0;
    while (i + 1 < count && col >= pieces[i].start + pieces[i].length) {
        i++;
    }
    return i;
}
