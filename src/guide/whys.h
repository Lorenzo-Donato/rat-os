#ifndef RATOS_WHYS_H
#define RATOS_WHYS_H

#include <stddef.h>

#include "core/i18n.h"
#include "guide/activity.h"

/* The reasons behind the code: why my_x() + 1 is the cell on the right,
 * why a map needs its width, where y * w + x comes from. R-07 tells them,
 * in every module, and they never say how to solve the activity. */

typedef struct {
    const char *id;
    const char *words;       /* in the code: names, or pieces with no spaces, that call for it */
    const char *topics;      /* pages of the handbook it goes with */
    const char *activities;  /* "field:passo mission:mdc": the ones it was written for */
    const char *question[LANG_COUNT];
    const char *body[LANG_COUNT]; /* in the markup of the handbook */
} WhyNote;

#define WHYS_MOST 64
#define WHYS_COLS 76 /* no question and no line of code or drawing is wider: they do not wrap */

int whys_count(void);
const WhyNote *whys_at(int i);
int whys_find(const char *id);   /* index or -1 */

/* The ones that help in an activity: first those written for it, then
 * those of its subject, then those of what the code uses. a may be NULL,
 * and code too. Fills out, which holds WHYS_MOST, and returns how many. */
int whys_for(const Activity *a, const char *code, int *out);

/* The first line of the code that calls for it, copied without its
 * margin. Returns its number, or 0. Comments and texts do not count. */
int whys_line(const WhyNote *w, const char *code, char *line, size_t size);

#endif
