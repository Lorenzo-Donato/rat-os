#ifndef RATOS_TRAPS_PARTS_H
#define RATOS_TRAPS_PARTS_H

#include <stdbool.h>
#include <stdint.h>

#include "arena/arena.h"
#include "arena/rules.h"

/* What the files of the traps share. */

/* What lies hidden on the floor. The map sets some in mirrored pairs
 * from the start, in corridors far from both nests, and more when a
 * round turns; a colony sets its own with scrap. A rat finds one by
 * standing beside it (a scout from two cells away, one more with a lamp)
 * or by stepping on it. A trap of the map catches anybody; a colony's
 * never catch its own rats, and its colony always knows where it is.
 *
 * What each does: SPIKE hurts, GLUE holds, THIEF takes the load (to the
 * colony that set it, if one did), STEAM heats the head, NOISE blinds and
 * deafens for a while, ROT spoils the cells around it, which come back by
 * themselves later. Each goes off twice, then it is spent.
 *
 * route() does not go around them: weighing a path is for the program. */

enum {
    USES = 2,
    SPIKE_DAMAGE = 2,
    GLUE_TURNS = 4,
    STEAM_HEAT = 60,
    NOISE_TURNS = 10,
    ROT_TURNS = 12,
    ROT_WORK = 2,          /* what it takes to clean one of its cells sooner */
    SLIPS = 3,             /* one in so many tries at disarming goes wrong... */
    TRIES = 600,
    THE_MAPS = ARENA_MAX_TRAPS / 2,
};

uint32_t trap_draw(Arena *a);
bool trap_ours(const Trap *t, Side side);
bool trap_lay(Arena *a, TrapKind kind, int x, int y, int owner);
bool trap_free_cell(const Arena *a, int x, int y);
void trap_tell(ArenaLog *log, EventKind kind, const Unit *u, const Trap *t, int value, int line);
void trap_tell_seen(ArenaLog *log, const Trap *t, Side side);
int trap_strike(Arena *a, Trap *t, int index, int fx, int fy, ArenaLog *log);

#endif
