#ifndef RATOS_MEMORIES_EXERCISES_H
#define RATOS_MEMORIES_EXERCISES_H

#include "memories/memories.h"

/* The exercises, a file for each chapter. chapters.c has their order. */

#define MEMORIES_RENT 5
extern const MemoryExercise memories_rent[MEMORIES_RENT];
#define MEMORIES_ZERO 3
extern const MemoryExercise memories_zero[MEMORIES_ZERO];
#define MEMORIES_GROW 6
extern const MemoryExercise memories_grow[MEMORIES_GROW];
#define MEMORIES_LETGO 3
extern const MemoryExercise memories_letgo[MEMORIES_LETGO];
#define MEMORIES_GHOSTS 4
extern const MemoryExercise memories_ghosts[MEMORIES_GHOSTS];
#define MEMORIES_BROKEN 4
extern const MemoryExercise memories_broken[MEMORIES_BROKEN];
#define MEMORIES_ARENA 5
extern const MemoryExercise memories_arena[MEMORIES_ARENA];
_Static_assert(MEMORIES_RENT + MEMORIES_ZERO + MEMORIES_GROW + MEMORIES_LETGO + MEMORIES_GHOSTS + MEMORIES_BROKEN +
                   MEMORIES_ARENA == MEMORIES_EXERCISES, "an exercise is in no chapter");

/* The page of each chapter. */
extern const char *const theory_rent[LANG_COUNT];
extern const char *const theory_zero[LANG_COUNT];
extern const char *const theory_grow[LANG_COUNT];
extern const char *const theory_letgo[LANG_COUNT];
extern const char *const theory_ghosts[LANG_COUNT];
extern const char *const theory_broken[LANG_COUNT];
extern const char *const theory_arena[LANG_COUNT];

/* For programs with no answer to compare: an example to change at will,
 * or one whose behavior is the question. */
void memories_no_answer(const MissionInput *in, char *out, size_t size);
bool memories_any_output(const MissionInput *in, const char *got);

#endif
