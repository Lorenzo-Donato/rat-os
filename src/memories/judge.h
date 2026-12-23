#ifndef RATOS_MEMORIES_JUDGE_H
#define RATOS_MEMORIES_JUDGE_H

#include "memories/memories.h"

/* Decides whether an exercise is done. mission_check runs the program and
 * finds its mistakes; what is particular to a mode is decided here. */

typedef enum {
    VERDICT_DONE,
    VERDICT_FAILED,     /* the report says why */
    VERDICT_WALK,       /* MEM_LEARN: it ran well; now see it to the end */
    VERDICT_EXPENSIVE,  /* MEM_OPTIMIZE: right, but over the limit */
    VERDICT_OTHER_GUESS /* MEM_PREDICT: the machine says something else */
} MemoryVerdict;

/* Runs the player's program. For every mode but MEM_PREDICT. */
MemoryVerdict memories_check(const MemoryExercise *e, const char *source, MissionReport *rep);

/* Runs the program asked about and compares it with the player's guess.
 * Numbers may come with their unit, and spaces do not matter. */
MemoryVerdict memories_predict(const MemoryExercise *e, const char *source, const char *guess, MissionReport *rep);

/* What a MEM_OPTIMIZE limits: heap requests in the worst case, or the steps
 * of an average one. */
int memories_cost(const MemoryExercise *e, const MissionReport *rep);
int memories_limit(const MemoryExercise *e);

/* What the machine says in answer to the exercise's question. */
void memories_answer(const MemoryExercise *e, const MissionReport *rep, char *out, size_t size);

#endif
