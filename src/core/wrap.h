#ifndef RATOS_WRAP_H
#define RATOS_WRAP_H

/* Long lines of code shown in a narrow window: the line is cut where it
 * reads best and goes on below, indented. The text itself is never
 * changed. Every character belongs to exactly one piece. */

#define WRAP_PIECES 24

typedef struct {
    int start, length;  /* in codepoints */
    int indent;         /* columns before it, on the screen */
} WrapPiece;

/* Cuts a line for a window of cols columns, the last of them kept for the
 * cursor. Returns how many pieces, at least 1. */
int wrap_line(const char *line, int cols, WrapPiece out[WRAP_PIECES]);

/* The piece that shows a column; the end of the line is on the last. */
int wrap_piece_of(const WrapPiece *pieces, int count, int col);

#endif
