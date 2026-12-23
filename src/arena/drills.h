#ifndef RATOS_DRILLS_H
#define RATOS_DRILLS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arena/arena.h"
#include "core/i18n.h"
#include "vm/vm.h"

/* The API training ("treino-api"): one small exercise for each word a
 * colony's program may call and each function the game calls in it. The
 * player writes a real program of the Arena, and it decides one turn in
 * several little situations. The judge runs a reference program in the
 * same ones and compares what each asked for: any way to get there
 * passes, as long as it uses the words of the exercise. */

typedef enum {
    DRILL_RAT,        /* who and where am I */
    DRILL_EYES,       /* what is around */
    DRILL_HANDS,      /* cargo, breath, thinking */
    DRILL_NEST,       /* stocks and prices */
    DRILL_MEMORY,
    DRILL_WORKS,
    DRILL_COLONY,     /* orders of the whole colony */
    DRILL_ITEMS,
    DRILL_TRAPS,
    DRILL_ROUNDS,     /* and spells, and monuments */
    DRILL_FIELD,      /* insects, allies, ways to win */
    DRILL_TASKS,      /* what only a run has */
    DRILL_NEWS,       /* functions the game calls */
    DRILL_MODULES,    /* the same, one for each module */
    DRILL_GROUPS
} DrillGroup;

#define DRILL_CASES 10      /* situations in each exercise */
#define DRILL_BOARD 8       /* places of the board that may be compared */
#define DRILL_CODE_BYTES 4096

/* One situation: the world before the turn, and what the turn before it
 * left for the callbacks. */
typedef struct {
    Arena arena;
    ArenaLog last;
    Intent asked[ARENA_MAX_UNITS]; /* in that turn */
    Side side;                     /* the colony the program runs */
    int number;                    /* of the situation, from 0 */
    bool fog;                      /* the colony knows only what it sees; else the whole map */
    uint32_t luck;
} DrillWorld;

typedef struct {
    const char *id;                /* names its file in the save */
    DrillGroup group;
    const char *words;             /* what it trains, separated by spaces */
    const char *task[LANG_COUNT];
    const char *hint[LANG_COUNT];
    const char *answer;            /* the reference; on_turn_started may be left out */
    const char *given;             /* code both start with, below the player's */
    const char *facts;             /* expressions worth showing, separated by '|', or NULL */
    void (*make)(DrillWorld *w);   /* fills an empty room */
    int board, memory;             /* how many first places are compared */
} Drill;

int drill_count(void);
const Drill *drill_at(int i);
int drill_find(const char *id);
const char *drill_group_name(DrillGroup g);

/* The word i of an exercise; false past the last. */
bool drill_word(const Drill *d, int i, char *out, size_t size);

/* What the editor opens with, and the whole reference program. */
void drill_starter(const Drill *d, char *out, size_t size);
void drill_answer(const Drill *d, char *out, size_t size);

void drill_world(const Drill *d, int number, DrillWorld *out);

typedef enum {
    DRILL_PASSED,
    DRILL_BROKEN,   /* does not build */
    DRILL_CRASHED,  /* stopped with an error */
    DRILL_WRONG,    /* asked for something else */
    DRILL_UNUSED,   /* right, without one of the words */
} DrillVerdict;

typedef struct {
    DrillVerdict verdict;
    int at;                  /* the situation that failed; cases passed when it is the build */
    VmDiag diag;             /* DRILL_BROKEN, DRILL_CRASHED */
    char why[240];           /* DRILL_WRONG, DRILL_UNUSED: in the player's language */
} DrillResult;

void drill_check(const Drill *d, const char *source, DrillResult *out);

/* Only compiles it, for the mistake under the player's typing. */
bool drill_builds(const char *source, VmDiag *mistake);

/* The turn of one situation as a program plays it, for the screen: the
 * world after it. False if the program does not build. */
bool drill_play(const DrillWorld *w, const char *source, Arena *after, ArenaLog *log, char *printed, size_t size);

/* The values of the exercise's questions in a situation, one per line. */
void drill_facts(const Drill *d, const DrillWorld *w, char *out, size_t size);

/* --- progress, in the open save (treino-api.dat) --- */

bool drill_solved(int i);
int drill_solved_count(void);
bool drill_record(int i);        /* false if it could not be written */
void drill_forget(void);         /* the save closed */
void drill_file_name(int i, char *out, size_t size); /* "api-look.c" */

#endif
