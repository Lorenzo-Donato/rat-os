#ifndef RATOS_REWIND_H
#define RATOS_REWIND_H

#include "arena/match.h"

/* Going back in a match that was run by code. Now and then the whole
 * state is kept, with the code that was running; any turn is then played
 * again from the nearest state, and comes out the same: the rats' lines,
 * variables and memory are there to be read, as they were. */

typedef struct Checkpoint Checkpoint;

/* The player's code from a turn on, until it was built again. */
typedef struct {
    int turn;
    Worktree code;
    uint64_t revision;
} Take;

typedef struct {
    Checkpoint **at;
    int count;
    int room;
    Take *takes;
    int take_count;
    int take_room;
    BotProgram bot;         /* the take that the turn being seen ran with */
    int running;            /* its index; -1: none is built */
    Intent foe_last[ARENA_MAX_UNITS], ally_last[ARENA_MAX_UNITS]; /* of the real match */
} Rewind;

void rewind_init(Rewind *r);
void rewind_free(Rewind *r);

/* Before a turn is played: keeps what going back to it will need. */
void rewind_note(Rewind *r, const Match *m, const Programs *p);

/* Looking back begins and ends: the programs of the others go on, later,
 * from where they were. */
void rewind_enter(Rewind *r, const Programs *p);
void rewind_leave(Rewind *r, const Programs *p);

/* Puts m as it was when turn ended (0: the start), from what is kept of
 * the real match. p says who else plays; its colony program is not used. */
void rewind_to(Rewind *r, const Match *real, int turn, const Programs *p, Match *m);

/* The program that ran in a turn, built if it is not the one at hand; NULL
 * if it is not known or does not build. */
BotProgram *rewind_program(Rewind *r, int turn);

/* The code of every take as text, for a match left in the middle: bytes
 * needed without the NUL, like snprintf. Loading forgets what there was;
 * false, with nothing kept, if the text is not whole. */
size_t rewind_save(const Rewind *r, char *out, size_t size);
bool rewind_load(Rewind *r, const char *text);

/* Plays a match just loaded again, in scratch, with the programs of the
 * time: what they thought in the last turn goes into m, and any turn may
 * be looked back at. each, if not NULL, sees every turn. False, with m as
 * it was and nothing kept, if it did not come out the same. */
typedef void (*RewindTurnFn)(void *ctx, const Match *m);
bool rewind_relive(Rewind *r, Match *m, const Programs *p, Match *scratch, RewindTurnFn each, void *ctx);

/* The match goes on from turn, with other code: forgets what came after. */
void rewind_cut(Rewind *r, int turn);

#endif
