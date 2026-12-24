#ifndef RATOS_MEMORIES_EXERCISES_H
#define RATOS_MEMORIES_EXERCISES_H

#include "memories/memories.h"

/* The exercises, a file for each chapter. chapters.c has their order. */

#define MEMORIES_FIRST 7
extern const MemoryExercise memories_first_bytes[MEMORIES_FIRST];
#define MEMORIES_STACK 10
extern const MemoryExercise memories_stack[MEMORIES_STACK];
#define MEMORIES_POINT 12
extern const MemoryExercise memories_point[MEMORIES_POINT];
#define MEMORIES_RENT 5
extern const MemoryExercise memories_rent[MEMORIES_RENT];
#define MEMORIES_ZERO 3
extern const MemoryExercise memories_zero[MEMORIES_ZERO];
#define MEMORIES_GROW 6
extern const MemoryExercise memories_grow[MEMORIES_GROW];
#define MEMORIES_LETGO 4
extern const MemoryExercise memories_letgo[MEMORIES_LETGO];
#define MEMORIES_GHOSTS 6
extern const MemoryExercise memories_ghosts[MEMORIES_GHOSTS];
#define MEMORIES_BROKEN 5
extern const MemoryExercise memories_broken[MEMORIES_BROKEN];
#define MEMORIES_ALIGN 10
extern const MemoryExercise memories_align[MEMORIES_ALIGN];
#define MEMORIES_ARENA 8
extern const MemoryExercise memories_arena[MEMORIES_ARENA];
#define MEMORIES_POOL 7
extern const MemoryExercise memories_pool[MEMORIES_POOL];
#define MEMORIES_KINGDOM 8
extern const MemoryExercise memories_kingdom[MEMORIES_KINGDOM];
#define MEMORIES_BEYOND 6
extern const MemoryExercise memories_beyond[MEMORIES_BEYOND];
#define MEMORIES_WARS 9
extern const MemoryExercise memories_wars[MEMORIES_WARS];
#define MEMORIES_ARCHITECT 5
extern const MemoryExercise memories_architect[MEMORIES_ARCHITECT];
_Static_assert(MEMORIES_FIRST + MEMORIES_STACK + MEMORIES_POINT + MEMORIES_RENT + MEMORIES_ZERO + MEMORIES_GROW +
                   MEMORIES_LETGO + MEMORIES_GHOSTS + MEMORIES_BROKEN + MEMORIES_ALIGN + MEMORIES_ARENA +
                   MEMORIES_POOL + MEMORIES_KINGDOM + MEMORIES_BEYOND + MEMORIES_WARS + MEMORIES_ARCHITECT ==
                   MEMORIES_EXERCISES, "an exercise is in no chapter");

/* The page of each chapter. */
extern const char *const theory_first[LANG_COUNT];
extern const char *const theory_stack[LANG_COUNT];
extern const char *const theory_point[LANG_COUNT];
extern const char *const theory_rent[LANG_COUNT];
extern const char *const theory_zero[LANG_COUNT];
extern const char *const theory_grow[LANG_COUNT];
extern const char *const theory_letgo[LANG_COUNT];
extern const char *const theory_ghosts[LANG_COUNT];
extern const char *const theory_broken[LANG_COUNT];
extern const char *const theory_align[LANG_COUNT];
extern const char *const theory_arena[LANG_COUNT];
extern const char *const theory_pool[LANG_COUNT];
extern const char *const theory_kingdom[LANG_COUNT];
extern const char *const theory_beyond[LANG_COUNT];
extern const char *const theory_wars[LANG_COUNT];
extern const char *const theory_architect[LANG_COUNT];

/* For programs with no answer to compare: an example to change at will,
 * or one whose behavior is the question. */
void memories_no_answer(const MissionInput *in, char *out, size_t size);
bool memories_any_output(const MissionInput *in, const char *got);

#endif
