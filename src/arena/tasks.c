#include "arena/rules.h"
#include "arena/tasks_parts.h"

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
    return t->kind == TASK_SUPPLY  ? r->lit[i] >= t->value[i]
           : t->kind == TASK_WATCH ? r->lit[i] >= t->goods
                                   : r->lit[i] > 0;
}

bool task_lit(const Arena *a, Side side, int i)
{
    const RunSide *r = &a->colony[side].run;
    return r->solved > 0 || is_lit(&a->task, r, i);
}

/* In a pair, only the two that add up. */
static bool in_rule(const Task *t, int i)
{
    if (t->kind != TASK_PAIR) {
        return task_wants(t, t->value[i]);
    }
    for (int k = 0; k < t->marks; k++) {
        if (k != i && t->value[i] + t->value[k] == t->goods) {
            return true;
        }
    }
    return false;
}

static int at_most(int v, int most)
{
    return v < most ? v : most;
}

int task_progress(const Arena *a, Side side, int *of)
{
    const Task *t = &a->task;
    const RunSide *r = &a->colony[side].run;
    int done = 0;
    *of = t->kind == TASK_WATCH || t->kind == TASK_MODULE ? t->goods : 0;
    if (t->kind == TASK_MODULE) {
        done = r->lit[0];
    } else if (t->kind == TASK_WATCH) { /* the turns with a rat on them all */
        done = t->goods;
        for (int i = 0; i < t->marks; i++) {
            done = at_most(r->lit[i], done);
        }
    }
    for (int i = 0; i < t->marks && t->kind != TASK_WATCH; i++) {
        const bool supply = t->kind == TASK_SUPPLY;
        *of += supply ? t->value[i] : in_rule(t, i);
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

/* --- solving it --------------------------------------------------------------------- */

ArenaRefusal task_check_press(const Arena *a, const Unit *u)
{
    const int i = a->run && side_is_colony(u->side) ? task_mark_at(a, u->side, u->x, u->y) : -1;
    const RunSide *r = i >= 0 ? &a->colony[u->side].run : NULL;
    if (r == NULL || r->solved > 0 || a->task.kind == TASK_WATCH || is_lit(&a->task, r, i)) {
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
        if (in_rule(t, i) && !is_lit(t, r, i)) {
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

/* A task that is pressed by all at once: right together or wrong together. */
static void press_together(Arena *a, Side side, const Intent *acts, const int *who, int count, ArenaLog *log)
{
    const Task *t = &a->task;
    const int needed = t->kind == TASK_PAIR ? 2 : t->marks;
    int mark[ARENA_MAX_UNITS];
    int sum = 0;
    for (int k = 0; k < count; k++) {
        mark[k] = task_mark_at(a, side, a->units[who[k]].x, a->units[who[k]].y);
        sum += t->value[mark[k]];
    }
    const TaskSlip why = count < needed                                        ? SLIP_ALONE
                         : t->kind == TASK_PAIR && (count > 2 || sum != t->goods) ? SLIP_SUM
                                                                                  : SLIP_COUNT;
    for (int k = 0; k < count; k++) {
        if (why == SLIP_COUNT) {
            a->colony[side].run.lit[mark[k]] = 1;
            tell(log, &a->units[who[k]], EV_MARK, t->value[mark[k]], -1, acts[who[k]].line);
        } else {
            slip(a, who[k], mark[k], why, acts[who[k]].line, log);
        }
    }
}

/* Everyone of a side who pressed this turn. Where one press opens the way
 * for another, the right ones go first. */
static void press_all(Arena *a, Side side, const Intent *acts, int *who, int count, ArenaLog *log)
{
    RunSide *r = &a->colony[side].run;
    const Task *t = &a->task;
    if (t->kind == TASK_VAULT || t->kind == TASK_PAIR) {
        press_together(a, side, acts, who, count, log);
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

/* How long each mark has had a rat on it. All of them long enough at once
 * means that nobody left. */
static bool watched(Arena *a, Side side)
{
    RunSide *r = &a->colony[side].run;
    for (int i = 0; i < a->task.marks; i++) {
        int x;
        int y;
        task_mark(a, side, i, &x, &y);
        const int who = arena_unit_at(a, x, y);
        r->lit[i] = who >= 0 && a->units[who].side == side ? r->lit[i] + 1 : 0;
    }
    return a->task.marks > 0 && all_lit(&a->task, r);
}

void task_resolve(Arena *a, const Intent *acts, ArenaLog *log)
{
    const TaskKind kind = a->task.kind;
    if (kind == TASK_RAIN) {
        fall(a, log);
        return;
    }
    for (int c = 0; c < COLONIES && (kind == TASK_WATCH || kind == TASK_MODULE); c++) {
        const bool open = a->colony[c].playing && a->colony[c].run.solved == 0;
        if (open && (kind == TASK_WATCH ? watched(a, (Side)c) : task_proof(a, (Side)c, acts, log))) {
            solve(a, (Side)c, log);
        }
    }
    for (int c = 0; c < COLONIES && kind != TASK_WATCH && kind != TASK_MODULE; c++) {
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
