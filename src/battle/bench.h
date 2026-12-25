#ifndef RATOS_BENCH_H
#define RATOS_BENCH_H

#include "arena/match.h"
#include "battle/battles.h"
#include "battle/run_script.h"

/* Two programs of the player's on the same maps, against the same rival
 * with the same luck: the code as it is now, and another one. One map
 * proves little; many, side by side, tell a better program from a map
 * that suited it. Runs in small steps, without drawing.
 *
 * A run asks for other code each round, so there it is a finished run that
 * is repeated on other maps: see run_script.h. */

#define BENCH_MOST 64       /* maps */

typedef enum { BENCH_NOW, BENCH_OTHER, BENCH_SIDES } BenchSide;

typedef struct {
    bool played;
    Outcome outcome;
    int mine, theirs;       /* points */
    int turns;
    int cost;               /* see battle_cost */
    int wasted;             /* of a hundred turns of a rat, refused or blocked */
    int sightings[BUG_COUNT], components[BUG_COUNT];
    int traps, disarmed, hybrids, reclaimed;
    long long active, steps, worn;
    int fallen, faults;
    int16_t lead[MATCH_MAX_TURNS + 1]; /* points ahead after each turn */
} BenchGame;

typedef struct {
    int games, wins;
    int mean, middle, worst, best;  /* points ahead at the end */
    int samples, cost, wasted;               /* on average */
    int sightings[BUG_COUNT], components[BUG_COUNT];
    int traps, disarmed, hybrids, reclaimed;
    long long active, steps, worn;
    int fallen, faults;             /* in all */
} BenchSum;

/* Map by map, which one ended further ahead. */
typedef struct {
    int now, other, same;
    int luck;  /* in a hundred: equal programs would differ as much at most so often */
} BenchDuel;

/* What the last run is compared with. */
typedef enum { RUN_ONCE, RUN_BEFORE } RunOther; /* itself with the first round's code to the end; the run before it */

typedef struct {
    Battles battle;
    Commander other;        /* BY_NOBODY: the project the game gives at first */
    int maps;
    int now;                /* games played; the pairs go side by side */
    bool broken[BENCH_SIDES];
    BenchGame at[BENCH_MOST][BENCH_SIDES];
    long long rat_turns;    /* of the game being played */
    Match *match;           /* while it runs */
    BotProgram bot[BENCH_SIDES];
    BotProgram foe, ally;
    bool scripted;          /* runs, not programs: script plays instead of bot */
    RunOther against;
    RunScript script[BENCH_SIDES];
} Bench;

/* How a battle begins at the level of the open save. */
MatchStart battle_start(const Battles *b, uint32_t seed);

/* What there is to compare with, one after another: the first project,
 * the champion, the versions. */
void bench_other_name(Commander c, char *out, size_t size);
Commander bench_next_other(Commander c, int dir);

/* False if a program does not build (see broken) or there is no memory. */
bool bench_start(Bench *b, const Battles *battle, const Worktree *project, Commander other, int maps);

/* The last run of the open save on maps of its size, against its rival.
 * False if there is none, or none to compare with. */
bool bench_start_run(Bench *b, RunOther against, int maps);
void bench_free(Bench *b);
bool bench_step(Bench *b, int turns);  /* true while there is more */

uint32_t bench_seed(const Bench *b, int map);

/* Only of the maps that both have played. */
int bench_pairs(const Bench *b);
BenchSum bench_sum(const Bench *b, BenchSide side);
BenchDuel bench_duel(const Bench *b);

/* The first turn after which the two differ on a map; 0 if none. */
int bench_parting(const Bench *b, int map);

#endif
