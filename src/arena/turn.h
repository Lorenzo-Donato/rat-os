#ifndef RATOS_TURN_H
#define RATOS_TURN_H

#include <stdbool.h>

#include "arena/arena.h"
#include "arena/rules.h"

/* The steps of a turn, in the order arena_resolve_turn takes them. */

Matter material_in(int tile);
void turn_emit(ArenaLog *log, EventKind kind, const Unit *u, int other, int x, int y, int value, int line);
void turn_emit_world(ArenaLog *log, EventKind kind, int other, int x, int y, int value);
void turn_moves(Arena *a, const Intent *acts, ArenaLog *log);
void turn_gathering(Arena *a, Intent *acts, ArenaLog *log);
void turn_bites(Arena *a, Intent *acts, bool *gnaw, ArenaLog *log);
void turn_nest(Arena *a, const Intent *acts, const bool *gnaw, ArenaLog *log);

#endif
