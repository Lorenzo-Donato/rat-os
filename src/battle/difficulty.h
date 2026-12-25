#ifndef RATOS_DIFFICULTY_H
#define RATOS_DIFFICULTY_H

#include <stdbool.h>

#include "arena/arena.h"
#include "arena/run_code.h"
#include "progress/brain.h"

/* How hard the open save plays. In the Arena the rival's program is the
 * same at every level and what changes is its operator: how often a rat
 * gets the wrong order, how often a rewrite does not build, and how long
 * it takes to notice a new round. In the
 * RatStudio the missions are the same too, and what changes is how much
 * R-07 says. It may be changed at any time. */

typedef enum { LEVEL_BEGINNER, LEVEL_INTERMEDIATE, LEVEL_ADVANCED, LEVEL_PURIST, LEVEL_COUNT } Level;

typedef struct {
    RivalSlips slips;
    int bytes;           /* the player's head start in a battle */
    int retakes;         /* rounds of a battle that may be taken up again, and still count */
    CodeHelp code;       /* how much of a run's new files comes written */
    int rehearsals;      /* of the code in each round of a run */
    bool gives_way;      /* a sector's colony spends its head start on every battle it wins */
    bool forecast;       /* told what the next round brings, without a radar */
    bool advice;         /* what a round changes, in words */
    bool structure;      /* an idea of code for each round */
    bool hints;          /* the mission's hint, when asked for */
    HelpLevel most_help; /* R-07 goes no further than this */
    int sooner;          /* and starts this many steps ahead */
} LevelRules;

const LevelRules *level_rules(Level l);
const char *level_name(Level l);
const char *level_about(Level l);   /* one or two sentences */

/* Of the open save. */
Level level_now(void);
void level_set(Level l);            /* kept when the save is written */

/* What R-07 says at this level, given what it would say. */
HelpLevel level_help(Level l, HelpLevel help);

/* The five hints every activity has, from the idea to part of the code.
 * The texts are in guide/ladder.h. */
typedef enum { HINT_OFF, HINT_CONCEPT, HINT_STRATEGY, HINT_STRUCTURE, HINT_PSEUDOCODE, HINT_PARTIAL } HintLevel;

/* The one after current at this level, or HINT_OFF after the last. The
 * advanced level goes from the idea to the structure and stops; the
 * purist one has only the structure. */
HintLevel hint_next(HintLevel current, Level level);
HintLevel hint_before(HintLevel current, Level level);

/* The player's side of a battle at this level. */
void level_setup(Level l, BattleSetup *setup);

#endif
