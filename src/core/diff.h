#ifndef RATOS_DIFF_H
#define RATOS_DIFF_H

#include <stdbool.h>

/* Compares what a program printed with what was expected, the way a
 * teacher would: how much space there is between two words, at the end
 * of a line or after the last one does not matter. What differs is
 * shown line by line, and told apart by what it says about the code. */

typedef enum {
    DIFF_NONE,
    DIFF_SPACES,   /* the same characters, with words joined or lines broken elsewhere */
    DIFF_TEXT,     /* the same numbers; the words around them differ */
    DIFF_VALUES,   /* the result is another */
} DiffKind;

#define DIFF_LINE_BYTES 160

typedef struct {
    DiffKind kind;
    int line;                       /* the first that differs, from 1 */
    int want_col, got_col;          /* codepoints before the first difference */
    bool want_ended, got_ended;     /* one of them has no such line */
    char want[DIFF_LINE_BYTES];     /* that line in each */
    char got[DIFF_LINE_BYTES];
} OutputDiff;

void output_diff(const char *want, const char *got, OutputDiff *out);
/* For drawings: the spaces before and between are part of the answer, and
 * whatever differs is DIFF_VALUES. The end of a line still does not matter. */
void output_diff_exact(const char *want, const char *got, OutputDiff *out);

#endif
