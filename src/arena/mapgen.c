#include "arena/rules.h"

#include <stdlib.h>
#include <string.h>

/* Maps from a seed. One half is drawn and the other is the same turned
 * around, so neither colony starts better off. A map where something
 * cannot be reached is thrown away and drawn again. */

typedef struct {
    int deposits;      /* for each side, besides the two by the nest */
    int amount;
    int turns;
    int caves;         /* where bugs come out, in pairs */
    int bugs;
    int groves, heaps; /* for each side */
} Scale;

static Scale scale_of(int size)
{
    return size <= 12   ? (Scale){2, 8, 150, 0, 0, 2, 1}
           : size <= 32 ? (Scale){8, 14, 300, 1, 4, 5, 3}
                        : (Scale){20, 24, 500, 2, 8, 12, 7};
}

static int below(Arena *a, int n)
{
    return (int)(arena_random(a) % (uint32_t)n);
}

static void put(Arena *a, int x, int y, Tile t, int amount)
{
    int mx = a->w - 1 - x;
    int my = a->h - 1 - y;
    a->tile[y][x] = a->tile[my][mx] = (int8_t)t;
    a->amount[y][x] = a->amount[my][mx] = (uint8_t)amount;
}

static bool inside(const Arena *a, int x, int y)
{
    return x > 0 && y > 0 && x < a->w - 1 && y < a->h - 1;
}

static void fill(Arena *a, Tile t)
{
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            a->tile[y][x] = (int8_t)(inside(a, x, y) ? t : TILE_WALL);
            a->amount[y][x] = 0;
        }
    }
}

/* Short walls here and there. */
static void draw_plain(Arena *a)
{
    for (int n = a->w * a->h / 48; n > 0; n--) {
        int x = 1 + below(a, a->w - 2);
        int y = 1 + below(a, a->h - 2);
        int d = below(a, DIR_COUNT);
        for (int k = 2 + below(a, 3); k > 0 && inside(a, x, y); k--) {
            put(a, x, y, TILE_WALL, 0);
            x += dir_dx(d);
            y += dir_dy(d);
        }
    }
}

static int walls_around(const Arena *a, int x, int y)
{
    int n = 0;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            n += a->tile[y + dy][x + dx] == TILE_WALL;
        }
    }
    return n;
}

/* Noise, smoothed until it looks dug. */
static void draw_caves(Arena *a)
{
    for (int y = 1; y < a->h - 1; y++) {
        for (int x = 1; x < a->w - 1; x++) {
            if (below(a, 100) < 23) { /* twice a cell, by the mirror: about 40% */
                put(a, x, y, TILE_WALL, 0);
            }
        }
    }
    for (int pass = 0; pass < 3; pass++) {
        int8_t next[ARENA_MAX_H][ARENA_MAX_W];
        memcpy(next, a->tile, sizeof next);
        for (int y = 1; y < a->h - 1; y++) {
            for (int x = 1; x < a->w - 1; x++) {
                next[y][x] = walls_around(a, x, y) >= 5 ? TILE_WALL : TILE_FLOOR;
            }
        }
        memcpy(a->tile, next, sizeof next);
    }
}

/* Rooms: long walls with doors. */
static void draw_ruins(Arena *a)
{
    int room = a->w <= 12 ? 5 : 8;
    for (int line = room; line < a->w - 2; line += room) {
        for (int k = 1; k < a->h - 1; k++) {
            put(a, line, k, TILE_WALL, 0);
            put(a, k, line, TILE_WALL, 0);
        }
    }
    for (int line = room; line < a->w - 2; line += room) {
        for (int from = 1; from < a->h - 1; from += room) {
            for (int door = 0; door < 2; door++) {
                int k = from + below(a, room - 1);
                if (k < a->h - 1) {
                    put(a, line, k, TILE_FLOOR, 0);
                    put(a, k, line, TILE_FLOOR, 0);
                }
            }
        }
    }
}

int arena_flood(const Arena *a, bool reached[ARENA_MAX_H][ARENA_MAX_W])
{
    static int16_t queue[ARENA_MAX_W * ARENA_MAX_H];
    int head = 0;
    int tail = 0;
    memset(reached, 0, sizeof(bool) * ARENA_MAX_H * ARENA_MAX_W);
    const Colony *c = &a->colony[SIDE_COLONY];
    reached[c->nest_y][c->nest_x] = true;
    queue[tail++] = (int16_t)(c->nest_y * a->w + c->nest_x);
    while (head < tail) {
        int x = queue[head] % a->w;
        int y = queue[head++] / a->w;
        for (int d = 0; d < DIR_COUNT; d++) {
            int nx = x + dir_dx(d);
            int ny = y + dir_dy(d);
            if (!reached[ny][nx] && a->tile[ny][nx] != TILE_WALL) {
                reached[ny][nx] = true;
                if (a->tile[ny][nx] == TILE_FLOOR) {
                    queue[tail++] = (int16_t)(ny * a->w + nx);
                }
            }
        }
    }
    return tail;
}

static void place_nests(Arena *a)
{
    int at = a->w <= 12 ? 2 : a->w <= 32 ? 5 : 8;
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            if (inside(a, at + dx, at + dy)) {
                put(a, at + dx, at + dy, TILE_FLOOR, 0);
            }
        }
    }
    put(a, at, at, TILE_NEST, 0);
    a->colony[SIDE_COLONY].nest_x = a->colony[SIDE_COLONY].nest_y = at;
    a->colony[SIDE_RIVAL].nest_x = a->colony[SIDE_RIVAL].nest_y = a->w - 1 - at;
}

/* A winding way from the nest to the middle, and so, turned around, from
 * one nest to the other. */
static void dig_way(Arena *a)
{
    int x = a->colony[SIDE_COLONY].nest_x + 1;
    int y = x;
    while (x < a->w / 2 || y < a->h / 2) {
        bool across = y >= a->h / 2 || (x < a->w / 2 && below(a, 2) == 0);
        x += across;
        y += !across;
        if (a->tile[y][x] == TILE_WALL) {
            put(a, x, y, TILE_FLOOR, 0);
        }
    }
    put(a, a->w / 2 - 1, a->h / 2, TILE_FLOOR, 0); /* the two halves meet */
}

/* What nobody can reach becomes rock. */
static void close_pockets(Arena *a)
{
    static bool reached[ARENA_MAX_H][ARENA_MAX_W];
    arena_flood(a, reached);
    for (int y = 1; y < a->h - 1; y++) {
        for (int x = 1; x < a->w - 1; x++) {
            if (a->tile[y][x] == TILE_FLOOR && !reached[y][x]) {
                a->tile[y][x] = TILE_WALL;
            }
        }
    }
}

/* One half of the map, by the diagonal between the nests. */
static bool own_half(const Arena *a, int x, int y)
{
    return x + y < a->w - 1;
}

static void place_deposits(Arena *a, Scale s)
{
    int nest = a->colony[SIDE_COLONY].nest_x;
    int by_nest = 0;
    int far = 0;
    for (int tries = 0; tries < 4000 && (by_nest < 2 || far < s.deposits); tries++) {
        int x = 1 + below(a, a->w - 2);
        int y = 1 + below(a, a->h - 2);
        int dist = abs(x - nest) + abs(y - nest);
        if (!own_half(a, x, y) || a->tile[y][x] != TILE_FLOOR || dist < 3) {
            continue;
        }
        if (dist <= 5 && by_nest < 2) {
            put(a, x, y, TILE_CRUMBS, s.amount);
            by_nest++;
        } else if (dist > 5 && far < s.deposits) {
            put(a, x, y, TILE_CRUMBS, s.amount * 3 / 2);
            far++;
        }
    }
}

/* Wood and scrap: one of each near the nest, the others anywhere on the
 * side. Open fields have more trees, ruins more scrap; caves and ruins
 * already have more walls to dig. */
static void place_materials(Arena *a, Tile t, int count)
{
    const int nest = a->colony[SIDE_COLONY].nest_x;
    int placed = 0;
    for (int tries = 0; tries < 3000 && placed < count; tries++) {
        int x = 1 + below(a, a->w - 2);
        int y = 1 + below(a, a->h - 2);
        int dist = abs(x - nest) + abs(y - nest);
        bool right = placed == 0 ? dist >= 3 && dist <= 7 : dist > 5;
        if (right && own_half(a, x, y) && a->tile[y][x] == TILE_FLOOR) {
            put(a, x, y, t, t == TILE_GROVE ? 8 : 6);
            placed++;
        }
    }
}

static void place_caves(Arena *a, Scale s)
{
    a->spawn_count = 0;
    for (int tries = 0; tries < 2000 && a->spawn_count < s.caves * 2; tries++) {
        int x = 1 + below(a, a->w - 2);
        int y = 1 + below(a, a->h - 2);
        int nest = a->colony[SIDE_COLONY].nest_x;
        if (own_half(a, x, y) && a->tile[y][x] == TILE_FLOOR && abs(x - nest) + abs(y - nest) > a->w / 2) {
            for (int k = 0; k < 2; k++) {
                a->spawn_x[a->spawn_count] = k == 0 ? x : a->w - 1 - x;
                a->spawn_y[a->spawn_count] = k == 0 ? y : a->h - 1 - y;
                a->spawn_count++;
            }
        }
    }
}

/* Every deposit, cave and nest can be walked to, and there is room. */
static bool playable(const Arena *a, Scale s)
{
    static bool reached[ARENA_MAX_H][ARENA_MAX_W];
    if (arena_flood(a, reached) < a->w * a->h * 2 / 5) {
        return false;
    }
    int deposits = 0;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            int t = a->tile[y][x];
            if ((t == TILE_CRUMBS || t == TILE_NEST || t == TILE_GROVE || t == TILE_HEAP) && !reached[y][x]) {
                return false;
            }
            deposits += a->tile[y][x] == TILE_CRUMBS;
        }
    }
    for (int i = 0; i < a->spawn_count; i++) {
        if (!reached[a->spawn_y[i]][a->spawn_x[i]]) {
            return false;
        }
    }
    return deposits >= 2 * (2 + s.deposits) && a->spawn_count == s.caves * 2;
}

static void place_rats(Arena *a)
{
    static const int dx[] = {1, 0, 1};
    static const int dy[] = {0, 1, 1};
    for (int i = 0; i < 3; i++) {
        for (int c = 0; c < COLONIES; c++) {
            int way = c == SIDE_COLONY ? 1 : -1;
            arena_add_unit(a, (Side)c, UNIT_WORKER, a->colony[c].nest_x + way * dx[i], a->colony[c].nest_y + way * dy[i]);
        }
    }
}

void arena_generate(Arena *a, const BattleSetup *setup, uint32_t seed)
{
    static void (*const draw[TERRAIN_COUNT])(Arena *) = {draw_plain, draw_caves, draw_ruins};
    memset(a, 0, sizeof *a);
    a->w = a->h = setup->size <= 12 ? 12 : setup->size <= 32 ? 32 : 64;
    a->seed = seed;
    a->rng = seed != 0 ? seed : 0x9E3779B9u;
    a->next_id = 1;
    a->target_x = a->target_y = -1;
    a->goal_kind = GOAL_RIVAL;
    a->faults = setup->faults;
    a->field.enabled = setup->legacy || setup->run ? 0 : setup->classic ? setup->classic : 5;
    Scale s = scale_of(a->w);
    a->max_turns = s.turns;
    a->bug_first_turn = s.caves > 0 ? 60 : 0;
    a->bug_every = 15;
    a->bug_max = s.bugs;
    for (int tries = 0; tries < 60; tries++) {
        fill(a, TILE_FLOOR);
        if (tries < 50) { /* an open field always works */
            draw[setup->terrain % TERRAIN_COUNT](a);
        }
        place_nests(a);
        dig_way(a);
        close_pockets(a);
        place_deposits(a, s);
        place_materials(a, TILE_GROVE, s.groves + (setup->terrain == TERRAIN_PLAIN ? s.groves / 2 : 0));
        place_materials(a, TILE_HEAP, s.heaps * (setup->terrain == TERRAIN_RUINS ? 2 : 1));
        place_caves(a, s);
        if (playable(a, s)) {
            break;
        }
    }
    for (int c = 0; c < COLONIES; c++) {
        memset(a->colony[c].seen, TILE_UNKNOWN, sizeof a->colony[c].seen);
        a->colony[c].playing = true;
        a->colony[c].nest_hp = NEST_HP;
        a->colony[c].stored = 12 + setup->start[c].bytes;
        for (int g = 0; g < GOODS; g++) {
            static const int first[GOODS] = {8, 5, 4};
            a->colony[c].goods[g] = first[g];
        }
        a->forecast[c] = setup->start[c].forecast;
        for (int t = 0; t < TECH_COUNT; t++) {
            a->colony[c].tech[t] = (setup->start[c].techs >> t & 1u) != 0;
        }
    }
    if (a->field.enabled >= 2) a->evolution.lesson = setup->lesson;
    for (int i = 0; a->field.enabled && i < a->spawn_count; i++) a->field.hive[i].biomass = 8;
    place_rats(a);
    rounds_begin(a, setup->run ? PACE_STILL : setup->pace);
    if (setup->run) {
        run_begin(a, setup->luck, setup->six_kinds);
    }
    gear_begin(a); /* after the marks of the first task */
    traps_begin(a);
    arena_update_vision(a);
    gear_spot(a, NULL);
    traps_spot(a, NULL);
}
