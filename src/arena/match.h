#ifndef RATOS_MATCH_H
#define RATOS_MATCH_H

#include "arena/arena.h"
#include "arena/bot.h"

/* One match: the simulation, what each rat reported, and the history the
 * diagnostics read. No screen and no clock: the scene decides when a turn
 * is played. */

#define MATCH_EVENTS 1024
#define MATCH_TURNS 64
#define MATCH_MAX_TURNS 500   /* kept for the replay */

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

/* How a match begins: a field's scenario, or a battle's setup. */
typedef struct {
    const ArenaScenario *scenario;  /* NULL in a battle */
    BattleSetup setup;
    uint32_t seed;
    RivalSlips slips;               /* none: the rival never errs */
    int rival;                      /* in a run, whose habits it has: see run_rival.c */
    int ally;                       /* in a run, the same of who shares the colony, plus 1; 0: nobody */
} MatchStart;

typedef struct {
    bool valid;
    int build;
    int turn;
    int stored;
    int steps;
    int refused;
    int score;
    ColonyStats stats;
} MatchSummary;

typedef struct {
    /* Last observation at each turn. Reconstructed by replay, outside the save ABI. */
    struct HiveObservation {
        int turn, level, biomass;
        unsigned genes;
    } hives[MATCH_MAX_TURNS + 1][ARENA_MAX_SPAWNS];
    Arena arena;
    ArenaLog log;                       /* the last turn */
    ArenaLog before;                    /* and the one before it */
    BotReport reports[ARENA_MAX_UNITS]; /* the last turn */
    BotReport minds[COLONIES];          /* on_colony_turn of each side */
    MatchStart start;
    TurnInput inputs[MATCH_MAX_TURNS];  /* what decided each turn: the replay */
    int from_x[ARENA_MAX_UNITS], from_y[ARENA_MAX_UNITS]; /* before the last turn */
    int rival_back;                     /* its program does not run before this turn */
    bool by_hand;                       /* the operator drove: it does not count as won */
    int steps;                          /* RatVM steps, all turns */
    PastEvent events[MATCH_EVENTS];     /* rings: the newest overwrite the oldest */
    int event_count;                    /* total ever added */
    TurnSummary turns[MATCH_TURNS];
    int turn_count;
    MatchSummary previous;              /* the match before this one */
} Match;

/* Starts over. build labels the match being left, kept in previous. */
void match_restart(Match *m, const MatchStart *start, int build);

/* The built programs of a match. */
typedef struct {
    BotProgram *colony;
    BotProgram *ally;    /* shares the colony with the player's, or NULL */
    BotProgram *rival;   /* NULL in a field */
} Programs;

/* Plays one turn and records it. Returns the STOP_* flags of what happened.
 * Does nothing once the match is over. */
unsigned match_play_turn(Match *m, const Programs *p);

/* Between rounds of a run: the player's card (run_pick), and the rival's
 * with it. Nothing is played until then: a turn asked for before that
 * takes the bytes. False if there is no such card. */
bool match_pick(Match *m, int card);
void match_forget_picks(Match *m, int turn); /* from that turn on */

/* The state after a turn, 0 being the start, played again from what was
 * recorded. The programs do not run. */
void match_state_at(const Match *m, int turn, Arena *out);

/* The same, telling each turn as it goes by. each may be NULL. */
typedef void (*MatchWalkFn)(void *ctx, const Arena *a, const TurnInput *in, const ArenaLog *log);
void match_walk(const Match *m, int turn, Arena *out, MatchWalkFn each, void *ctx);

/* The next turn as m->inputs has it, into the history like any other. */
void match_replay_turn(Match *m);

/* Takes what happened after a turn out of the history. */
void match_forget_after(Match *m, int turn);

/* Where everyone is now becomes where they were before the last turn. */
void match_remember_positions(Match *m);

/* The same as a turn, but unit does what the operator says and the other rats
 * wait. For rehearsing a move before writing the code. */
unsigned match_play_by_hand(Match *m, int unit, Intent intent);

/* The steps a unit's program took in the last turn. They are kept with the
 * inputs, so a match taken up from a save has them, and no reports. */
int match_steps(const Match *m, int unit);

MatchSummary match_summary(const Match *m, int build);

/* The history kept, oldest first: i goes from 0 to the count - 1. */
int match_events_kept(const Match *m);
const PastEvent *match_event(const Match *m, int i);
int match_turns_kept(const Match *m);
const TurnSummary *match_turn(const Match *m, int i);

#endif
