#ifndef RATOS_MATCH_H
#define RATOS_MATCH_H

#include "arena/arena.h"
#include "arena/bot.h"

/* One match: the simulation, what each rat reported, and the history the
 * diagnostics read. No screen and no clock: the scene decides when a turn
 * is played. */

#define MATCH_EVENTS 256
#define MATCH_TURNS 64

typedef struct {
    int turn;
    ArenaEvent ev;
} PastEvent;

typedef struct {
    int turn;
    int stored;
    int events;
    int steps;
    unsigned triggers;
} TurnSummary;

typedef struct {
    bool valid;
    int build;
    int turn;
    int stored;
    int steps;
    int refused;
} MatchSummary;

typedef struct {
    Arena arena;
    ArenaLog log;                       /* the last turn */
    BotReport reports[ARENA_MAX_UNITS]; /* the last turn */
    int from_x[ARENA_MAX_UNITS], from_y[ARENA_MAX_UNITS]; /* before the last turn */
    bool by_hand;                       /* the operator drove: it does not count as won */
    uint32_t seed;
    int steps;                          /* RatVM steps, all turns */
    PastEvent events[MATCH_EVENTS];     /* rings: the newest overwrite the oldest */
    int event_count;                    /* total ever added */
    TurnSummary turns[MATCH_TURNS];
    int turn_count;
    MatchSummary previous;              /* the match before this one */
} Match;

/* Starts over. build labels the match being left, kept in previous. */
void match_restart(Match *m, const ArenaScenario *sc, uint32_t seed, int build);

/* Plays one turn with a built program and records it. Returns the
 * STOP_* flags of what happened. Does nothing once the match is over. */
unsigned match_play_turn(Match *m, BotProgram *bot);

/* The same, but unit does what the operator says and the other rats
 * wait. For rehearsing a move before writing the code. */
unsigned match_play_by_hand(Match *m, int unit, Intent intent);

MatchSummary match_summary(const Match *m, int build);

/* The history kept, oldest first: i goes from 0 to the count - 1. */
int match_events_kept(const Match *m);
const PastEvent *match_event(const Match *m, int i);
int match_turns_kept(const Match *m);
const TurnSummary *match_turn(const Match *m, int i);

#endif
