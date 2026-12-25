#ifndef RATOS_LADDER_H
#define RATOS_LADDER_H

#include <stddef.h>

#include "arena/arena.h"
#include "battle/difficulty.h"
#include "guide/activity.h"

/* The five hints of everything the player does, in every module: the
 * concept, the strategy, the data structure, the pseudocode and a piece
 * of the code. A hint is shown when it is asked for, one at a time, and
 * none of them is the whole program. */

/* What a hint is about: an activity, or what a battle asks for now. */
enum { SUBJECT_ROUND = ACTIVITY_KINDS, SUBJECT_TASK, SUBJECT_DRILL, SUBJECT_KINDS };

typedef struct {
    int kind;    /* an ActivityKind, or a SUBJECT_ */
    int index;   /* like activity_at, a RoundKind, a TaskKind, or like drill_at */
} Subject;

static inline Subject subject_of(Activity a)
{
    return (Subject){(int)a.kind, a.index};
}

#define LADDER_TEXT 1200

/* In the player's language, with the markup of the handbook. Empty only
 * if there is no such subject. */
void ladder_text(Subject s, HintLevel level, char *out, size_t size);

/* "2/5 Estratégia" without the number. */
const char *ladder_name(HintLevel level);

/* The furthest hint the player asked for since the save was opened: going
 * back to an earlier one does not hide the others. */
HintLevel ladder_seen(Subject s);
void ladder_see(Subject s, HintLevel level);
void ladder_forget(void);   /* the save closed */

#endif
