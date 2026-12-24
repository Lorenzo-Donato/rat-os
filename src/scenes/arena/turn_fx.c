#include "scenes/arena/turn_fx.h"

#include <stdlib.h>

#include "scenes/arena/ui.h"

/* An effect is drawn again every frame, from nothing but the turn's events
 * and how far its playback went: there is no state to keep. */

enum { REMAINS_TURNS = 5 };     /* how long a body or a ruin stays on the floor */

typedef struct {
    const ArenaSession *s;
    const Arena *a;
    Picture *p;
    TurnStage stage;
    double phase;               /* of the stage, 0 to 1 */
} Fx;

/* --- strokes ------------------------------------------------------------------ */

static CellLook *cell_at(const Fx *fx, int x, int y)
{
    return arena_in_bounds(fx->a, x, y) ? &fx->p->cells[y][x] : NULL;
}

/* Floor and crumbs take a spark; walls, rats, works and the fog do not. */
static bool takes_spark(const CellLook *c)
{
    return c != NULL && (c->weight == WEIGHT_FLOOR || c->weight == WEIGHT_CRUMBS);
}

/* A character in half a cell: hx counts halves from the left edge. */
static void spark(const Fx *fx, int hx, int y, uint32_t glyph, PaletteIndex color)
{
    CellLook *c = hx >= 0 ? cell_at(fx, hx / 2, y) : NULL;
    if (takes_spark(c)) {
        c->left = hx % 2 == 0 ? glyph : ' ';
        c->right = hx % 2 == 0 ? ' ' : glyph;
        c->style = arena_ink(color);
    }
}

static void fill(CellLook *c, uint32_t left, uint32_t right, Style st)
{
    *c = (CellLook){left, right, st, WEIGHT_MARK};
}

/* "+3", "-1", or "12" when there is no room for the sign. */
static void put_number(CellLook *c, char sign, int value, PaletteIndex color)
{
    uint32_t left = value > 9 ? (uint32_t)('0' + value / 10 % 10) : (uint32_t)(unsigned char)sign;
    fill(c, left, (uint32_t)('0' + value % 10), arena_stamp(color));
}

/* One of count frames, going through all of them times over in the stage. */
static int frame(const Fx *fx, int count, int times)
{
    int f = (int)(fx->phase * count * times);
    return f % count;
}

/* --- fighting ------------------------------------------------------------------- */

/* Two slashes, then the damage, which stays while the units start to walk. */
static void draw_hit(const Fx *fx, const ArenaEvent *ev, CellLook *c, double lands)
{
    if (fx->stage == STAGE_BITES && fx->phase < lands) {
        static const uint32_t slash[4][2] = {{0x2572, ' '}, {0x2572, 0x2572}, {' ', 0x2571}, {0x2571, 0x2571}};
        const uint32_t *f = slash[frame(fx, 4, 2)];
        fill(c, f[0], f[1], arena_ink(PAL_FAULT));
    } else if (fx->stage == STAGE_BITES || (fx->stage == STAGE_STEPS && fx->phase < 0.4)) {
        put_number(c, '-', ev->value, PAL_FAULT);
    } else {
        c->style = style_of(PAL_FAULT, PAL_CIRCUIT, ATTR_NONE);
    }
}

/* The tower that fired: the nearest one of that side within reach. */
static const Building *shooter(const Arena *a, const ArenaEvent *ev)
{
    const Building *best = NULL;
    int near = 0;
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        int dist = abs(b->x - ev->x) + abs(b->y - ev->y);
        bool fires = b->kind == BUILD_TOWER && b->side == ev->side && b->work == 0 && dist < TOWER_RANGE + b->level;
        if (fires && (best == NULL || dist < near)) {
            best = b;
            near = dist;
        }
    }
    return best;
}

static void draw_shot(const Fx *fx, const ArenaEvent *ev, CellLook *c)
{
    const double arrival = 0.6;
    const Building *from = shooter(fx->a, ev);
    if (fx->stage != STAGE_BITES || fx->phase >= arrival || from == NULL) {
        draw_hit(fx, ev, c, arrival);
        return;
    }
    double t = fx->phase / arrival;
    CellLook *tower = cell_at(fx, from->x, from->y);
    if (t < 0.3 && tower->weight == WEIGHT_THING) {
        tower->style = arena_stamp(PAL_AMBER); /* the flash */
    }
    for (int tail = 2; tail >= 0; tail--) {
        double at = t - tail * 0.12;
        if (at > 0.0) {
            int hx = (int)(from->x * 2 + (ev->x - from->x) * 2 * at + 0.5);
            int y = (int)(from->y + (ev->y - from->y) * at + 0.5);
            spark(fx, hx, y, tail == 0 ? 0x25CF : 0xB7, tail == 0 ? PAL_AMBER : PAL_FAULT);
        }
    }
}

/* Still there for the blow, then bursts and falls. */
static void draw_death(const Fx *fx, const ArenaEvent *ev, CellLook *c)
{
    if (fx->stage == STAGE_BITES && fx->phase < 0.6) {
        const Unit *u = arena_unit_by_id(fx->a, ev->unit);
        if (u != NULL) {
            *c = picture_unit(u, false, false);
            c->style = frame(fx, 2, 4) == 0 ? arena_stamp(PAL_FAULT) : arena_ink(PAL_FAULT);
        }
    } else if (fx->stage == STAGE_BITES) {
        fill(c, '*', '*', arena_stamp(PAL_FAULT));
        spark(fx, ev->x * 2 - 1, ev->y, '-', PAL_FAULT);
        spark(fx, ev->x * 2 + 2, ev->y, '-', PAL_FAULT);
    } else {
        fill(c, 0x2020, 0x2020, arena_ink(PAL_FAULT)); /* † */
    }
}

static void draw_ruin(const Fx *fx, CellLook *c)
{
    static const uint32_t falls[4][2] = {{0x2593, 0x2593}, {0x2593, 0x2592}, {0x2592, 0x2591}, {0x2591, 0x2591}};
    int f = fx->stage == STAGE_BITES ? frame(fx, 2, 1) : fx->stage == STAGE_STEPS ? 2 : 3;
    fill(c, falls[f][0], falls[f][1], f == 0 ? arena_stamp(PAL_FAULT) : arena_ink(PAL_FAULT));
}

/* What an earlier turn left on the floor, fainter as turns go by. */
static void draw_remains(const Fx *fx, const ArenaEvent *ev, int age)
{
    CellLook *c = cell_at(fx, ev->x, ev->y);
    if ((ev->kind != EV_DIED && ev->kind != EV_RUINED) || c == NULL || c->weight != WEIGHT_FLOOR) {
        return;
    }
    bool fresh = age <= 2;
    uint32_t glyph = ev->kind == EV_RUINED ? 0x2591 : fresh ? 0x2020 : ',';
    c->left = glyph;
    c->right = fresh ? '.' : ' ';
    c->style = arena_ink(fresh ? PAL_FAULT : PAL_DIM);
}

/* --- working --------------------------------------------------------------------- */

/* What changes hands lights up where it leaves and then where it lands. */
static void draw_crumb(const Fx *fx, CellLook *from, CellLook *to, int value)
{
    if (fx->stage == STAGE_CARGO) {
        if (fx->phase < 0.4) {
            from->style = arena_stamp(PAL_AMBER);
        } else {
            put_number(to, '+', value, PAL_AMBER);
        }
    } else if (fx->stage == STAGE_SETTLED) {
        to->style = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    }
}

static void draw_cargo(const Fx *fx, const ArenaEvent *ev, CellLook *c)
{
    const Unit *u = arena_unit_by_id(fx->a, ev->unit);
    CellLook *rat = u != NULL ? cell_at(fx, u->x, u->y) : NULL;
    rat = rat != NULL ? rat : c;
    if (ev->kind == EV_GATHERED) {
        draw_crumb(fx, c, rat, 1);
    } else {
        draw_crumb(fx, rat, c, ev->value);
    }
}

/* A ring of stars around something new. */
static void draw_burst(const Fx *fx, int x, int y, PaletteIndex color)
{
    if (fx->stage == STAGE_CARGO) {
        bool wide = fx->phase > 0.5;
        uint32_t glyph = wide ? 0xB7 : '*';
        spark(fx, x * 2 - 1 - wide, y, glyph, color);
        spark(fx, x * 2 + 2 + wide, y, glyph, color);
        spark(fx, x * 2 + wide, y - 1, glyph, color);
        spark(fx, x * 2 + !wide, y + 1, glyph, color);
    }
}

static void draw_finished(const Fx *fx, const ArenaEvent *ev, CellLook *c)
{
    draw_burst(fx, ev->x, ev->y, PAL_AMBER);
    if (fx->stage == STAGE_CARGO) {
        c->style = arena_stamp(frame(fx, 2, 2) == 0 ? PAL_AMBER : PAL_SIGNAL);
    } else {
        c->style = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    }
}

static void draw_mended(const Fx *fx, const ArenaEvent *ev, CellLook *c)
{
    if (fx->stage == STAGE_CARGO) {
        put_number(c, '+', ev->value, PAL_SIGNAL);
    } else {
        c->style = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    }
}

static void draw_dug(const Fx *fx, CellLook *c)
{
    static const uint32_t rubble[3] = {0x2593, 0x2592, 0x2591};
    if (fx->stage != STAGE_SETTLED) {
        uint32_t g = rubble[fx->stage == STAGE_CARGO ? 2 : fx->stage];
        fill(c, g, g, arena_ink(PAL_AMBER));
    } else {
        c->style = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    }
}

/* The hammer goes on over every work in sight that a rat is raising. */
static void draw_hammers(const Fx *fx)
{
    static const uint32_t hammer[4] = {0x2571, '-', 0x2572, '*'};
    const Arena *a = fx->a;
    if (a->turn == 0 || fx->stage == STAGE_BITES || fx->stage == STAGE_SETTLED) {
        return;
    }
    const TurnInput *in = &fx->s->match.inputs[a->turn - 1];
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        const Intent *act = &in->intents[i];
        if (!u->alive || act->kind != ACT_BUILD || act->dir < 0 || act->dir >= DIR_COUNT) {
            continue;
        }
        int x = u->x + dir_dx(act->dir);
        int y = u->y + dir_dy(act->dir);
        int b = arena_building_at(a, x, y);
        CellLook *c = cell_at(fx, x, y);
        if (b >= 0 && a->buildings[b].work > 0 && c->weight == WEIGHT_THING) {
            c->right = hammer[frame(fx, 4, 1)];
            c->style = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
        }
    }
}

/* --- the whole map -------------------------------------------------------------- */

/* A spell runs out from the nest as a ring. */
static void draw_spell(const Fx *fx, const ArenaEvent *ev)
{
    if (fx->stage == STAGE_SETTLED) {
        return;
    }
    int r = 1 + (int)(((double)fx->stage + fx->phase) * 3.0);
    PaletteIndex color = ev->side == SIDE_RIVAL ? PAL_FAULT : PAL_SIGNAL;
    for (int dy = -r; dy <= r; dy++) {
        int dx = r - abs(dy);
        spark(fx, (ev->x - dx) * 2, ev->y + dy, '*', color);
        spark(fx, (ev->x + dx) * 2 + 1, ev->y + dy, '*', color);
    }
}

/* The map is never again what it was: a bar of light crosses it. */
static void draw_round(const Fx *fx)
{
    if (fx->stage == STAGE_SETTLED) {
        return;
    }
    int x = (int)(((double)fx->stage + fx->phase) / 3.0 * fx->a->w);
    for (int y = 0; y < fx->a->h; y++) {
        CellLook *c = cell_at(fx, x, y);
        if (c != NULL) {
            c->style = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
        }
    }
}

/* --- the turn --------------------------------------------------------------------- */

static void draw_refused(const Fx *fx, CellLook *c)
{
    if (fx->stage == STAGE_STEPS && c->weight == WEIGHT_UNIT) {
        c->right = '!';
    }
    c->style = arena_stamp(PAL_FAULT);
}

/* A mark lights up, or goes out with all the others. */
static void draw_mark(const Fx *fx, const ArenaEvent *ev, CellLook *c)
{
    draw_burst(fx, ev->x, ev->y, PAL_AMBER);
    if (fx->stage != STAGE_SETTLED) {
        c->style = arena_stamp(frame(fx, 2, 2) == 0 ? PAL_AMBER : PAL_SIGNAL);
    }
}

static void draw_slip(const Fx *fx, CellLook *c)
{
    if (fx->stage != STAGE_SETTLED && frame(fx, 2, 3) == 0) {
        fill(c, 'X', 'X', arena_stamp(PAL_FAULT));
    } else {
        c->style = arena_stamp(PAL_FAULT);
    }
}

static void draw_event(const Fx *fx, const ArenaEvent *ev)
{
    if (ev->kind == EV_ROUND) {
        draw_round(fx);
        return;
    }
    CellLook *c = cell_at(fx, ev->x, ev->y);
    if (c == NULL) {
        return;
    }
    switch (ev->kind) {
    case EV_BITE:
    case EV_STRUCK:
    case EV_EATEN: draw_hit(fx, ev, c, 0.45); break;
    case EV_SHOT: draw_shot(fx, ev, c); break;
    case EV_DIED: draw_death(fx, ev, c); break;
    case EV_SALVAGED:
    case EV_RUINED: draw_ruin(fx, c); break;
    case EV_GATHERED:
    case EV_GAVE:
    case EV_DELIVERED: draw_cargo(fx, ev, c); break;
    case EV_RECRUITED:
    case EV_TRAINED:
    case EV_CRAFTED:
    case EV_EQUIPPED:
    case EV_TOOK:
    case EV_HANDED:
    case EV_BUILT: draw_finished(fx, ev, c); break;
    case EV_DUG: draw_dug(fx, c); break;
    case EV_FELL:
    case EV_FIND:
    case EV_TRAP_SEEN:
        if (fx->stage == STAGE_CARGO) {
            c->style = arena_stamp(PAL_AMBER);
        }
        break;
    case EV_PROOF:
    case EV_MARK: draw_mark(fx, ev, c); break;
    case EV_SLIP: draw_slip(fx, c); break;
    case EV_TILE:
    case EV_SPRUNG: draw_hit(fx, ev, c, 0.45); break;
    case EV_SOLVED:
    case EV_ADOPTED:
    case EV_MONUMENT:
    case EV_CAST: draw_spell(fx, ev); break;
    case EV_FED:
    case EV_HEALED:
    case EV_REINFORCED:
    case EV_REPAIRED: draw_mended(fx, ev, c); break;
    case EV_BUILD_STARTED:
    case EV_CLEANED: c->style = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE); break;
    case EV_OVERHEATED:
        c->right = 0x2248; /* smoke */
        c->style = arena_stamp(PAL_AMBER);
        break;
    case EV_INVALID:
    case EV_BLOCKED:
    case EV_COLLISION: draw_refused(fx, c); break;
    default: break;
    }
}

void turn_fx_draw(const ArenaSession *s, Picture *p)
{
    const Match *m = &s->match;
    Fx fx = {.s = s, .a = &m->arena, .p = p};
    fx.stage = turn_stage(s, &fx.phase);
    const int turn = m->arena.turn;
    const int newest = match_events_kept(m) - 1;
    for (int i = newest; i >= 0 && match_event(m, i)->turn > turn - REMAINS_TURNS; i--) {
        if (match_event(m, i)->turn < turn) {
            draw_remains(&fx, &match_event(m, i)->ev, turn - match_event(m, i)->turn);
        }
    }
    draw_hammers(&fx);
    for (int i = newest; i >= 0 && match_event(m, i)->turn >= turn; i--) {
        if (match_event(m, i)->turn == turn) {
            draw_event(&fx, &match_event(m, i)->ev);
        }
    }
}
