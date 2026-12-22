#ifndef RATOS_SCENARIOS_H
#define RATOS_SCENARIOS_H

#include "arena/arena.h"
#include "core/worktree.h"

/* The Arena's first sector and the project a new player starts with:
 * one file, a program that almost works. */

extern const ArenaScenario scenario_migalhas;

#define ARENA_DEFAULT_SEED 7u

/* Fills an empty worktree with the starter project (bot.c only). */
void arena_starter_project(Worktree *wt);

/* The starter's bot.c, for tests and for "restore the example". */
extern const char *const arena_starter_bot;
extern const char *const arena_starter_bot_en;

#endif
