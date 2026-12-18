#include "arena/rules.h"

#include "core/i18n.h"

/* The workshop. An order takes materials and some turns, and leaves a
 * plain item in the nest: nobody has to write anything for that.
 *
 * A fine one asks for the pieces in order. They come as an array, and a
 * program that has on_craft(int *piece, int n) gets to sort them. How
 * they come changes from job to job, so no way of sorting is the best
 * for all, and the steps it takes become turns of work. */

enum {
    BASE_WORK = 10,         /* turns of a level 1 workshop */
    STEPS_PER_WORK = 500,   /* of sorting */
    FEW_VALUES = 5,
    PIECE_MOST = 99,
};

static const struct {
    StrId name;
    Price cost;             /* bytes, wood, stone, scrap */
    int effect[QUALITIES];
} items[ITEM_COUNT] = {
    [ITEM_NONE] = {S_ITEM_NONE, {{0, 0, 0, 0}}, {0, 0, 0, 0}},
    [ITEM_BAG] = {S_ITEM_BAG, {{0, 3, 0, 0}}, {2, 4, 5, 6}},     /* more cargo */
    [ITEM_BLADE] = {S_ITEM_BLADE, {{0, 1, 0, 2}}, {1, 2, 3, 4}}, /* a harder bite */
    [ITEM_ARMOR] = {S_ITEM_ARMOR, {{0, 0, 2, 1}}, {1, 1, 2, 2}}, /* less damage */
    [ITEM_BOOTS] = {S_ITEM_BOOTS, {{0, 2, 0, 1}}, {1, 2, 2, 2}}, /* see effort.c */
    [ITEM_LAMP] = {S_ITEM_LAMP, {{0, 0, 1, 2}}, {2, 3, 4, 5}},   /* farther sight */
    /* only found */
    [ITEM_FAN] = {S_ITEM_FAN, {{0, 0, 0, 0}}, {8, 14, 20, 30}},   /* heat lost each turn */
    [ITEM_FLASK] = {S_ITEM_FLASK, {{0, 0, 0, 0}}, {15, 25, 35, 50}}, /* more breath */
    [ITEM_NOTES] = {S_ITEM_NOTES, {{0, 0, 0, 0}}, {4, 8, 12, 16}}, /* more to remember */
};

static bool real(Item item)
{
    return item > ITEM_NONE && item < ITEM_COUNT;
}

Price item_cost(Item item)
{
    return items[real(item) ? item : ITEM_NONE].cost;
}

Price arena_item_cost(const Arena *a, Side side, Item item)
{
    Price p = item_cost(item);
    if (real(item) && (a->field.side[side].studied & (1 << item)) && p.of[MAT_SCRAP] >= 2) p.of[MAT_SCRAP]--;
    return p;
}

int item_effect(Item item, int quality)
{
    return real(item) && quality >= 0 && quality < QUALITIES ? items[item].effect[quality] : 0;
}

const char *item_name(Item item)
{
    return item >= ITEM_NONE && item < ITEM_COUNT ? tr(items[item].name) : "?";
}

/* --- the pieces ------------------------------------------------------------------ */

static uint32_t next(uint32_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 17;
    *x ^= *x << 5;
    return *x >> 7;
}

Pile craft_pile(const Job *j)
{
    return (Pile)((j->seed >> 9) % PILE_COUNT);
}

const char *pile_name(Pile p)
{
    static const StrId names[PILE_COUNT] = {S_PILE_MIXED, S_PILE_NEARLY, S_PILE_REVERSED, S_PILE_FEW};
    return p >= PILE_MIXED && p < PILE_COUNT ? tr(names[p]) : "?";
}

int craft_pieces(const Job *j, int32_t pieces[CRAFT_PIECES_MAX])
{
    static const int count[QUALITIES] = {0, 20, 32, 48};
    const int n = count[j->level > 0 && j->level < QUALITIES ? j->level : 1];
    const Pile pile = craft_pile(j);
    uint32_t x = j->seed | 1u;
    for (int i = 0; i < n; i++) {
        const int step = PIECE_MOST / n;
        const int wobble = (int)(next(&x) % (uint32_t)step);
        const int up = 1 + i * step + wobble; /* each a little more than the one before */
        pieces[i] = pile == PILE_MIXED      ? 1 + (int)(next(&x) % PIECE_MOST)
                    : pile == PILE_FEW      ? 1 + (int)(next(&x) % FEW_VALUES)
                    : pile == PILE_REVERSED ? PIECE_MOST + 1 - up
                                            : up;
    }
    for (int k = 0; pile == PILE_NEARLY && k < n / 10; k++) { /* a few changed places with a neighbour */
        int i = (int)(next(&x) % (uint32_t)(n - 2));
        int32_t held = pieces[i];
        pieces[i] = pieces[i + 2];
        pieces[i + 2] = held;
    }
    return n;
}

/* --- orders --------------------------------------------------------------------------- */

static int workshops(const Arena *a, Side side, int *best)
{
    int levels = 0;
    *best = 0;
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind == BUILD_WORKSHOP && b->side == side && b->work == 0) {
            levels += b->level;
            *best = b->level > *best ? b->level : *best;
        }
    }
    return levels;
}

static void tell(ArenaLog *log, const Colony *c, Side side, EventKind kind, Item item, int value)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = -1, .other = (int)item, .x = c->nest_x, .y = c->nest_y, .value = value, .side = side});
}

static ArenaRefusal begin(Arena *a, Side side, Item item, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    int level;
    if (!item_made(item)) {
        return REFUSE_BAD_KIND;
    }
    if (workshops(a, side, &level) == 0) {
        return REFUSE_NEEDS_WORKSHOP;
    }
    if (c->job.item != ITEM_NONE) {
        return REFUSE_BUSY;
    }
    Price cost = arena_item_cost(a, side, item);
    const bool learned = (a->field.side[side].studied & (1 << item)) != 0;
    if (!arena_affords(a, side, &cost)) {
        return REFUSE_POOR;
    }
    material_spend(c, &cost);
    const int work = (follows(a, side, VOCATION_TINKERS) ? BASE_WORK / 2 : BASE_WORK) - (learned ? 2 : 0);
    c->job = (Job){.item = item, .work = work, .level = level, .fresh = true, .seed = arena_random(a)};
    tell(log, c, side, EV_CRAFT_STARTED, item, 0);
    return REFUSE_NONE;
}

static void go_on(Arena *a, Side side, const ColonyOrder *o, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    Job *j = &c->job;
    int level;
    if (j->item == ITEM_NONE) {
        return;
    }
    if (j->fresh) {
        j->fresh = false;
        j->quality = o->sorted ? j->level : 0;
        j->work += o->sort_steps / STEPS_PER_WORK;
    }
    j->work -= workshops(a, side, &level);
    if (j->work > 0) {
        return;
    }
    c->items[j->item][j->quality]++;
    c->stats.crafted++;
    c->stats.fine += j->quality > 0;
    c->stats.mastered |= j->quality > 0 ? 1u << j->item : 0;
    repertoire_add(a, side, REPERTOIRE_ITEM + (int)j->item);
    tell(log, c, side, EV_CRAFTED, j->item, j->quality);
    j->item = ITEM_NONE;
}

/* A special order uses the same workshop slot as craft(). Reclaim the
 * lowest grade first. Only a fine sample teaches how to reproduce it. */
static ArenaRefusal special(Arena *a, Side side, const ColonyOrder *o, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    FieldStats *f = &a->field.side[side];
    if (!a->field.enabled) return REFUSE_LOCKED;
    if (!arena_count(a, side, BUILD_WORKSHOP)) return REFUSE_NEEDS_WORKSHOP;
    if (c->job.item != ITEM_NONE) return REFUSE_BUSY;
    ArenaEvent e = {.side = side, .unit = -1, .x = c->nest_x, .y = c->nest_y, .line = o->line};
    if (o->craft > RECYCLE_ORDER && o->craft < RECYCLE_ORDER + ITEM_COUNT) {
        int item = o->craft - RECYCLE_ORDER;
        int q = 0;
        while (q < QUALITIES && c->items[item][q] == 0) q++;
        if (q == QUALITIES) return REFUSE_NO_ITEM;
        c->items[item][q]--;
        if (q > 0) f->studied |= 1 << item;
        if (item == ITEM_BAG) c->goods[MAT_WOOD - 1]++;
        else c->goods[MAT_SCRAP - 1]++;
        f->reclaims++;
        e.kind = EV_SALVAGED_ITEM;
        e.other = item;
        e.value = q;
    } else {
        int species = o->craft - HYBRID_ORDER;
        if (species <= 0 || species >= BUG_COUNT) return REFUSE_BAD_KIND;
        static const Item output[BUG_COUNT] = {ITEM_NONE, ITEM_NONE, ITEM_BLADE, ITEM_ARMOR, ITEM_NONE, ITEM_LAMP, ITEM_NOTES};
        static const Price costs[BUG_COUNT] = {
            {{0}}, {{2,2,0,0}}, {{3,1,0,1}}, {{3,0,0,2}}, {{2,0,0,1}}, {{4,0,0,2}}, {{5,0,0,2}}
        };
        if (f->components[species] < 1 || !arena_affords(a, side, &costs[species])) return REFUSE_POOR;
        if (species == BUG_CORRUPTOR && !c->tech[TECH_CLOCK]) return REFUSE_NEEDS_LAB;
        if ((species == BUG_ANT && f->lure_until > a->turn) || (species == BUG_SPIDER && f->reinforced)) return REFUSE_BUSY;
        material_spend(c, &costs[species]);
        f->components[species]--;
        if (species == BUG_SPIDER) f->reinforced = 1;
        else if (species == BUG_ANT) f->lure_until = a->turn + 12;
        else c->items[output[species]][2]++;
        f->hybrids++;
        e.kind = EV_HYBRID;
        e.other = species;
    }
    arena_emit(log, e);
    return REFUSE_NONE;
}

void crafts_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log)
{
    for (int c = 0; c < COLONIES; c++) {
        const ColonyOrder *o = &orders[c];
        go_on(a, (Side)c, o, log);
        if (o->craft >= HYBRID_ORDER) {
            ArenaRefusal why = special(a, (Side)c, o, log);
            works_refusal(a, (Side)c, BUILD_WORKSHOP, why, o->line, log);
        } else if (o->craft != 0) {
            works_refusal(a, (Side)c, ORDER_ITEM + o->craft, begin(a, (Side)c, (Item)o->craft, log), o->line, log);
        }
    }
}

int arena_mastered(const Arena *a, Side side)
{
    int n = 0;
    for (unsigned bits = a->colony[side].stats.mastered; bits != 0; bits >>= 1) {
        n += (int)(bits & 1u);
    }
    return n;
}
