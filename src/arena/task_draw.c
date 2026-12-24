/* A task drawn for a round: which one, with which marks and numbers. */
#include <stdlib.h>

#include "arena/rules.h"
#include "arena/tasks_parts.h"

/* --- drawing one ------------------------------------------------------------------ */

static int draw(Arena *a, int from, int to)
{
    return from + (int)(run_random(a) % (uint32_t)(to - from + 1));
}

/* Numbers that the rule tells apart: enough marks that count, at least one
 * that does not if the rule chooses, and no ties in the order. */
static bool numbers_work(const Task *t)
{
    int wanted = 0;
    for (int i = 0; i < t->marks; i++) {
        wanted += task_wants(t, t->value[i]);
        for (int k = 0; k < i; k++) {
            bool tie = t->first != FIRST_ANY && task_rank(t, t->value[i]) == task_rank(t, t->value[k]);
            if (t->value[i] == t->value[k] || tie) {
                return false;
            }
        }
    }
    return t->want == WANT_ALL || (wanted >= 2 && wanted <= t->marks - 2);
}

static void draw_numbers(Arena *a, Task *t)
{
    for (int tries = 0; tries < NUMBER_TRIES; tries++) {
        for (int i = 0; i < t->marks; i++) {
            t->value[i] = draw(a, 10, 99);
        }
        if (numbers_work(t)) {
            return;
        }
    }
}

static bool far_from_others(const Task *t, int placed, int x, int y)
{
    for (int i = 0; i < placed; i++) {
        if (abs(t->x[i] - x) + abs(t->y[i] - y) < MARK_APART) {
            return false;
        }
    }
    return true;
}

/* A rat will stand on it, so it may not be the only way to somewhere: with
 * a wall there and on the marks before it, all the rest is still reached.
 * The wall stays until clear_marks. */
static bool out_of_the_way(Arena *a, int x, int y)
{
    static bool reached[ARENA_MAX_H][ARENA_MAX_W];
    const int before = arena_flood(a, reached);
    if (!reached[y][x]) {
        return false;
    }
    a->tile[y][x] = TILE_WALL;
    if (arena_flood(a, reached) == before - 1) {
        return true;
    }
    a->tile[y][x] = TILE_FLOOR;
    return false;
}

static void clear_marks(Arena *a, const Task *t, int placed)
{
    for (int i = 0; i < placed; i++) {
        a->tile[t->y[i]][t->x[i]] = TILE_FLOOR;
    }
}

/* Steps on foot from the player's nest; -1 where nobody gets. */
static void measure(const Arena *a, int16_t dist[ARENA_MAX_H][ARENA_MAX_W])
{
    static int16_t queue[ARENA_MAX_W * ARENA_MAX_H];
    const Colony *home = &a->colony[SIDE_COLONY];
    int tail = 0;
    for (int y = 0; y < ARENA_MAX_H; y++) {
        for (int x = 0; x < ARENA_MAX_W; x++) {
            dist[y][x] = -1;
        }
    }
    dist[home->nest_y][home->nest_x] = 0;
    queue[tail++] = (int16_t)(home->nest_y * a->w + home->nest_x);
    for (int head = 0; head < tail; head++) {
        const int x = queue[head] % a->w;
        const int y = queue[head] / a->w;
        for (int d = 0; d < DIR_COUNT; d++) {
            const int nx = x + dir_dx(d);
            const int ny = y + dir_dy(d);
            if (arena_in_bounds(a, nx, ny) && dist[ny][nx] < 0 && a->tile[ny][nx] == TILE_FLOOR) {
                dist[ny][nx] = (int16_t)(dist[y][x] + 1);
                queue[tail++] = (int16_t)(ny * a->w + nx);
            }
        }
    }
}

/* On the player's half, near home and where a rat can walk to. */
static void place_marks(Arena *a, Task *t)
{
    static int16_t dist[ARENA_MAX_H][ARENA_MAX_W];
    int placed = 0;
    measure(a, dist);
    for (int tries = 0; tries < PLACE_TRIES && placed < t->marks; tries++) {
        int x = draw(a, 1, a->w - 2);
        int y = draw(a, 1, a->h - 2);
        bool ours = !arena_rival_half(a, x, y) && x + y != a->w - 1;
        bool floor = a->tile[y][x] == TILE_FLOOR && a->tile[a->h - 1 - y][a->w - 1 - x] == TILE_FLOOR;
        if (ours && floor && dist[y][x] >= MARK_NEAR && dist[y][x] <= MARK_FAR && far_from_others(t, placed, x, y) && out_of_the_way(a, x, y)) {
            t->x[placed] = x;
            t->y[placed++] = y;
        }
    }
    clear_marks(a, t, placed);
    t->marks = placed;
}

static void draw_sequence(Arena *a, Task *t, int round)
{
    t->marks = 3 + (round > 1) + (round > 3);
    t->first = (First)draw(a, FIRST_SMALL, round > 0 ? FIRST_DIGIT_SUM : FIRST_LARGE);
}

static void draw_sieve(Arena *a, Task *t, int round)
{
    t->marks = round > 1 ? 6 : 5;
    t->want = (Want)draw(a, WANT_EVEN, round > 0 ? WANT_LEANING : WANT_BIG);
}

static void draw_vault(Arena *a, Task *t, int round)
{
    (void)a;
    t->marks = round > 1 ? 3 : 2;
}

static void draw_clock(Arena *a, Task *t, int round)
{
    t->marks = 3;
    t->every = draw(a, 3, 6);
    t->rest = round > 1 ? draw(a, 0, t->every - 1) : 0;
}

static void draw_supply(Arena *a, Task *t, int round)
{
    static const Matter goods[] = {MAT_BYTES, MAT_WOOD};
    t->goods = (int)goods[draw(a, 0, 1)];
    t->marks = round > 2 ? 2 : 1;
}

static void draw_rain(Arena *a, Task *t, int round)
{
    (void)round;
    t->every = draw(a, 3, 5);
    t->rest = draw(a, 0, t->every - 1);
    t->across = draw(a, 1, t->every - 1);
    t->down = draw(a, 1, t->every - 1);
    t->begins = a->turn + RAIN_WARNING;
    t->ends = t->begins + RAIN_LASTS;
}

/* Two of the marks add up to a number that no other two do. */
static void draw_pair(Arena *a, Task *t, int round)
{
    (void)a;
    t->marks = round > 1 ? 6 : 5;
}

static bool one_pair(const Task *t)
{
    int pairs = 0;
    for (int i = 0; i < t->marks; i++) {
        for (int k = 0; k < i; k++) {
            pairs += t->value[i] + t->value[k] == t->goods;
        }
    }
    return pairs == 1;
}

static void draw_sum(Arena *a, Task *t)
{
    for (int tries = 0; tries < NUMBER_TRIES && t->marks > 1; tries++) {
        const int i = draw(a, 0, t->marks - 1);
        const int k = (i + draw(a, 1, t->marks - 1)) % t->marks;
        t->goods = t->value[i] + t->value[k];
        if (one_pair(t)) {
            return;
        }
    }
}

static void draw_watch(Arena *a, Task *t, int round)
{
    (void)a;
    t->marks = round > 1 ? 3 : 2;
    t->goods = WATCH_TURNS + round;
}

static void draw_module(Arena *a, Task *t, int round)
{
    (void)round;
    t->every = draw(a, 3, 5);
    t->rest = draw(a, 0, t->every - 1);
    t->goods = MODULE_USES;
}

/* The last round joins two rules. */
static void draw_last(Arena *a, Task *t)
{
    if (t->kind == TASK_CLOCK) {
        t->first = (First)draw(a, FIRST_SMALL, FIRST_LARGE);
    } else {
        t->kind = TASK_SEQUENCE;
        t->marks = 6;
        t->want = (Want)draw(a, WANT_EVEN, WANT_LEANING);
        t->first = (First)draw(a, FIRST_SMALL, FIRST_DIGIT_SUM);
    }
}

/* The kinds go round in an order that changes from run to run: the first
 * round gets one of the simplest, and none comes twice in a row. The
 * module is asked for only after a colony had one to take. */
static TaskKind kind_for(const Arena *a, int round)
{
    static const TaskKind simple[] = {TASK_SIEVE, TASK_SEQUENCE, TASK_VAULT, TASK_WATCH};
    static const TaskKind orders[][RUN_ROUNDS - 1] = {
        {TASK_MODULE, TASK_SUPPLY, TASK_PAIR, TASK_SEQUENCE},  {TASK_PAIR, TASK_RAIN, TASK_MODULE, TASK_CLOCK},
        {TASK_CLOCK, TASK_MODULE, TASK_RAIN, TASK_SEQUENCE},   {TASK_RAIN, TASK_PAIR, TASK_SUPPLY, TASK_CLOCK},
        {TASK_SUPPLY, TASK_MODULE, TASK_WATCH, TASK_SEQUENCE}, {TASK_MODULE, TASK_CLOCK, TASK_RAIN, TASK_SEQUENCE},
        {TASK_PAIR, TASK_SUPPLY, TASK_MODULE, TASK_CLOCK},     {TASK_RAIN, TASK_MODULE, TASK_SIEVE, TASK_SEQUENCE},
        {TASK_SUPPLY, TASK_PAIR, TASK_RAIN, TASK_CLOCK},       {TASK_CLOCK, TASK_WATCH, TASK_MODULE, TASK_SEQUENCE},
        {TASK_MODULE, TASK_RAIN, TASK_VAULT, TASK_CLOCK},      {TASK_SUPPLY, TASK_CLOCK, TASK_PAIR, TASK_SEQUENCE},
    };
    /* runs saved before there were nine kinds go on with their six */
    static const TaskKind six[][RUN_ROUNDS - 1] = {
        {TASK_CLOCK, TASK_SUPPLY, TASK_RAIN, TASK_SEQUENCE}, {TASK_RAIN, TASK_CLOCK, TASK_SUPPLY, TASK_SEQUENCE},
        {TASK_SUPPLY, TASK_RAIN, TASK_SIEVE, TASK_CLOCK},    {TASK_CLOCK, TASK_RAIN, TASK_VAULT, TASK_SEQUENCE},
        {TASK_RAIN, TASK_SUPPLY, TASK_SEQUENCE, TASK_CLOCK}, {TASK_SUPPLY, TASK_CLOCK, TASK_RAIN, TASK_SEQUENCE},
    };
    if ((a->deck & DECK_NINE) == 0) {
        return round == 0 ? simple[a->deck % 3] : six[a->deck / 3 % 6][round - 1];
    }
    const uint32_t deck = a->deck & ~DECK_NINE;
    return round == 0 ? simple[deck % 4] : orders[deck / 4 % 12][round - 1];
}

static int prize_of(const Arena *a, int round)
{
    const int scale = a->w <= 12 ? 2 : a->w <= 32 ? 3 : 4; /* halves */
    return (10 + 4 * round) * scale / 2 * (round == RUN_ROUNDS - 1 ? 2 : 1);
}

void task_draw(Arena *a)
{
    static void (*const drawers[TASK_KINDS])(Arena *, Task *, int) = {
        [TASK_SEQUENCE] = draw_sequence, [TASK_SIEVE] = draw_sieve,   [TASK_VAULT] = draw_vault,
        [TASK_CLOCK] = draw_clock,       [TASK_SUPPLY] = draw_supply, [TASK_RAIN] = draw_rain,
        [TASK_PAIR] = draw_pair,         [TASK_WATCH] = draw_watch,   [TASK_MODULE] = draw_module,
    };
    const int round = a->round;
    Task t = {.kind = kind_for(a, round), .prize = prize_of(a, round)};
    drawers[t.kind](a, &t, round);
    if (round == RUN_ROUNDS - 1) {
        draw_last(a, &t);
    }
    if (t.marks > 0) {
        place_marks(a, &t);
        draw_numbers(a, &t);
    }
    if (t.kind == TASK_PAIR) {
        draw_sum(a, &t);
    }
    for (int i = 0; t.kind == TASK_SUPPLY && i < t.marks; i++) {
        t.value[i] = draw(a, 2, 3) * 3 - draw(a, 0, 1);
    }
    a->task = t;
}
