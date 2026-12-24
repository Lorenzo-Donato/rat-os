#ifndef RATOS_RUN_SCRIPT_H
#define RATOS_RUN_SCRIPT_H

#include "arena/match.h"
#include "arena/rewind.h"
#include "arena/rules.h"

/* A finished run as something to repeat: the code of each round, from the
 * turn it was built, and the cards. On another map the rounds ask the same
 * tasks and offer the same modules, with other places and numbers, so the
 * code meets what it was written for. The open save keeps the last two. */

typedef enum { SCRIPT_LAST, SCRIPT_BEFORE } ScriptAge;

typedef struct {
    MatchStart start;
    uint32_t luck[RUN_ROUNDS]; /* of the draws, once round r began; 0: it never did */
    int took[RUN_ROUNDS];      /* the Module, or MOD_NONE */
    int score;                 /* points ahead at the end */
    Rewind code;               /* only its takes */
} RunScript;

void run_script_init(RunScript *s);
void run_script_free(RunScript *s);

/* A finished run becomes the last one, and that one the one before. False
 * if it cannot be repeated (somebody drove a rat, or part of its code is
 * not known) or was not written. */
bool run_script_keep(const Match *m, const Rewind *r);

/* False, with s empty, if there is none or some of its code does not build. */
bool run_script_load(RunScript *s, ScriptAge age);

/* How the same run begins on another map. */
MatchStart run_script_start(const RunScript *s, uint32_t seed);

/* Before each turn: the draws, the card and the code of that turn. once
 * keeps the code of the first round to the end. False if it does not build. */
bool run_script_turn(RunScript *s, Match *m, bool once, BotProgram **colony);

/* A new game: nobody brings anything from the one before. */
void run_script_rewind(RunScript *s);

#endif
