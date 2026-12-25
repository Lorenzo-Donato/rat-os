#ifndef RATOS_LADDER_PARTS_H
#define RATOS_LADDER_PARTS_H

#include <stddef.h>

#include "battle/difficulty.h"
#include "core/i18n.h"

/* A row for each activity. concept is NULL where the module already
 * teaches it: the lesson of a mission, the theory of a memory chapter.
 * partial is NULL where the activity keeps its own hint, which is one. */
typedef struct {
    const char *id;
    const char *concept[LANG_COUNT];
    const char *strategy[LANG_COUNT];
    const char *structure[LANG_COUNT];
    const char *steps[LANG_COUNT];
    const char *partial[LANG_COUNT];
} LadderRow;

extern const LadderRow ladder_basics[], ladder_memory[], ladder_structs[], ladder_patterns[], ladder_kernel[];
extern const LadderRow ladder_fields[], ladder_chapters[], ladder_problems[], ladder_memories[];
extern const LadderRow ladder_rounds[], ladder_tasks[];
extern const int ladder_basics_count, ladder_memory_count, ladder_structs_count, ladder_patterns_count, ladder_kernel_count;
extern const int ladder_fields_count, ladder_chapters_count, ladder_problems_count, ladder_memories_count;
extern const int ladder_rounds_count, ladder_tasks_count;

/* The API training has no rows: its hints come from the words it trains. */
void ladder_drill_text(int drill, HintLevel level, char *out, size_t size);

#endif
