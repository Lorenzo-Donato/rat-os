#ifndef RATOS_COACH_H
#define RATOS_COACH_H

#include <stdbool.h>
#include <stddef.h>

#include "arena/chronicle.h"
#include "arena/drills.h"
#include "arena/ledger.h"
#include "arena/waste.h"
#include "core/mission.h"
#include "memories/judge.h"

/* What is left to do in an activity, and what its last run shows. Both
 * are read from the simulation or from the RatVM's report at the moment
 * they are asked for: nothing is stored, so a new round or a new goal
 * changes them by itself. The player's code is read and never written. */

typedef enum { DUTY_REQUIRED, DUTY_ADVISED, DUTY_OPTIONAL, DUTY_COUNT } Duty;

typedef struct {
    Duty duty;
    bool done;
    char text[320];
} CoachTask;

/* A fact has a number or a line behind it. What only may explain it is a
 * guess, and says so. */
typedef enum { FOUND_GOOD, FOUND_FACT, FOUND_GUESS } FoundKind;

typedef struct {
    FoundKind kind;
    char what[240];
    char where[200];     /* file, line and code, or "" */
    char effect[200];    /* what it cost, or "" */
    char how[240];       /* what to look into, or "" */
    const char *why;     /* the id of a Why about it, or NULL */
} Finding;

#define COACH_TASKS 16
#define COACH_FINDINGS 12

/* A match, of a field, a chapter, a battle or a run. */
typedef struct {
    const Match *match;
    const Waste *waste;
    const Ledger *ledger;
    const Chronicle *story;
    const Worktree *files;   /* the player's project */
    int field;               /* like field_at */
    int chapter;             /* of the story, or -1 */
    int best;                /* turns of the best win so far, or 0 */
} MatchCase;

int coach_match_tasks(const MatchCase *c, CoachTask out[COACH_TASKS]);
int coach_match_findings(const MatchCase *c, Finding out[COACH_FINDINGS]);

/* A program checked on many inputs: RatStudio, the Catalog, Rat Memories. */
typedef struct {
    const Mission *mission;
    const MissionReport *report; /* NULL before the first run, or once the text changed */
    int failures;                /* different programs in a row that did not pass */
    int solutions;               /* different ones that did */
    const MemoryExercise *exercise; /* in Rat Memories, or NULL */
    MemoryVerdict verdict;
} ProgramCase;

int coach_program_tasks(const ProgramCase *c, CoachTask out[COACH_TASKS]);
int coach_program_findings(const ProgramCase *c, Finding out[COACH_FINDINGS]);

/* An exercise of the API training. */
int coach_drill_tasks(const Drill *d, bool solved, CoachTask out[COACH_TASKS]);
int coach_drill_findings(const DrillResult *result, Finding out[COACH_FINDINGS]); /* NULL before the first */

/* The first required task not done yet, or the first suggestion; NULL when
 * nothing is left. */
const CoachTask *coach_next(const CoachTask *tasks, int count);

/* As pages in the handbook's markup. */
void coach_tasks_page(const CoachTask *tasks, int count, char *out, size_t size);
void coach_findings_page(const Finding *found, int count, bool ran, char *out, size_t size);

#endif
