#include "scenes/arena/picture.h"

#include <stdio.h>
#include <stdlib.h>

#include "scenes/arena/stock_view.h"
#include "scenes/arena/turn_fx.h"
#include "scenes/arena/ui.h"


/* What look() would tell the program. */
static CellLook look_api(const Arena *a, int x, int y)
{
    int v = a->colony[SIDE_COLONY].seen[y][x];
    char num[16];
    snprintf(num, sizeof num, "%2d", v);
    PaletteIndex color = v == TILE_UNKNOWN || v == TILE_FLOOR ? PAL_DIM : v == TILE_WALL ? PAL_PHOSPHOR : PAL_AMBER;
    return (CellLook){(uint32_t)(unsigned char)num[0], (uint32_t)(unsigned char)num[1], arena_ink(color), v > TILE_FLOOR ? WEIGHT_WALL : WEIGHT_FLOOR};
}

/* How much of a work is up: light, half and dark shades. */
static uint32_t work_shade(const Building *b)
{
    int total = kind_facts(b->kind)->cost;
    int third = total > 0 ? (total - b->work) * 3 / total : 0;
    return third <= 0 ? 0x2591 : third == 1 ? 0x2592 : 0x2593;
}

/* A building: its letter and its level, or how far the work on it went. */
static CellLook look_building(const Building *b, bool health)
{
    uint32_t mark = (uint32_t)('0' + (health ? b->hp / 10 % 10 : b->level));
    if (b->work > 0) {
        mark = work_shade(b);
    } else if (b->kind == BUILD_FENCE || b->kind == BUILD_PIPE) {
        mark = (uint32_t)kind_letter(b->kind);
    }
    PaletteIndex color = b->side != SIDE_COLONY ? PAL_FAULT : b->work > 0 ? PAL_DIM : PAL_AMBER;
    return (CellLook){(uint32_t)kind_letter(b->kind), mark, style_of(color, PAL_CIRCUIT, ATTR_NONE), WEIGHT_THING};
}

/* What can be gathered: its mark and, when asked, how much is left. */
static CellLook look_deposit(Matter m, int amount, bool counted)
{
    uint32_t shown = !counted ? ' ' : amount > 9 ? '+' : (uint32_t)('0' + amount);
    return (CellLook){stock_mark(m), shown, arena_ink(m == MAT_WOOD ? PAL_SIGNAL : PAL_AMBER), WEIGHT_CRUMBS};
}

static CellLook look_tile(const Arena *a, const Colony *c, int x, int y, BoardView view)
{
    int tile = c != NULL ? c->seen[y][x] : a->tile[y][x];
    bool visible = c == NULL || c->visible[y][x];
    int amount = a->amount[y][x];
    if (tile == TILE_FLOOR && x == a->target_x && y == a->target_y) {
        return (CellLook){'>', '<', arena_ink(PAL_AMBER), WEIGHT_MARK}; /* shown from the start: it is the goal */
    }
    switch (tile) {
    case TILE_UNKNOWN:
        return (CellLook){0x2591, 0x2591, arena_ink(PAL_CIRCUIT), WEIGHT_NONE};
    case TILE_WALL:
        return (CellLook){0x2593, 0x2593, arena_ink(PAL_PHOSPHOR), WEIGHT_WALL};
    case TILE_CRUMBS: return look_deposit(MAT_BYTES, amount, view == VIEW_RESOURCES && visible);
    case TILE_GROVE: return look_deposit(MAT_WOOD, amount, view == VIEW_RESOURCES && visible);
    case TILE_HEAP: return look_deposit(MAT_SCRAP, amount, view == VIEW_RESOURCES && visible);
    case TILE_NEST:
    case TILE_RIVAL_NEST: {
        bool rival = tile == TILE_RIVAL_NEST || (c == NULL && arena_rival_half(a, x, y));
        uint32_t stored = (uint32_t)('0' + a->colony[SIDE_COLONY].stored % 10);
        return (CellLook){0x2302, view == VIEW_RESOURCES && !rival ? stored : 0x2302, arena_ink(rival ? PAL_FAULT : PAL_SIGNAL), WEIGHT_MARK};
    }
    case TILE_BUILDING: {
        int b = arena_building_at(a, x, y);
        if (b >= 0 && visible) {
            return look_building(&a->buildings[b], view == VIEW_HEALTH);
        }
        return (CellLook){'?', ' ', arena_ink(PAL_DIM), WEIGHT_THING};
    }
    case TILE_CORRUPT:
        return (CellLook){'%', '&', style_of(PAL_FAULT, PAL_CIRCUIT, ATTR_NONE), WEIGHT_THING};
    default:
        return (CellLook){0xB7, ' ', arena_ink(visible ? PAL_PHOSPHOR : PAL_DIM), WEIGHT_FLOOR};
    }
}

const Unit *board_unit(const Arena *a, int x, int y)
{
    int u = arena_unit_at(a, x, y);
    if (u < 0 || (!a->colony[SIDE_COLONY].visible[y][x] && a->units[u].side != SIDE_COLONY)) {
        return NULL;
    }
    return &a->units[u];
}

TurnStage turn_stage(const ArenaSession *s, double *phase)
{
    double at = s->turn_progress * 3.0;
    TurnStage now = at < 1.0 ? STAGE_BITES : at < 2.0 ? STAGE_STEPS : at < 3.0 ? STAGE_CARGO : STAGE_SETTLED;
    *phase = now == STAGE_SETTLED ? 1.0 : at - (double)now;
    return now;
}

static uint32_t arrow(int dx, int dy)
{
    return dx > 0 ? 0x2192 : dx < 0 ? 0x2190 : dy > 0 ? 0x2193 : 0x2191; /* → ← ↓ ↑ */
}

/* Where a unit was before the turn; where it is if it did not walk. */
static void unit_from(const Match *m, int i, int *x, int *y)
{
    const Unit *u = &m->arena.units[i];
    bool walked = m->arena.turn > 0 && abs(m->from_x[i] - u->x) + abs(m->from_y[i] - u->y) == 1;
    *x = walked ? m->from_x[i] : u->x;
    *y = walked ? m->from_y[i] : u->y;
}

/* A rat is its class and its number; the player's letters are bright, the
 * rival's red. */
CellLook picture_unit(const Unit *u, bool followed, bool health)
{
    if (u->side == SIDE_BUGS) {
        return (CellLook){0x0436 /* ж */, ' ', arena_ink(PAL_FAULT), WEIGHT_UNIT};
    }
    Style st = u->side == SIDE_RIVAL ? arena_ink(PAL_FAULT) : followed ? arena_stamp(PAL_SIGNAL) : arena_ink(PAL_SIGNAL);
    uint32_t digit = (uint32_t)('0' + (health ? (u->hp > 9 ? 9 : u->hp) : u->id % 10));
    return (CellLook){(uint32_t)kind_letter(u->kind), digit, st, followed ? WEIGHT_MARK : WEIGHT_UNIT};
}

/* Half a cell at a time, where there are two characters for each: the body
 * between the cell it left and the one it enters. */
static void between_cells(CellLook *from, CellLook *to, const CellLook *body, int dx)
{
    from->left = dx > 0 ? ' ' : body->right;
    from->right = dx > 0 ? body->left : ' ';
    to->left = dx > 0 ? body->right : ' ';
    to->right = dx > 0 ? ' ' : body->left;
    from->style = to->style = body->style;
    from->weight = to->weight = body->weight;
}

static void place_units(const ArenaSession *s, const BoardLook *look, Picture *p)
{
    const Match *m = &s->match;
    const Arena *a = &m->arena;
    double phase;
    const TurnStage now = turn_stage(s, &phase);
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        bool rat = u->side == SIDE_COLONY;
        if (!u->alive || (!rat && !session_over(s) && !a->colony[SIDE_COLONY].visible[u->y][u->x])) {
            continue;
        }
        int x;
        int y;
        unit_from(m, i, &x, &y);
        const CellLook body = picture_unit(u, i == s->rat, look->view == VIEW_HEALTH);
        if ((x == u->x && y == u->y) || now == STAGE_BITES) {
            p->cells[y][x] = body;
        } else if (look->zoom == ZOOM_NEAR && now == STAGE_STEPS && phase < 0.5 && y == u->y) {
            between_cells(&p->cells[y][x], &p->cells[y][u->x], &body, u->x - x);
        } else {
            p->cells[y][x] = (CellLook){arrow(u->x - x, u->y - y), ' ', arena_ink(i == s->rat ? PAL_SIGNAL : PAL_DIM), WEIGHT_FLOOR};
            p->cells[u->y][u->x] = body;
        }
    }
}

/* Cells an enemy in sight can hurt on its next turn. */
static void mark_threats(const Arena *a, Picture *p)
{
    const Colony *c = &a->colony[SIDE_COLONY];
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            bool danger = false;
            for (int i = 0; i < a->unit_count && !danger; i++) {
                const Unit *u = &a->units[i];
                danger = u->alive && u->side != SIDE_COLONY && u->attack > 0 && c->visible[u->y][u->x] &&
                         abs(u->x - x) + abs(u->y - y) <= 2;
            }
            for (int i = 0; i < a->building_count && !danger; i++) {
                const Building *b = &a->buildings[i];
                danger = b->kind == BUILD_TOWER && b->side == SIDE_RIVAL && c->seen[b->y][b->x] == TILE_BUILDING &&
                         abs(b->x - x) + abs(b->y - y) < TOWER_RANGE + b->level;
            }
            if (danger && c->seen[y][x] != TILE_WALL) {
                p->cells[y][x].style = style_of(PAL_FAULT, PAL_CIRCUIT, ATTR_NONE);
            }
        }
    }
}

/* The marks of a run's task: the player's with their numbers, lit when
 * they are done; the rival's only where they are. A supply's number is
 * what is still to be brought. */
static void place_marks(const Arena *a, Picture *p)
{
    const Colony *c = &a->colony[SIDE_COLONY];
    const bool supply = a->task.kind == TASK_SUPPLY;
    for (int i = 0; i < a->task.marks; i++) {
        int x;
        int y;
        task_mark(a, SIDE_RIVAL, i, &x, &y);
        if (c->seen[y][x] == TILE_FLOOR) {
            p->cells[y][x] = (CellLook){'[', ']', arena_ink(PAL_FAULT), WEIGHT_THING};
        }
        task_mark(a, SIDE_COLONY, i, &x, &y);
        const int lit = c->run.lit[i];
        const bool done = c->run.solved > 0 || (supply ? lit >= a->task.value[i] : lit > 0);
        const int shown = supply && !done ? a->task.value[i] - lit : a->task.value[i];
        p->cells[y][x] = (CellLook){(uint32_t)('0' + shown / 10 % 10), (uint32_t)('0' + shown % 10),
                                    done ? arena_stamp(PAL_AMBER) : style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE), WEIGHT_MARK};
    }
}

/* The tiles that fell in the turn just played: a rain is learned by
 * looking at it. */
static void place_rain(const ArenaSession *s, Picture *p)
{
    const Arena *a = &s->match.arena;
    double phase;
    const TurnStage now = turn_stage(s, &phase);
    for (int y = 1; y < a->h - 1 && a->task.kind == TASK_RAIN && a->turn > 0; y++) {
        for (int x = 1; x < a->w - 1; x++) {
            CellLook *c = &p->cells[y][x];
            if (c->weight == WEIGHT_FLOOR && task_rains(a, SIDE_COLONY, x, y, a->turn - 1) && !arena_rival_half(a, x, y)) {
                const bool falling = now == STAGE_BITES || now == STAGE_STEPS;
                c->left = falling ? 0x25BC : 0x2591; /* ▼, then rubble */
                c->right = ' ';
                c->style = arena_ink(falling ? PAL_FAULT : PAL_DIM);
            }
        }
    }
}

/* What lies about: the colony's idea of it or, with no colony to ask,
 * the truth. A fine item shows how fine. */
static void place_finds(const Arena *a, const Colony *c, Picture *p)
{
    for (int i = 0; i < a->find_count; i++) {
        const Find *f = &a->finds[i];
        if (c != NULL ? !f->known[SIDE_COLONY] : f->gone) {
            continue;
        }
        const bool now = c == NULL || c->visible[f->y][f->x];
        p->cells[f->y][f->x] = (CellLook){0xA4 /* ¤ */, f->quality > 0 ? (uint32_t)('0' + f->quality) : ' ',
                                          style_of(now ? PAL_AMBER : PAL_DIM, PAL_CIRCUIT, ATTR_NONE), WEIGHT_THING};
    }
}

void picture_map(const Arena *a, Picture *p)
{
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            p->cells[y][x] = look_tile(a, NULL, x, y, VIEW_MAP);
        }
    }
    place_finds(a, NULL, p);
}

void picture_paint(const ArenaSession *s, const BoardLook *look, Picture *p)
{
    const Arena *a = &s->match.arena;
    const Colony *c = session_over(s) ? NULL : &a->colony[SIDE_COLONY];
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            p->cells[y][x] = look->view == VIEW_API ? look_api(a, x, y) : look_tile(a, c, x, y, look->view);
        }
    }
    if (look->view == VIEW_API) {
        return;
    }
    place_finds(a, c, p);
    if (a->run) {
        place_marks(a, p);
        place_rain(s, p);
    }
    place_units(s, look, p);
    turn_fx_draw(s, p);
    if (look->view == VIEW_THREAT) {
        mark_threats(a, p);
    }
}
