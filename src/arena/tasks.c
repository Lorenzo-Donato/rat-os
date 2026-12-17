#include "arena/rules.h"

#include <stdio.h>
#include <stdlib.h>

#include "core/i18n.h"

/* The task of a round. Both colonies get the same one, mirrored; the first
 * to solve it takes the whole prize, the other half of it.
 *
 * Most tasks are marks on the floor with a number on each, and a rat that
 * stands on one calls press(). Which marks count, in what order and when
 * is the rule, and it is written for the person (task_rule): a program
 * only gets the numbers. Pressing wrong puts every mark out and costs a
 * point of health, so trying everything is worse than reading. */

enum {
    MARK_NEAR = 3,          /* from the nest */
    MARK_FAR = 9,           /* steps on foot */
    MARK_APART = 2,
    PLACE_TRIES = 600,
    NUMBER_TRIES = 400,
    RAIN_WARNING = 12,      /* turns to write the code and get away */
    RAIN_LASTS = 14,
    SLIP_HURTS = 1,
};

/* --- the rule --------------------------------------------------------------------- */

static int digit_sum(int v)
{
    return v / 10 + v % 10;
}

bool task_wants(const Task *t, int v)
{
    switch (t->want) {
    case WANT_EVEN: return v % 2 == 0;
    case WANT_ODD: return v % 2 != 0;
    case WANT_THREES: return v % 3 == 0;
    case WANT_BIG: return v > 50;
    case WANT_LEANING: return v / 10 > v % 10;
    default: return true;
    }
}

int task_rank(const Task *t, int v)
{
    switch (t->first) {
    case FIRST_SMALL: return v;
    case FIRST_LARGE: return -v;
    case FIRST_LAST_DIGIT: return v % 10;
    case FIRST_DIGIT_SUM: return digit_sum(v);
    default: return 0;
    }
}

void task_mark(const Arena *a, Side side, int i, int *x, int *y)
{
    *x = side == SIDE_RIVAL ? a->w - 1 - a->task.x[i] : a->task.x[i];
    *y = side == SIDE_RIVAL ? a->h - 1 - a->task.y[i] : a->task.y[i];
}

int task_mark_at(const Arena *a, Side side, int x, int y)
{
    for (int i = 0; i < a->task.marks; i++) {
        int mx;
        int my;
        task_mark(a, side, i, &mx, &my);
        if (mx == x && my == y) {
            return i;
        }
    }
    return -1;
}

bool task_marked(const Arena *a, int x, int y)
{
    return a->task.marks > 0 && (task_mark_at(a, SIDE_COLONY, x, y) >= 0 || task_mark_at(a, SIDE_RIVAL, x, y) >= 0);
}

static bool is_lit(const Task *t, const RunSide *r, int i)
{
    return t->kind == TASK_SUPPLY ? r->lit[i] >= t->value[i] : r->lit[i] > 0;
}

int task_progress(const Arena *a, Side side, int *of)
{
    const Task *t = &a->task;
    const RunSide *r = &a->colony[side].run;
    int done = 0;
    *of = 0;
    for (int i = 0; i < t->marks; i++) {
        const bool supply = t->kind == TASK_SUPPLY;
        const bool counts = task_wants(t, t->value[i]);
        *of += supply ? t->value[i] : counts;
        done += supply ? r->lit[i] : r->lit[i] > 0;
    }
    return r->solved > 0 ? *of : done;
}

bool task_rains(const Arena *a, Side side, int x, int y, int turn)
{
    const Task *t = &a->task;
    if (t->kind != TASK_RAIN || turn < t->begins || turn > t->ends) {
        return false;
    }
    if (side == SIDE_RIVAL) {
        x = a->w - 1 - x;
        y = a->h - 1 - y;
    }
    return (t->across * x + t->down * y + turn) % t->every == t->rest;
}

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
 * round gets one of the three simplest, and none comes twice in a row. */
static TaskKind kind_for(const Arena *a, int round)
{
    static const TaskKind simple[] = {TASK_SIEVE, TASK_SEQUENCE, TASK_VAULT};
    static const TaskKind orders[][RUN_ROUNDS - 1] = {
        {TASK_CLOCK, TASK_SUPPLY, TASK_RAIN, TASK_SEQUENCE}, {TASK_RAIN, TASK_CLOCK, TASK_SUPPLY, TASK_SEQUENCE},
        {TASK_SUPPLY, TASK_RAIN, TASK_SIEVE, TASK_CLOCK},    {TASK_CLOCK, TASK_RAIN, TASK_VAULT, TASK_SEQUENCE},
        {TASK_RAIN, TASK_SUPPLY, TASK_SEQUENCE, TASK_CLOCK}, {TASK_SUPPLY, TASK_CLOCK, TASK_RAIN, TASK_SEQUENCE},
    };
    return round == 0 ? simple[a->deck % 3] : orders[a->deck / 3 % 6][round - 1];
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
    for (int i = 0; t.kind == TASK_SUPPLY && i < t.marks; i++) {
        t.value[i] = draw(a, 2, 3) * 3 - draw(a, 0, 1);
    }
    a->task = t;
}

/* --- solving it --------------------------------------------------------------------- */

ArenaRefusal task_check_press(const Arena *a, const Unit *u)
{
    const int i = a->run && side_is_colony(u->side) ? task_mark_at(a, u->side, u->x, u->y) : -1;
    const RunSide *r = i >= 0 ? &a->colony[u->side].run : NULL;
    if (r == NULL || r->solved > 0 || is_lit(&a->task, r, i)) {
        return REFUSE_NO_MARK;
    }
    return a->task.kind == TASK_SUPPLY && u->cargo == 0 ? REFUSE_CARGO_EMPTY : REFUSE_NONE;
}

static void tell(ArenaLog *log, const Unit *u, EventKind kind, int value, int other, int line)
{
    ArenaEvent ev = unit_event(u, kind, value, line);
    ev.other = other;
    arena_emit(log, ev);
}

static void solve(Arena *a, Side side, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    const int other = a->colony[side_other(side)].run.solved;
    const int prize = other > 0 && other < a->turn ? a->task.prize / 2 : a->task.prize;
    c->run.solved = a->turn;
    c->run.seals++;
    c->run.rounds |= 1u << a->round;
    c->stored += prize;
    arena_emit(log, (ArenaEvent){.kind = EV_SOLVED, .unit = -1, .other = -1, .x = c->nest_x, .y = c->nest_y, .value = prize, .side = side});
}

static bool all_lit(const Task *t, const RunSide *r)
{
    for (int i = 0; i < t->marks; i++) {
        if (task_wants(t, t->value[i]) && !is_lit(t, r, i)) {
            return false;
        }
    }
    return true;
}

/* What is wrong with pressing mark i now; SLIP_COUNT if nothing is. */
static TaskSlip wrong(const Arena *a, const RunSide *r, int i)
{
    const Task *t = &a->task;
    if (!task_wants(t, t->value[i])) {
        return SLIP_WANT;
    }
    if (t->every > 0 && a->turn % t->every != t->rest) {
        return SLIP_TURN;
    }
    for (int k = 0; k < t->marks; k++) {
        if (task_wants(t, t->value[k]) && !is_lit(t, r, k) && task_rank(t, t->value[k]) < task_rank(t, t->value[i])) {
            return SLIP_FIRST;
        }
    }
    return SLIP_COUNT;
}

static void slip(Arena *a, int who, int mark, TaskSlip why, int line, ArenaLog *log)
{
    Unit *u = &a->units[who];
    RunSide *r = &a->colony[u->side].run;
    r->slips++;
    for (int i = 0; i < a->task.marks && a->task.kind != TASK_SUPPLY; i++) {
        r->lit[i] = 0;
    }
    tell(log, u, EV_SLIP, (int)why, a->task.value[mark], line);
    arena_hurt_unit(a, who, SLIP_HURTS, log);
}

static void bring(Arena *a, int who, int mark, int line, ArenaLog *log)
{
    Unit *u = &a->units[who];
    RunSide *r = &a->colony[u->side].run;
    if ((int)u->load != a->task.goods) {
        slip(a, who, mark, SLIP_GOODS, line, log);
        return;
    }
    const int room = a->task.value[mark] - r->lit[mark];
    const int given = u->cargo < room ? u->cargo : room;
    r->lit[mark] += given;
    u->cargo -= given;
    if (is_lit(&a->task, r, mark)) {
        tell(log, u, EV_MARK, a->task.value[mark], -1, line);
    }
}

/* Everyone of a side who pressed this turn. Where one press opens the way
 * for another, the right ones go first. */
static void press_all(Arena *a, Side side, const Intent *acts, int *who, int count, ArenaLog *log)
{
    RunSide *r = &a->colony[side].run;
    const Task *t = &a->task;
    if (t->kind == TASK_VAULT) {
        for (int k = 0; k < count; k++) {
            const int mark = task_mark_at(a, side, a->units[who[k]].x, a->units[who[k]].y);
            if (count == t->marks) {
                r->lit[mark] = 1;
                tell(log, &a->units[who[k]], EV_MARK, t->value[mark], -1, acts[who[k]].line);
            } else {
                slip(a, who[k], mark, SLIP_ALONE, acts[who[k]].line, log);
            }
        }
        return;
    }
    while (count > 0) {
        int pick = -1;
        for (int k = 0; k < count && pick < 0 && t->kind != TASK_SUPPLY; k++) {
            const Unit *u = &a->units[who[k]];
            pick = wrong(a, r, task_mark_at(a, side, u->x, u->y)) == SLIP_COUNT ? k : -1;
        }
        const bool right = pick >= 0;
        pick = right ? pick : 0;
        const int i = who[pick];
        const int mark = task_mark_at(a, side, a->units[i].x, a->units[i].y);
        if (t->kind == TASK_SUPPLY) {
            bring(a, i, mark, acts[i].line, log);
        } else if (right) {
            r->lit[mark] = 1;
            tell(log, &a->units[i], EV_MARK, t->value[mark], -1, acts[i].line);
        } else {
            slip(a, i, mark, wrong(a, r, mark), acts[i].line, log);
        }
        who[pick] = who[--count];
    }
}

static void fall(Arena *a, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->alive && side_is_colony(u->side) && task_rains(a, u->side, u->x, u->y, a->turn)) {
            a->colony[u->side].run.slips++;
            tell(log, u, EV_TILE, SLIP_HURTS, -1, 0);
            arena_hurt_unit(a, i, SLIP_HURTS, log);
        }
    }
    for (int c = 0; c < COLONIES && a->turn == a->task.ends; c++) {
        if (a->colony[c].run.slips <= RAIN_SPARES) {
            solve(a, (Side)c, log);
        }
    }
}

void task_resolve(Arena *a, const Intent *acts, ArenaLog *log)
{
    if (a->task.kind == TASK_RAIN) {
        fall(a, log);
        return;
    }
    for (int c = 0; c < COLONIES; c++) {
        int who[ARENA_MAX_UNITS];
        int count = 0;
        for (int i = 0; i < a->unit_count; i++) {
            const Unit *u = &a->units[i];
            if (u->alive && (int)u->side == c && acts[i].kind == ACT_PRESS && task_check_press(a, u) == REFUSE_NONE) {
                who[count++] = i;
            }
        }
        if (count > 0) {
            press_all(a, (Side)c, acts, who, count, log);
            if (all_lit(&a->task, &a->colony[c].run)) {
                solve(a, (Side)c, log);
            }
        }
    }
}

/* --- in words ------------------------------------------------------------------------ */

const char *task_name(TaskKind k)
{
    static const StrId names[TASK_KINDS] = {S_TK_NONE, S_TK_SEQUENCE, S_TK_SIEVE, S_TK_VAULT, S_TK_CLOCK, S_TK_SUPPLY, S_TK_RAIN};
    return tr(names[k > TASK_NONE && k < TASK_KINDS ? k : TASK_NONE]);
}

const char *task_risk(TaskKind k)
{
    static const StrId risks[TASK_KINDS] = {S_TK_NONE, S_TK_RISK, S_TK_RISK, S_TK_RISK_VAULT, S_TK_RISK, S_TK_RISK_SUPPLY, S_TK_RISK_RAIN};
    return tr(risks[k > TASK_NONE && k < TASK_KINDS ? k : TASK_NONE]);
}

static void marks_rule(const Task *t, char *out, size_t size)
{
    static const StrId wants[WANT_COUNT] = {S_TK_ALL, S_TK_EVEN, S_TK_ODD, S_TK_THREES, S_TK_BIG, S_TK_LEANING};
    static const StrId firsts[FIRST_COUNT] = {S_TK_ANY, S_TK_SMALL, S_TK_LARGE, S_TK_LAST_DIGIT, S_TK_DIGIT_SUM};
    int n = snprintf(out, size, tr(S_TK_PRESS), tr(wants[t->want]), tr(firsts[t->first]));
    if (t->every > 0 && n > 0 && (size_t)n < size) {
        snprintf(out + n, size - (size_t)n, tr(t->rest > 0 ? S_TK_WHEN_REST : S_TK_WHEN), t->every, t->rest);
    }
}

/* "3 * x", or just "x". */
enum { TERM_BYTES = 16 };
static void times(int n, char of, char out[TERM_BYTES])
{
    if (n == 1) {
        snprintf(out, TERM_BYTES, "%c", of);
    } else {
        snprintf(out, TERM_BYTES, "%d * %c", n, of);
    }
}

void task_rule(const Arena *a, char *out, size_t size)
{
    const Task *t = &a->task;
    char across[TERM_BYTES];
    char down[TERM_BYTES];
    switch (t->kind) {
    case TASK_VAULT: snprintf(out, size, tr(S_TK_VAULT_RULE), t->marks); break;
    case TASK_SUPPLY: snprintf(out, size, tr(S_TK_SUPPLY_RULE), material_name((Matter)t->goods)); break;
    case TASK_RAIN:
        times(t->across, 'x', across);
        times(t->down, 'y', down);
        snprintf(out, size, tr(S_TK_RAIN_RULE), t->begins, t->ends, across, down, t->every, t->rest, RAIN_SPARES);
        break;
    default: marks_rule(t, out, size); break;
    }
}
