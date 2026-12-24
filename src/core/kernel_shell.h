#ifndef RATOS_KERNEL_SHELL_H
#define RATOS_KERNEL_SHELL_H

#include "core/mission.h"

/* What the missions of act 11 on the shell compute, right or with a usual
 * slip. */

typedef enum {
    EDIT_RIGHT,
    EDIT_STORES,    /* the backspace becomes one more letter */
    EDIT_NO_END,    /* erasing does not move the final 0 */
    EDIT_TOO_FAR,   /* the final 0 falls past the end */
} EditHabit;

/* A case: the size of the line, and the keys. */
void kshell_edit(const MissionInput *in, EditHabit habit, char *out, size_t size);

typedef enum {
    SPLIT_RIGHT,
    SPLIT_WHOLE,    /* the line is a single word */
    SPLIT_NO_END,   /* words run on to the end of the line */
    SPLIT_SPACES,   /* each space starts a word */
    SPLIT_NO_MAX,   /* does not stop at max */
} SplitHabit;

/* A case: the most words, and the letters of the line. */
void kshell_split(const MissionInput *in, SplitHabit habit, char *out, size_t size);

typedef enum {
    RUN_RIGHT,
    RUN_NEVER,      /* compares addresses: no name is ever the same */
    RUN_PREFIX,     /* stops comparing where the typed word ends */
    RUN_SILENT,     /* runs it, and says it did not */
} RunHabit;

/* The commands of the table and, after them, words that are not there. */
enum { SHELL_COMMANDS = 4, SHELL_WORDS = 7 };

/* A case: how many commands the table has, the word typed and how many
 * words came with it. */
void kshell_run(const MissionInput *in, RunHabit habit, char *out, size_t size);

#endif
