#ifndef RATOS_LINE_DIFF_H
#define RATOS_LINE_DIFF_H

/* The lines that changed between two versions of a file. */

/* sign is '-' for a line only in before, '+' for one only in after.
 * line counts from 1, in the text the line belongs to. */
typedef void (*LineDiffFn)(void *ctx, char sign, int line, const char *text, int len);

typedef struct {
    int added;
    int removed;
} LineDiff;

/* Calls fn (may be NULL) for each changed line, in order. */
LineDiff line_diff(const char *before, const char *after, LineDiffFn fn, void *ctx);

#endif
