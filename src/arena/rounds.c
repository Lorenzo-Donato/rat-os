#include "arena/rules.h"

#include <stdlib.h>
#include <string.h>

/* A battle in rounds. When one turns, the map changes by itself, and the
 * code written for the last round may not fit this one. Whatever happens
 * happens to a cell and to its mirror, so neither side is favoured. */

enum {
    CHANGE_TRIES = 400,
    SPROUT_AMOUNT = 6,
    FEAST_AMOUNT = 9,
};

/* Turns in a round, for each pace and size. */
static int length_of(Pace pace, int size)
{
    static const int turns[PACE_COUNT][3] = {{0, 0, 0}, {40, 75, 100}, {25, 40, 60}, {12, 20, 30}};
    return turns[pace < PACE_COUNT ? pace : PACE_STILL][size <= 12 ? 0 : size <= 32 ? 1 : 2];
}

static RoundKind draw_next(Arena *a)
{
    RoundKind k;
    do {
        k = (RoundKind)(1 + (arena_random(a) >> 12) % (ROUND_KINDS - 1));
    } while (k == a->now || k == a->next);
    return k;
}

void rounds_begin(Arena *a, Pace pace)
{
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            a->crumbs += a->tile[y][x] == TILE_CRUMBS;
        }
    }
    a->round_every = length_of(pace, a->w);
    a->now = ROUND_CALM;
    if (a->round_every > 0) {
        a->next = draw_next(a);
    }
}

int arena_forecast(const Arena *a, Side side)
{
    bool told = a->forecast[side] || arena_count(a, side, BUILD_RADAR) > 0;
    return a->round_every > 0 && told ? (int)a->next : -1;
}

RoundKind arena_told(const Arena *a, Side side)
{
    bool late = a->round > 0 && a->turn % a->round_every < a->colony[side].reaction;
    return late ? a->before : a->now;
}

int arena_round_left(const Arena *a)
{
    return a->round_every > 0 ? a->round_every - a->turn % a->round_every : 0;
}

/* --- changing cells in pairs ------------------------------------------------------ */

static bool near_nest(const Arena *a, int x, int y)
{
    for (int c = 0; c < COLONIES; c++) {
        if (abs(a->colony[c].nest_x - x) + abs(a->colony[c].nest_y - y) < 3) {
            return true;
        }
    }
    return false;
}

/* Both cells of a pair are inside the map, hold this tile and nobody, and
 * leave the nests alone. */
static bool pair_is(const Arena *a, int x, int y, Tile t)
{
    int mx = a->w - 1 - x;
    int my = a->h - 1 - y;
    bool inside = x > 0 && y > 0 && x < a->w - 1 && y < a->h - 1;
    return inside && a->tile[y][x] == t && a->tile[my][mx] == t && arena_unit_at(a, x, y) < 0 &&
           arena_unit_at(a, mx, my) < 0 && arena_find_at(a, x, y) < 0 && arena_find_at(a, mx, my) < 0 && !near_nest(a, x, y) && !near_nest(a, mx, my) && !task_marked(a, x, y);
}

static void set_pair(Arena *a, int x, int y, Tile t, int amount)
{
    int mx = a->w - 1 - x;
    int my = a->h - 1 - y;
    a->tile[y][x] = a->tile[my][mx] = (int8_t)t;
    a->amount[y][x] = a->amount[my][mx] = (uint8_t)amount;
}

/* Puts something solid on a pair of cells, unless it cuts the map. */
static bool fill_pair(Arena *a, int x, int y, Tile t, int amount)
{
    static bool reached[ARENA_MAX_H][ARENA_MAX_W];
    if (!pair_is(a, x, y, TILE_FLOOR)) {
        return false;
    }
    int before = arena_flood(a, reached);
    if (!reached[y][x]) {
        return false;
    }
    int lost = x == a->w - 1 - x && y == a->h - 1 - y ? 1 : 2;
    set_pair(a, x, y, t, amount);
    if (arena_flood(a, reached) == before - lost) {
        return true;
    }
    set_pair(a, x, y, TILE_FLOOR, 0);
    return false;
}

static void random_cell(Arena *a, int *x, int *y)
{
    *x = 1 + (int)(arena_random(a) % (uint32_t)(a->w - 2));
    *y = 1 + (int)(arena_random(a) % (uint32_t)(a->h - 2));
}

/* Tries random pairs until enough of them took. */
static void fill_some(Arena *a, int pairs, Tile t, int amount)
{
    for (int tries = 0; tries < CHANGE_TRIES && pairs > 0; tries++) {
        int x;
        int y;
        random_cell(a, &x, &y);
        pairs -= fill_pair(a, x, y, t, amount);
    }
}

/* Floor somebody can stand on: opening into a sealed pocket helps nobody. */
static bool beside_floor(const Arena *a, bool reached[ARENA_MAX_H][ARENA_MAX_W], int x, int y)
{
    for (int d = 0; d < DIR_COUNT; d++) {
        if (a->tile[y + dir_dy(d)][x + dir_dx(d)] == TILE_FLOOR && reached[y + dir_dy(d)][x + dir_dx(d)]) {
            return true;
        }
    }
    return false;
}

static void open_some(Arena *a, int pairs)
{
    static bool reached[ARENA_MAX_H][ARENA_MAX_W];
    arena_flood(a, reached);
    for (int tries = 0; tries < CHANGE_TRIES && pairs > 0; tries++) {
        int x;
        int y;
        random_cell(a, &x, &y);
        if (pair_is(a, x, y, TILE_WALL) && beside_floor(a, reached, x, y)) {
            set_pair(a, x, y, TILE_FLOOR, 0);
            pairs--;
        }
    }
}

static void release_bugs(Arena *a, int pairs, ArenaLog *log)
{
    for (int tries = 0; tries < CHANGE_TRIES && pairs > 0; tries++) {
        int x;
        int y;
        random_cell(a, &x, &y);
        int far = a->w / 3;
        bool away = abs(x - a->colony[SIDE_COLONY].nest_x) + abs(y - a->colony[SIDE_COLONY].nest_y) > far &&
                    abs(x - a->colony[SIDE_RIVAL].nest_x) + abs(y - a->colony[SIDE_RIVAL].nest_y) > far;
        if (!away || !pair_is(a, x, y, TILE_FLOOR)) {
            continue;
        }
        for (int k = 0; k < 2; k++) {
            int slot = arena_add_unit(a, SIDE_BUGS, KIND_NONE, k == 0 ? x : a->w - 1 - x, k == 0 ? y : a->h - 1 - y);
            if (slot >= 0) {
                arena_emit(log, unit_event(&a->units[slot], EV_SPAWNED, 0, 0));
            }
        }
        pairs--;
    }
}

/* --- the turn of a round ------------------------------------------------------------ */

static void happen(Arena *a, ArenaLog *log)
{
    const int scale = a->w <= 12 ? 1 : a->w <= 32 ? 3 : 6;
    /* whatever the round brings, a few walls are not where they were */
    open_some(a, scale);
    fill_some(a, scale, TILE_WALL, 0);
    switch (a->now) {
    case ROUND_CAVE_IN: fill_some(a, 2 * scale, TILE_WALL, 0); break;
    case ROUND_OPENING: open_some(a, 3 * scale); break;
    case ROUND_FEAST: fill_some(a, scale + 1, TILE_CRUMBS, FEAST_AMOUNT); break;
    case ROUND_SWARM: release_bugs(a, a->w <= 12 ? 1 : scale, log); break;
    case ROUND_SALE: a->on_sale = (Kind)(BUILD_STORE + (arena_random(a) >> 12) % (BUILD_MONUMENT - BUILD_STORE)); break;
    default: break; /* the others are rules, not cells: see who asks for a->now */
    }
}

static int deposits(const Arena *a)
{
    int n = 0;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            n += a->tile[y][x] == TILE_CRUMBS;
        }
    }
    return n;
}

void rounds_advance(Arena *a, ArenaLog *log)
{
    if (a->round_every == 0) {
        return;
    }
    /* between rounds, crumbs fall now and then where there were none */
    if (a->turn % (a->round_every / 4 + 1) == 0 && deposits(a) < a->crumbs) {
        fill_some(a, 1, TILE_CRUMBS, SPROUT_AMOUNT);
    }
    if (a->turn % a->round_every != 0) {
        return;
    }
    a->round++;
    a->before = a->now;
    a->now = a->next;
    a->next = a->run ? ROUND_CALM : draw_next(a);
    a->on_sale = KIND_NONE;
    arena_emit(log, (ArenaEvent){.kind = EV_ROUND, .unit = -1, .other = -1, .x = -1, .y = -1, .value = (int)a->now, .side = SIDE_BUGS});
    a->task.marks = a->run ? 0 : a->task.marks; /* the old ones are nobody's way any more */
    happen(a, log);
    if (a->run) {
        run_round(a);
    }
    gear_round(a);
    traps_round(a);
}
