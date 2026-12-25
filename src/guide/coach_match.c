/* The small steps of a field, told with where the rat is now. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/rules.h"
#include "core/text.h"
#include "guide/coach_parts.h"

typedef struct {
    int x, y;
} Place;

#define NOWHERE ((Place){-1, -1})

static int distance(const Unit *u, Place p)
{
    return abs(p.x - u->x) + abs(p.y - u->y);
}

/* The rat closest to scoring: the one that carries the most. */
static const Unit *leader(const Arena *a)
{
    const Unit *best = NULL;
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && u->side == SIDE_COLONY && (best == NULL || u->cargo > best->cargo)) {
            best = u;
        }
    }
    return best;
}

/* Only what the colony has seen: the player's program knows no more. */
static Place nearest_crumbs(const Arena *a, const Unit *u)
{
    Place best = NOWHERE;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            const Place here = {x, y};
            if (a->colony[SIDE_COLONY].seen[y][x] == TILE_CRUMBS && (best.x < 0 || distance(u, here) < distance(u, best))) {
                best = here;
            }
        }
    }
    return best;
}

static Place seen_mark(const Arena *a)
{
    return a->colony[SIDE_COLONY].seen[a->target_y][a->target_x] != TILE_UNKNOWN ? (Place){a->target_x, a->target_y} : NOWHERE;
}

static Place nearest_bug(const Arena *a, const Unit *u)
{
    Place best = NOWHERE;
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *bug = &a->units[i];
        const Place here = {bug->x, bug->y};
        if (bug->alive && bug->side == SIDE_BUGS && a->colony[SIDE_COLONY].visible[bug->y][bug->x] &&
            (best.x < 0 || distance(u, here) < distance(u, best))) {
            best = here;
        }
    }
    return best;
}

/* "3 east and 1 south": what is left on each axis. */
static void tell_way(const Unit *u, Place p, char *out, size_t size)
{
    char part[40];
    const int dx = p.x - u->x, dy = p.y - u->y;
    out[0] = 0;
    if (dx != 0) {
        snprintf(part, sizeof part, tr(dx > 0 ? S_NW_EAST : S_NW_WEST), abs(dx));
        text_append(out, size, part);
    }
    if (dy != 0) {
        snprintf(part, sizeof part, tr(dy > 0 ? S_NW_SOUTH : S_NW_NORTH), abs(dy));
        text_append(out, size, dx != 0 ? tr(S_NW_AND) : "");
        text_append(out, size, part);
    }
    if (dx == 0 && dy == 0) {
        text_append(out, size, tr(S_NW_HERE));
    }
}

static void add_place(const Unit *u, Place p, StrId format, StrId none, char *out, size_t size)
{
    char way[100], line[200];
    if (p.x < 0) {
        text_append(out, size, tr(none));
        return;
    }
    tell_way(u, p, way, sizeof way);
    snprintf(line, sizeof line, tr(format), p.x, p.y, way);
    text_append(out, size, line);
}

/* Where the rat is, and where it has to go next. */
static void tell_rat(const Arena *a, char *out, size_t size)
{
    const Unit *u = leader(a);
    const Colony *home = &a->colony[SIDE_COLONY];
    char line[60];
    out[0] = 0;
    if (u == NULL) {
        return;
    }
    snprintf(out, size, tr(S_NW_RAT), u->id, u->x, u->y, u->cargo, u->cargo_max);
    if (a->goal_kind == GOAL_REACH) {
        add_place(u, seen_mark(a), S_NW_TO_MARK, S_NW_NO_MARK, out, size);
    } else if (a->goal_kind == GOAL_DEFEAT) {
        add_place(u, nearest_bug(a, u), S_NW_TO_BUG, S_NW_NO_BUG, out, size);
    } else if (u->cargo_max > 0 && u->cargo >= u->cargo_max) {
        add_place(u, (Place){home->nest_x, home->nest_y}, S_NW_TO_NEST, S_NW_TO_NEST, out, size);
    } else if (a->goal_kind == GOAL_STORE || a->goal_kind == GOAL_RECOVER) {
        add_place(u, nearest_crumbs(a, u), S_NW_TO_CRUMBS, S_NW_NO_CRUMBS, out, size);
    }
    if (a->goal_kind == GOAL_RECOVER) {
        snprintf(line, sizeof line, tr(S_NW_BREATH), u->breath);
        text_append(out, size, line);
    }
}

/* What the colony lost its turns on, after a defeat. */
static void tell_defeat(const MatchCase *c, CoachTask *t)
{
    static WasteRow rows[WASTE_SITES];
    const Arena *a = &c->match->arena;
    char line[160];
    snprintf(t->seen, sizeof t->seen, tr(S_NW_LOST), a->turn, arena_progress(a), a->goal);
    if (c->waste == NULL || waste_rows(c->waste, 1, c->waste->last, rows) == 0) {
        return;
    }
    const WasteSite *site = &c->waste->sites[rows[0].site];
    snprintf(line, sizeof line, tr(S_NW_LOST_WASTE), waste_name(site->cause), rows[0].count);
    text_append(t->seen, sizeof t->seen, line);
    if (t->where[0] == 0 && site->path[0] != 0 && c->files != NULL) {
        coach_where(t, site->path, site->line, wt_read(c->files, site->path));
    }
}

void coach_match_seen(const MatchCase *c, CoachTask *t)
{
    const Arena *a = &c->match->arena;
    if (t == NULL || t->done) {
        return;
    }
    if (a->outcome != OUTCOME_RUNNING) {
        tell_defeat(c, t);
        return;
    }
    tell_rat(a, t->seen, sizeof t->seen);
}

void coach_match_unplayed(const Arena *a, CoachTask *t)
{
    if (t != NULL && !t->done && a->turn == 0) {
        text_append(t->seen, sizeof t->seen, " ");
        text_append(t->seen, sizeof t->seen, tr(S_NW_STILL));
    }
}

void coach_battle_score(const Arena *a, char *out, size_t size)
{
    char line[80];
    const Colony *home = &a->colony[SIDE_COLONY];
    const int lead = arena_score(a, SIDE_COLONY) - arena_score(a, SIDE_RIVAL);
    snprintf(out, size, tr(S_NW_COLONY), arena_population(a, SIDE_COLONY), home->stored, a->turn, a->max_turns);
    if (lead == 0) {
        snprintf(line, sizeof line, "%s", tr(S_NW_LEVEL));
    } else {
        snprintf(line, sizeof line, tr(lead > 0 ? S_NW_AHEAD : S_NW_BEHIND), abs(lead));
    }
    text_append(out, size, line);
}

void coach_battle_seen(const Arena *a, CoachTask *t)
{
    if (t == NULL || t->done) {
        return;
    }
    coach_battle_score(a, t->seen, sizeof t->seen);
    coach_reason(t, S_NW_BATTLE_WHY, S_NW_BATTLE_CHECK);
    snprintf(t->check, sizeof t->check, tr(S_NW_BATTLE_CHECK), a->max_turns);
}
