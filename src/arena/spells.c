#include "arena/rules.h"

/* Patterns and spells. A spell needs rats standing in its pattern, which
 * takes them from other work and can be seen forming, and charge, which
 * a colony saves by thinking with few steps and by doing new things.
 * Casting the same one again costs more: the rival has seen it. */

typedef struct {
    int count;
    int8_t at[4][2];
} Pattern;

#define SHAPES 4

static const Pattern patterns[SPELL_COUNT][SHAPES] = {
    [SPELL_FLOW] = {{3, {{0, 0}, {1, 0}, {2, 0}}}, {3, {{0, 0}, {0, 1}, {0, 2}}}},
    [SPELL_RUSH] = {{3, {{0, 0}, {1, 1}, {2, 2}}}, {3, {{0, 0}, {1, -1}, {2, -2}}}},
    [SPELL_SHIELD] = {{3, {{0, 0}, {1, 0}, {0, 1}}}, {3, {{0, 0}, {-1, 0}, {0, 1}}},
                      {3, {{0, 0}, {1, 0}, {0, -1}}}, {3, {{0, 0}, {-1, 0}, {0, -1}}}},
    [SPELL_SWEEP] = {{4, {{0, 0}, {1, 0}, {0, 1}, {1, 1}}}},
    [SPELL_FORK] = {{4, {{0, 0}, {1, 0}, {-1, 0}, {0, 1}}}, {4, {{0, 0}, {1, 0}, {-1, 0}, {0, -1}}},
                    {4, {{0, 0}, {0, 1}, {0, -1}, {1, 0}}}, {4, {{0, 0}, {0, 1}, {0, -1}, {-1, 0}}}},
};

enum {
    RAISE = 2,          /* what each cast adds to the next price */
    RUSH_BITE = 2,
    FLOW_WOUND = 1,
    SHIELD_TAKES = 2,
    SWEEP_STOPS = 2,    /* turns */
    IDLE_EVERY = 8,     /* turns of thrifty thinking for one charge */
};

static bool sound(Spell s)
{
    return s > SPELL_NONE && s < SPELL_COUNT;
}

int spell_price(const Arena *a, Side side, Spell s)
{
    static const int price[SPELL_COUNT] = {0, 3, 4, 3, 3, 6};
    return sound(s) ? price[s] + RAISE * a->colony[side].casts[s] : 0;
}

int spell_length(Spell s)
{
    static const int turns[SPELL_COUNT] = {0, 12, 8, 12, 0, 20};
    return sound(s) ? turns[s] : 0;
}

static bool stands(const Arena *a, Side side, int x, int y)
{
    int i = arena_unit_at(a, x, y);
    return i >= 0 && a->units[i].side == side && a->units[i].stunned == 0;
}

static bool shape_at(const Arena *a, Side side, const Pattern *p, int x, int y)
{
    for (int k = 0; k < p->count; k++) {
        if (!stands(a, side, x + p->at[k][0], y + p->at[k][1])) {
            return false;
        }
    }
    return p->count > 0;
}

bool arena_formed(const Arena *a, Side side, Spell s)
{
    for (int i = 0; sound(s) && i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        for (int k = 0; u->alive && u->side == side && k < SHAPES; k++) {
            if (shape_at(a, side, &patterns[s][k], u->x, u->y)) {
                return true;
            }
        }
    }
    return false;
}

/* --- what they do ------------------------------------------------------------------- */

bool spell_on(const Arena *a, Side side, Spell s)
{
    return side_is_colony(side) && a->colony[side].spell == s && a->colony[side].spell_left > 0;
}

int spell_attack(const Arena *a, const Unit *u)
{
    if (u->attack == 0) {
        return 0;
    }
    int bite = u->attack + (spell_on(a, u->side, SPELL_RUSH) ? RUSH_BITE : 0) + worn(u, ITEM_BLADE);
    return bite - (follows(a, u->side, VOCATION_SCHOLARS) && class_fights(u->kind) ? 1 : 0);
}

int spell_damage(const Arena *a, Side side, int damage)
{
    damage += spell_on(a, side, SPELL_FLOW) ? FLOW_WOUND : 0;
    damage -= spell_on(a, side, SPELL_SHIELD) ? SHIELD_TAKES : 0;
    return damage > 0 ? damage : 0;
}

/* Collects everything broken and leaked, and the world stops meanwhile. */
static void sweep(Arena *a, Side side, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    c->debt = 0;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            if (a->tile[y][x] == TILE_CORRUPT && arena_rival_half(a, x, y) == (side == SIDE_RIVAL)) {
                a->tile[y][x] = TILE_FLOOR;
                a->amount[y][x] = 0;
                arena_emit(log, (ArenaEvent){.kind = EV_CLEANED, .unit = -1, .other = -1, .x = x, .y = y, .side = side});
            }
        }
    }
    for (int i = 0; i < a->building_count; i++) {
        Building *b = &a->buildings[i];
        if (b->kind != KIND_NONE && b->side == side && b->work == 0) {
            int full = works_full_hp(a, b);
            if (b->hp < full || a->field.enabled < 3) b->hp = full;
        }
    }
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->alive && u->side == side) {
            u->hp = u->max_hp;
            u->stunned = SWEEP_STOPS;
        }
    }
}

/* One more worker, outside the limit of the farms. */
static ArenaRefusal fork_rat(Arena *a, Side side, ArenaLog *log)
{
    int x;
    int y;
    const Colony *c = &a->colony[side];
    if (arena_population(a, side) >= ARENA_MAX_POPULATION) {
        return REFUSE_CROWDED;
    }
    int slot = works_free_beside(a, c->nest_x, c->nest_y, &x, &y) ? arena_add_unit(a, side, UNIT_WORKER, x, y) : -1;
    if (slot < 0) {
        return REFUSE_NO_ROOM;
    }
    ArenaEvent ev = unit_event(&a->units[slot], EV_RECRUITED, 0, 0);
    ev.other = UNIT_WORKER;
    arena_emit(log, ev);
    return REFUSE_NONE;
}

static ArenaRefusal cast(Arena *a, Side side, Spell s, int line, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    if (!sound(s)) {
        return REFUSE_BAD_KIND;
    }
    if (!arena_formed(a, side, s)) {
        return REFUSE_NO_PATTERN;
    }
    int price = spell_price(a, side, s);
    if (c->charge < price) {
        return REFUSE_NO_CHARGE;
    }
    ArenaRefusal why = s == SPELL_FORK ? fork_rat(a, side, log) : REFUSE_NONE;
    if (why != REFUSE_NONE) {
        return why;
    }
    c->charge -= price;
    c->casts[s]++;
    c->stats.casts++;
    if (spell_length(s) > 0) { /* a new one takes the place of the one before */
        c->spell = s;
        c->spell_left = spell_length(s);
    }
    if (s == SPELL_SWEEP) {
        sweep(a, side, log);
    }
    arena_emit(log, (ArenaEvent){.kind = EV_CAST, .unit = -1, .other = -1, .x = c->nest_x, .y = c->nest_y,
                                 .value = (int)s, .line = line, .side = side});
    repertoire_add(a, side, REPERTOIRE_SPELL + (int)s);
    return REFUSE_NONE;
}

void spells_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log)
{
    for (int c = 0; c < COLONIES; c++) {
        const ColonyOrder *o = &orders[c];
        if (o->cast != 0) {
            works_refusal(a, (Side)c, ORDER_SPELL + o->cast, cast(a, (Side)c, (Spell)o->cast, o->line, log), o->line, log);
        }
        if (a->turn % IDLE_EVERY == 0) {
            charge_add(a, (Side)c, o->thrift);
            a->colony[c].stored += o->thrift == THRIFT_MUCH;
            a->colony[c].stats.produced += o->thrift == THRIFT_MUCH;
        }
    }
}

void spells_pass(Arena *a)
{
    for (int c = 0; c < COLONIES; c++) {
        Colony *o = &a->colony[c];
        o->spell_left -= o->spell_left > 0;
        o->spell = o->spell_left > 0 ? o->spell : SPELL_NONE;
    }
}

/* --- charge and variety ---------------------------------------------------------------- */

void charge_add(Arena *a, Side side, int amount)
{
    Colony *c = &a->colony[side];
    c->charge = c->charge + amount < CHARGE_MAX ? c->charge + amount : CHARGE_MAX;
}

void repertoire_add(Arena *a, Side side, int what)
{
    ColonyStats *s = &a->colony[side].stats;
    if ((s->repertoire >> what & 1u) == 0) {
        s->repertoire |= 1u << what;
        charge_add(a, side, 1);
    }
}

int arena_repertoire(const ColonyStats *s)
{
    int n = 0;
    for (unsigned bits = s->repertoire; bits != 0; bits >>= 1) {
        n += (int)(bits & 1u);
    }
    return n;
}
