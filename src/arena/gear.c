#include "arena/rules.h"

#include <stdlib.h>
#include <string.h>

/* What rats wear and what lies on the ground. A workshop makes five
 * kinds of item (crafts.c); those and three more are found: some are on
 * the map from the start, far from both nests, a pair falls when a round
 * turns, whoever dies drops what it wore, and a bug now and then leaves
 * something. The map's come in mirrored pairs, so neither side is luckier.
 *
 * A rat wears one item. To take another it leaves the first where it
 * stands, and the three that only the ground gives take a place of its
 * load. Whether one is worth it is for the program to say (on_item);
 * without an answer, gear_suits is the rule. */

enum {
    ENOUGH = ARENA_MAX_FINDS / 2,   /* no more fall by themselves */
    BUG_DROPS = 4,                  /* one in so many */
    TRIES = 600,
    NOTE_BASE = 3,
};

/* A generator of its own: the maps of a seed stay what they were. */
static uint32_t draw(Arena *a)
{
    uint32_t x = a->find_luck;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    a->find_luck = x;
    return x >> 8;
}

static Item any_item(Arena *a)
{
    return (Item)(ITEM_NONE + 1 + (int)(draw(a) % (ITEM_COUNT - 1)));
}

/* --- wearing ------------------------------------------------------------------- */

int gear_cargo(const Unit *u)
{
    const bool bulky = u->item == ITEM_FAN || u->item == ITEM_FLASK || u->item == ITEM_NOTES;
    return bulky ? -1 : worn(u, ITEM_BAG);
}

void gear_fit(const Arena *a, Unit *u)
{
    const int own = kind_facts(u->kind)->cargo;
    if (own > 0) {
        const int most = own + (a->colony[u->side].tech[TECH_CHEEKS] ? 2 : 0) + gear_cargo(u);
        u->cargo_max = most > 1 ? most : 1;
        u->cargo = u->cargo < u->cargo_max ? u->cargo : u->cargo_max;
    }
    const int breath = arena_breath_max(u);
    u->breath = u->breath < breath ? u->breath : breath;
    for (int i = arena_memory(u); i < ARENA_MEMORY_MAX; i++) {
        u->memory[i] = 0; /* what was in the notebook goes with it */
    }
}

static void wear(const Arena *a, Unit *u, Item item, int quality)
{
    u->item = item;
    u->quality = item != ITEM_NONE ? quality : 0;
    gear_fit(a, u);
}

int arena_memory(const Unit *u)
{
    return ARENA_MEMORY + worn(u, ITEM_NOTES);
}

/* What each trade makes of each item, from 0, of no use, to 5. */
int gear_suits(Kind kind, Item item, int quality)
{
    static const uint8_t use[KIND_END - UNIT_WORKER][ITEM_COUNT] = {
        /*             -  bag blade armor boots lamp fan flask notes */
        /* worker   */ {0, 5, 1, 2, 4, 2, 0, 0, 0},
        /* scout    */ {0, 2, 0, 2, 5, 4, 1, 3, 2},
        /* soldier  */ {0, 0, 5, 4, 2, 1, 1, 3, 1},
        /* engineer */ {0, 2, 1, 2, 4, 1, 1, 3, 0},
        /* carrier  */ {0, 4, 0, 2, 5, 1, 1, 3, 1},
        /* medic    */ {0, 0, 0, 3, 4, 2, 2, 5, 2},
        /* slinger  */ {0, 0, 5, 3, 2, 4, 1, 3, 1},
        /* miner    */ {0, 5, 1, 2, 3, 1, 1, 4, 1},
    };
    if (!kind_is_unit(kind) || item <= ITEM_NONE || item >= ITEM_COUNT || quality < 0 || quality >= QUALITIES) {
        return 0;
    }
    return use[kind - UNIT_WORKER][item] * (NOTE_BASE + quality);
}

bool gear_wants(const Arena *a, int i)
{
    const Unit *u = &a->units[i];
    const int at = arena_find_at(a, u->x, u->y);
    return at >= 0 && gear_suits(u->kind, a->finds[at].item, a->finds[at].quality) > gear_suits(u->kind, u->item, u->quality);
}

/* --- on the ground --------------------------------------------------------------- */

int arena_find_at(const Arena *a, int x, int y)
{
    for (int i = 0; i < a->find_count; i++) {
        if (!a->finds[i].gone && a->finds[i].x == x && a->finds[i].y == y) {
            return i;
        }
    }
    return -1;
}

static int far_from_home(const Arena *a, const Find *f, Side side)
{
    return abs(f->x - a->colony[side].nest_x) + abs(f->y - a->colony[side].nest_y);
}

int arena_known_finds(const Arena *a, Side side, int out[ARENA_MAX_FINDS])
{
    int n = 0;
    for (int i = 0; i < a->find_count; i++) {
        if (!a->finds[i].known[side]) {
            continue;
        }
        int at = n++;
        for (; at > 0 && far_from_home(a, &a->finds[out[at - 1]], side) > far_from_home(a, &a->finds[i], side); at--) {
            out[at] = out[at - 1];
        }
        out[at] = i;
    }
    return n;
}

bool gear_place(Arena *a, Item item, int quality, int x, int y)
{
    if (a->find_count == ARENA_MAX_FINDS || a->tile[y][x] != TILE_FLOOR || arena_find_at(a, x, y) >= 0) {
        return false;
    }
    a->finds[a->find_count++] = (Find){.item = item, .quality = quality, .x = x, .y = y};
    return true;
}

/* On the cell, or beside it if something is there already. Else it is
 * lost. The rival's go round the other way, like the rest of its map. */
static void fall(Arena *a, const Unit *from, Item item, int quality, ArenaLog *log)
{
    static const int dx[] = {0, 0, 1, 0, -1};
    static const int dy[] = {0, -1, 0, 1, 0};
    for (int k = 0; k < (int)(sizeof dx / sizeof dx[0]); k++) {
        const int way = from->side == SIDE_RIVAL ? -1 : 1;
        const int x = from->x + way * dx[k];
        const int y = from->y + way * dy[k];
        if (arena_in_bounds(a, x, y) && gear_place(a, item, quality, x, y)) {
            arena_emit(log, (ArenaEvent){.kind = EV_FELL, .unit = -1, .other = (int)item, .x = x, .y = y, .value = quality, .side = SIDE_BUGS});
            return;
        }
    }
}

void gear_drop(Arena *a, Unit *u, ArenaLog *log)
{
    if (a->goal_kind != GOAL_RIVAL) {
        return;
    }
    if (u->item != ITEM_NONE) {
        fall(a, u, u->item, u->quality, log);
        u->item = ITEM_NONE;
        u->quality = 0;
    } else if (u->side == SIDE_BUGS && draw(a) % BUG_DROPS == 0) {
        const Item item = any_item(a);
        fall(a, u, item, (int)(draw(a) % 2), log);
    }
}

/* Half of them plain, one in twenty the best there is. */
static int draw_quality(Arena *a)
{
    const int n = (int)(draw(a) % 100);
    return n < 50 ? 0 : n < 80 ? 1 : n < 95 ? 2 : 3;
}

static int ways_out(const Arena *a, int x, int y)
{
    int n = 0;
    for (int d = 0; d < DIR_COUNT; d++) {
        n += a->tile[y + dir_dy(d)][x + dir_dx(d)] == TILE_FLOOR;
    }
    return n;
}

/* A cell worth the walk: far from both nests and, for the first tries,
 * in a corner that nobody crosses on the way to something else. */
static bool hidden(const Arena *a, bool reached[ARENA_MAX_H][ARENA_MAX_W], int x, int y, int tries)
{
    const int far = a->w / 3;
    for (int c = 0; c < COLONIES; c++) {
        if (abs(x - a->colony[c].nest_x) + abs(y - a->colony[c].nest_y) < far) {
            return false;
        }
    }
    const int mx = a->w - 1 - x;
    const int my = a->h - 1 - y;
    const bool room = a->tile[y][x] == TILE_FLOOR && a->tile[my][mx] == TILE_FLOOR && reached[y][x] && arena_unit_at(a, x, y) < 0 &&
                      arena_unit_at(a, mx, my) < 0 && arena_find_at(a, x, y) < 0 && arena_find_at(a, mx, my) < 0 && !task_marked(a, x, y);
    return room && (ways_out(a, x, y) <= 2 || tries > TRIES / 2);
}

static void scatter(Arena *a, int pairs)
{
    static bool reached[ARENA_MAX_H][ARENA_MAX_W];
    arena_flood(a, reached);
    for (int tries = 0; tries < TRIES && pairs > 0 && a->find_count + 2 <= ENOUGH; tries++) {
        const int x = 1 + (int)(draw(a) % (uint32_t)(a->w - 2));
        const int y = 1 + (int)(draw(a) % (uint32_t)(a->h - 2));
        if (hidden(a, reached, x, y, tries)) {
            const Item item = any_item(a);
            const int quality = draw_quality(a);
            gear_place(a, item, quality, x, y);
            gear_place(a, item, quality, a->w - 1 - x, a->h - 1 - y);
            pairs--;
        }
    }
}

void gear_begin(Arena *a)
{
    a->find_luck = (a->seed * 2654435761u) ^ 0x7f4a7c15u;
    a->find_luck = a->find_luck != 0 ? a->find_luck : 1;
    scatter(a, a->w <= 12 ? 2 : a->w <= 32 ? 4 : 8);
}

void gear_round(Arena *a)
{
    scatter(a, a->w <= 32 ? 1 : 2);
}

/* What was there when a work went up goes home with whoever builds it. */
void gear_built_over(Arena *a, int x, int y, Side side)
{
    const int i = arena_find_at(a, x, y);
    if (i >= 0) {
        a->colony[side].items[a->finds[i].item][a->finds[i].quality]++;
        a->finds[i].gone = true;
    }
}

/* --- taking and handing over -------------------------------------------------------- */

static void tell(const Unit *u, EventKind kind, Item item, int quality, int line, ArenaLog *log)
{
    ArenaEvent ev = unit_event(u, kind, quality, line);
    ev.other = (int)item;
    arena_emit(log, ev);
}

/* Who said yes to what lies under it changes one for the other. */
void gear_take(Arena *a, const TurnInput *in, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        const int at = arena_find_at(a, u->x, u->y);
        if (!in->takes[i] || !u->alive || !side_is_colony(u->side) || at < 0) {
            continue;
        }
        Find *f = &a->finds[at];
        const Item left = u->item;
        const int quality = u->quality;
        wear(a, u, f->item, f->quality);
        tell(u, EV_TOOK, f->item, f->quality, 0, log);
        if (left != ITEM_NONE) {
            f->item = left;
            f->quality = quality;
        } else {
            f->gone = true;
        }
    }
}

static int best_of(const Colony *c, Item item)
{
    int q = QUALITIES - 1;
    while (q >= 0 && c->items[item][q] == 0) {
        q--;
    }
    return q;
}

int arena_best_item(const Arena *a, Side side, Item item)
{
    return item > ITEM_NONE && item < ITEM_COUNT ? best_of(&a->colony[side], item) : -1;
}

/* The nest, or a finished workshop. */
static bool store_of_items(const Arena *a, Side side, int x, int y)
{
    const int b = arena_building_at(a, x, y);
    const bool shop = b >= 0 && a->buildings[b].side == side && a->buildings[b].kind == BUILD_WORKSHOP && a->buildings[b].work == 0;
    return shop || arena_nest_at(a, x, y) == (int)side;
}

ArenaRefusal gear_check_equip(const Arena *a, const Unit *u, Item item, int x, int y)
{
    if (item <= ITEM_NONE || item >= ITEM_COUNT) {
        return REFUSE_BAD_KIND;
    }
    if (!store_of_items(a, u->side, x, y)) {
        return REFUSE_NOT_NEST;
    }
    return best_of(&a->colony[u->side], item) < 0 ? REFUSE_NO_ITEM : REFUSE_NONE;
}

/* What it wore goes back to the nest. */
void gear_equip(Arena *a, Unit *u, Item item, int line, ArenaLog *log)
{
    Colony *c = &a->colony[u->side];
    const int quality = best_of(c, item);
    if (u->item != ITEM_NONE) {
        c->items[u->item][u->quality]++;
    }
    c->items[item][quality]--;
    wear(a, u, item, quality);
    tell(u, EV_EQUIPPED, item, quality, line, log);
}

ArenaRefusal gear_check_hand(const Arena *a, const Unit *u, int x, int y)
{
    const int o = arena_unit_at(a, x, y);
    if (u->item == ITEM_NONE) {
        return REFUSE_BARE;
    }
    return store_of_items(a, u->side, x, y) || (o >= 0 && a->units[o].side == u->side) ? REFUSE_NONE : REFUSE_NOBODY_THERE;
}

/* To the nest, or to an ally, who gives back what it wore. */
void gear_hand(Arena *a, Unit *u, int x, int y, int line, ArenaLog *log)
{
    const Item item = u->item;
    const int quality = u->quality;
    if (store_of_items(a, u->side, x, y)) {
        a->colony[u->side].items[item][quality]++;
        wear(a, u, ITEM_NONE, 0);
    } else {
        Unit *ally = &a->units[arena_unit_at(a, x, y)];
        wear(a, u, ally->item, ally->quality);
        wear(a, ally, item, quality);
    }
    tell(u, EV_HANDED, item, quality, line, log);
}

/* --- what each colony knows ------------------------------------------------------------ */

/* Seeing the cell settles it: what is there is known, and what is gone
 * is known to be gone. Until then a colony goes by what it last saw. */
void gear_spot(Arena *a, ArenaLog *log)
{
    int kept = 0;
    for (int i = 0; i < a->find_count; i++) {
        Find f = a->finds[i];
        f.gone = f.gone || a->tile[f.y][f.x] != TILE_FLOOR;
        for (int c = 0; c < COLONIES; c++) {
            if (!a->colony[c].visible[f.y][f.x]) {
                continue;
            }
            if (!f.gone && !f.known[c] && log != NULL) {
                arena_emit(log, (ArenaEvent){.kind = EV_FIND, .unit = -1, .other = (int)f.item, .x = f.x, .y = f.y,
                                             .value = f.quality, .side = (Side)c});
            }
            f.known[c] = !f.gone;
        }
        if (!f.gone || f.known[SIDE_COLONY] || f.known[SIDE_RIVAL]) {
            a->finds[kept++] = f;
        }
    }
    a->find_count = kept;
}
