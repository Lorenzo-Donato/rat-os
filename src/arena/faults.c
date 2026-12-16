#include "arena/rules.h"

#include <stdlib.h>

/* What a program's real faults (caught by the RatVM, never real undefined
 * behavior) do to its colony. Fixing the code stops new ones; what is
 * already broken needs a repair. */

enum { MAX_DEBT = 90, SPREAD_EVERY = 25, MAX_CORRUPT = 40, DAMAGE = 3 };

static bool corrupt(Arena *a, int x, int y, ArenaLog *log)
{
    if (!arena_in_bounds(a, x, y) || a->tile[y][x] != TILE_FLOOR || arena_unit_at(a, x, y) >= 0) {
        return false;
    }
    a->tile[y][x] = TILE_CORRUPT;
    a->amount[y][x] = CORRUPT_WORK;
    arena_emit(log, (ArenaEvent){.kind = EV_CORRUPTED, .unit = -1, .other = -1, .x = x, .y = y, .side = SIDE_BUGS});
    return true;
}

/* A write out of bounds lands on a cell beside whoever did it. */
static void corrupt_near(Arena *a, const Unit *u, ArenaLog *log)
{
    int first = (int)(arena_random(a) % DIR_COUNT);
    for (int k = 0; k < DIR_COUNT; k++) {
        int d = (first + k) % DIR_COUNT;
        if (corrupt(a, u->x + dir_dx(d), u->y + dir_dy(d), log)) {
            return;
        }
    }
}

/* Broken memory hits the nearest building, or else the unit. */
static void damage_near(Arena *a, int index, ArenaLog *log)
{
    const Unit *u = &a->units[index];
    Building *best = NULL;
    int near = ARENA_MAX_W + ARENA_MAX_H;
    for (int i = 0; i < a->building_count; i++) {
        Building *b = &a->buildings[i];
        int dist = abs(b->x - u->x) + abs(b->y - u->y);
        if (b->kind != KIND_NONE && b->side == u->side && dist < near) {
            near = dist;
            best = b;
        }
    }
    if (best != NULL) {
        best->hp = best->hp > DAMAGE ? best->hp - DAMAGE : 1;
    } else {
        arena_hurt_unit(a, index, 1, log);
    }
}

static void add_debt(Colony *c, int blocks)
{
    c->debt = c->debt + blocks < MAX_DEBT ? c->debt + blocks : MAX_DEBT;
}

void faults_apply(Arena *a, const TurnInput *in, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->stunned > 0) {
            u->stunned--;
        }
        if (!u->alive || !side_is_colony(u->side)) {
            continue;
        }
        Colony *c = &a->colony[u->side];
        int effect = in->faults[i] > 0 ? in->faults[i] - 1 : in->leaks[i] > 0 ? FAULT_DEBT : FAULT_EFFECTS;
        add_debt(c, in->leaks[i]);
        if (effect == FAULT_EFFECTS) {
            continue;
        }
        c->stats.faults++;
        ArenaEvent ev = unit_event(u, EV_FAULT, in->leaks[i], in->intents[i].line);
        ev.other = effect;
        arena_emit(log, ev);
        if (effect == FAULT_STUN) {
            u->stunned = 1; /* the next turn is lost too */
        } else if (effect == FAULT_CORRUPT) {
            corrupt_near(a, u, log);
        } else if (effect == FAULT_DAMAGE) {
            damage_near(a, i, log);
        }
    }
}

/* Now and then corruption takes one more cell, until someone cleans it. */
void faults_spread(Arena *a, ArenaLog *log)
{
    if (a->turn % SPREAD_EVERY != 0) {
        return;
    }
    int total = 0;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            total += a->tile[y][x] == TILE_CORRUPT;
        }
    }
    if (total == 0 || total >= MAX_CORRUPT) {
        return;
    }
    int chosen = (int)(arena_random(a) % (uint32_t)total);
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            if (a->tile[y][x] == TILE_CORRUPT && chosen-- == 0) {
                for (int d = 0; d < DIR_COUNT; d++) {
                    if (corrupt(a, x + dir_dx(d), y + dir_dy(d), log)) {
                        return;
                    }
                }
                return;
            }
        }
    }
}
