#include "scenes/arena/board.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/fields.h"
#include "core/i18n.h"
#include "core/trail.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/ui.h"
#include "scenes/code_line.h"

/* --- cells -------------------------------------------------------------------- */

typedef struct {
    uint32_t left, right;   /* two characters per cell keep the board square-ish */
    Style style;
    int weight;             /* which cell stands for a block of them, far away */
} CellLook;

enum { WEIGHT_NONE, WEIGHT_FLOOR, WEIGHT_WALL, WEIGHT_CRUMBS, WEIGHT_THING, WEIGHT_UNIT, WEIGHT_MARK };

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

static Style stamp(PaletteIndex color)
{
    return style_of(PAL_BG, color, ATTR_NONE);
}

/* What look() would tell the program. */
static CellLook look_api(const Arena *a, int x, int y)
{
    int v = a->colony[SIDE_COLONY].seen[y][x];
    char num[16];
    snprintf(num, sizeof num, "%2d", v);
    PaletteIndex color = v == TILE_UNKNOWN || v == TILE_FLOOR ? PAL_DIM : v == TILE_WALL ? PAL_PHOSPHOR : PAL_AMBER;
    return (CellLook){(uint32_t)(unsigned char)num[0], (uint32_t)(unsigned char)num[1], ink(color), v > TILE_FLOOR ? WEIGHT_WALL : WEIGHT_FLOOR};
}

/* A building: its letter and its level, dim while it is not ready. */
static CellLook look_building(const Building *b, bool health)
{
    static const char letters[BUILD_END] = {'?', 'A', 'F', 'T', 'Q', 'L', 'R', '#', 'E', '='};
    bool ours = b->side == SIDE_COLONY;
    char level = b->kind == BUILD_FENCE ? '#' : b->kind == BUILD_PIPE && b->work == 0 ? '=' : b->work > 0 ? '~' : (char)('0' + (health ? b->hp / 10 % 10 : b->level));
    PaletteIndex color = !ours ? PAL_FAULT : b->work > 0 ? PAL_DIM : PAL_AMBER;
    return (CellLook){(uint32_t)letters[b->kind], (uint32_t)level, style_of(color, PAL_CIRCUIT, ATTR_NONE), WEIGHT_THING};
}

static CellLook look_tile(const Arena *a, const Colony *c, int x, int y, BoardView view)
{
    int tile = c != NULL ? c->seen[y][x] : a->tile[y][x];
    bool visible = c == NULL || c->visible[y][x];
    int amount = a->amount[y][x];
    if (x == a->target_x && y == a->target_y) {
        return (CellLook){'>', '<', ink(PAL_AMBER), WEIGHT_MARK}; /* shown from the start: it is the goal */
    }
    switch (tile) {
    case TILE_UNKNOWN:
        return (CellLook){0x2591, 0x2591, ink(PAL_CIRCUIT), WEIGHT_NONE};
    case TILE_WALL:
        return (CellLook){0x2593, 0x2593, ink(PAL_PHOSPHOR), WEIGHT_WALL};
    case TILE_CRUMBS: {
        uint32_t shown = view != VIEW_RESOURCES || !visible ? ' ' : amount > 9 ? '+' : (uint32_t)('0' + amount);
        return (CellLook){0x2666, shown, ink(PAL_AMBER), WEIGHT_CRUMBS};
    }
    case TILE_NEST:
    case TILE_RIVAL_NEST: {
        bool rival = tile == TILE_RIVAL_NEST || (c == NULL && arena_rival_half(a, x, y));
        uint32_t stored = (uint32_t)('0' + a->colony[SIDE_COLONY].stored % 10);
        return (CellLook){0x2302, view == VIEW_RESOURCES && !rival ? stored : 0x2302, ink(rival ? PAL_FAULT : PAL_SIGNAL), WEIGHT_MARK};
    }
    case TILE_BUILDING: {
        int b = arena_building_at(a, x, y);
        if (b >= 0 && visible) {
            return look_building(&a->buildings[b], view == VIEW_HEALTH);
        }
        return (CellLook){'?', ' ', ink(PAL_DIM), WEIGHT_THING};
    }
    case TILE_CORRUPT:
        return (CellLook){'%', '&', style_of(PAL_FAULT, PAL_CIRCUIT, ATTR_NONE), WEIGHT_THING};
    default:
        return (CellLook){0xB7, ' ', ink(visible ? PAL_PHOSPHOR : PAL_DIM), WEIGHT_FLOOR};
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

/* --- the last turn -------------------------------------------------------------- */

/* The order of the rules. Everything is over at STAGE_SETTLED. */
typedef enum { STAGE_BITES, STAGE_STEPS, STAGE_CARGO, STAGE_SETTLED } TurnStage;

static TurnStage stage_now(const ArenaSession *s)
{
    double p = s->turn_progress;
    return p < 0.34 ? STAGE_BITES : p < 0.67 ? STAGE_STEPS : p < 1.0 ? STAGE_CARGO : STAGE_SETTLED;
}

static uint32_t arrow(int dx, int dy)
{
    return dx > 0 ? 0x2192 : dx < 0 ? 0x2190 : dy > 0 ? 0x2193 : 0x2191; /* → ← ↓ ↑ */
}

typedef struct {
    CellLook cells[ARENA_MAX_H][ARENA_MAX_W];
} Picture;

/* "+3" or "-1" over a cell. */
static void put_number(CellLook *c, char sign, int value, Style st)
{
    *c = (CellLook){(uint32_t)(unsigned char)sign, (uint32_t)('0' + value % 10), st, WEIGHT_MARK};
}

static void mark_event(const ArenaSession *s, const ArenaEvent *ev, TurnStage now, Picture *p)
{
    const Arena *a = &s->match.arena;
    if (!arena_in_bounds(a, ev->x, ev->y)) {
        return;
    }
    CellLook *c = &p->cells[ev->y][ev->x];
    switch (ev->kind) {
    case EV_BITE:
    case EV_SHOT:
    case EV_STRUCK:
        if (now == STAGE_BITES) {
            put_number(c, '-', ev->value, stamp(PAL_FAULT));
        } else {
            c->style = style_of(PAL_FAULT, PAL_CIRCUIT, ATTR_NONE);
        }
        break;
    case EV_GATHERED:
    case EV_DELIVERED:
        if (now == STAGE_CARGO) {
            put_number(c, '+', ev->kind == EV_GATHERED ? 1 : ev->value, stamp(PAL_AMBER));
        } else if (now == STAGE_SETTLED) {
            c->style = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
        }
        break;
    case EV_BUILD_STARTED:
    case EV_BUILT:
    case EV_DUG:
    case EV_HEALED:
    case EV_REPAIRED:
    case EV_RECRUITED:
        c->style = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
        break;
    case EV_INVALID:
    case EV_BLOCKED:
    case EV_COLLISION:
        c->style = stamp(PAL_FAULT);
        break;
    case EV_DIED:
        *c = (CellLook){'x', 'x', now == STAGE_BITES ? stamp(PAL_FAULT) : ink(PAL_FAULT), WEIGHT_MARK};
        break;
    default:
        break;
    }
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
static CellLook look_unit(const Unit *u, bool followed, bool health)
{
    static const char letters[KIND_END] = {[UNIT_WORKER] = 'r', [UNIT_SCOUT] = 'b', [UNIT_SOLDIER] = 's',
                                           [UNIT_ENGINEER] = 'e', [UNIT_CARRIER] = 'c', [UNIT_MEDIC] = 'm'};
    if (u->side == SIDE_BUGS) {
        return (CellLook){0x0436 /* ж */, ' ', ink(PAL_FAULT), WEIGHT_UNIT};
    }
    Style st = u->side == SIDE_RIVAL ? ink(PAL_FAULT) : followed ? stamp(PAL_SIGNAL) : ink(PAL_SIGNAL);
    uint32_t digit = (uint32_t)('0' + (health ? (u->hp > 9 ? 9 : u->hp) : u->id % 10));
    return (CellLook){(uint32_t)letters[u->kind], digit, st, followed ? WEIGHT_MARK : WEIGHT_UNIT};
}

static void place_units(const ArenaSession *s, TurnStage now, bool health, Picture *p)
{
    const Match *m = &s->match;
    const Arena *a = &m->arena;
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        bool rat = u->side == SIDE_COLONY;
        if (!u->alive || (!rat && !session_over(s) && !a->colony[SIDE_COLONY].visible[u->y][u->x])) {
            continue;
        }
        int x;
        int y;
        unit_from(m, i, &x, &y);
        bool walked = x != u->x || y != u->y;
        if (walked && now != STAGE_BITES) {
            p->cells[y][x] = (CellLook){arrow(u->x - x, u->y - y), ' ', ink(i == s->rat ? PAL_SIGNAL : PAL_DIM), WEIGHT_FLOOR};
            x = u->x;
            y = u->y;
        }
        p->cells[y][x] = look_unit(u, i == s->rat, health);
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

/* The map, the units on their way and what the last turn did. */
static void paint(const ArenaSession *s, BoardView view, Picture *p)
{
    const Match *m = &s->match;
    const Arena *a = &m->arena;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            p->cells[y][x] = view == VIEW_API ? look_api(a, x, y) : look_tile(a, session_over(s) ? NULL : &a->colony[SIDE_COLONY], x, y, view);
        }
    }
    if (view == VIEW_API) {
        return;
    }
    TurnStage now = stage_now(s);
    place_units(s, now, view == VIEW_HEALTH, p);
    for (int i = match_events_kept(m) - 1; i >= 0 && match_event(m, i)->turn >= a->turn; i--) {
        if (match_event(m, i)->turn == a->turn) {
            mark_event(s, &match_event(m, i)->ev, now, p);
        }
    }
    if (view == VIEW_THREAT) {
        mark_threats(a, p);
    }
}

/* --- camera --------------------------------------------------------------------------- */

/* Which cells a window shows, and how. */
typedef struct {
    int x, y, cols, rows;   /* the inside of the window, in characters */
    int wide, tall;         /* cells in a character; wide 0: two characters a cell */
    int ox, oy;             /* the first cell */
    int cells_x, cells_y;   /* how many fit */
} BoardCamera;

static int clamp_origin(int center, int shown, int size)
{
    int o = center - shown / 2;
    o = o > size - shown ? size - shown : o;
    return o < 0 ? 0 : o;
}

static BoardCamera aim(const Arena *a, Zoom zoom, int cx, int cy, int x, int y, int cols, int rows)
{
    BoardCamera c = {.x = x, .y = y, .cols = cols, .rows = rows, .wide = zoom == ZOOM_NEAR ? 0 : 1, .tall = 1};
    if (zoom == ZOOM_WHOLE) {
        c.wide = (a->w + cols - 1) / cols;
        c.tall = (a->h + rows - 1) / rows;
        c.wide = a->w * 2 <= cols && c.tall == 1 ? 0 : c.wide; /* room to spare: show it near */
    }
    c.cells_x = c.wide == 0 ? cols / 2 : cols * c.wide;
    c.cells_y = rows * c.tall;
    c.ox = clamp_origin(cx, c.cells_x, a->w);
    c.oy = clamp_origin(cy, c.cells_y, a->h);
    return c;
}

/* The cell that matters most in the block a character stands for. */
static CellLook heaviest(const Arena *a, const Picture *p, const BoardCamera *c, int x, int y)
{
    CellLook best = {' ', ' ', {0, 0, 0}, -1};
    for (int dy = 0; dy < c->tall; dy++) {
        for (int dx = 0; dx < c->wide; dx++) {
            if (arena_in_bounds(a, x + dx, y + dy) && p->cells[y + dy][x + dx].weight > best.weight) {
                best = p->cells[y + dy][x + dx];
            }
        }
    }
    return best;
}

static void show_cells(const Arena *a, const Picture *p, const BoardCamera *c, const BoardLook *look, Grid *g)
{
    int across = c->wide == 0 ? 1 : c->wide;
    for (int y = c->oy; y < a->h && y < c->oy + c->cells_y; y += c->tall) {
        for (int x = c->ox; x < a->w && x < c->ox + c->cells_x; x += across) {
            CellLook cell = c->wide == 0 ? p->cells[y][x] : heaviest(a, p, c, x, y);
            bool here = look->cursor && look->cur_x / across == x / across && look->cur_y / c->tall == y / c->tall;
            if (here && cell.style.bg == PAL_BG) {
                cell.style.bg = PAL_CIRCUIT;
            }
            int sx = c->x + (x - c->ox) * (c->wide == 0 ? 2 : 1) / across;
            int sy = c->y + (y - c->oy) / c->tall;
            grid_put(g, sx, sy, cell.left, cell.style);
            if (c->wide == 0) {
                grid_put(g, sx + 1, sy, cell.right, cell.style);
            }
        }
    }
}

/* Coordinates along two sides; a digit per column keeps them apart. */
static void show_rulers(const Arena *a, const BoardCamera *c, const BoardLook *look, Grid *g)
{
    const Style *st = arena_styles();
    int step = c->wide == 0 ? 2 : 1;
    char n[16];
    for (int x = c->ox; x < a->w && x < c->ox + c->cells_x; x++) {
        bool here = look->cursor && x == look->cur_x;
        snprintf(n, sizeof n, "%d", x % 10);
        if (c->wide == 0 || x % 5 == 0 || here) {
            grid_print(g, c->x + (x - c->ox) * step, c->y - 1, n, st[here ? ST_TEXT : ST_DIM]);
        }
    }
    for (int y = c->oy; y < a->h && y < c->oy + c->cells_y; y++) {
        snprintf(n, sizeof n, "%2d", y);
        grid_print(g, c->x - 3, c->y + y - c->oy, n, st[look->cursor && y == look->cur_y ? ST_TEXT : ST_DIM]);
    }
}

static Picture picture;

/* Where the camera looks: the cursor, or the rat followed. */
static void focus_of(const ArenaSession *s, const BoardLook *look, int *x, int *y)
{
    const Unit *u = &s->match.arena.units[s->rat];
    *x = look->cursor ? look->cur_x : u->x;
    *y = look->cursor ? look->cur_y : u->y;
}

void board_draw_in(const ArenaSession *s, Grid *g, const BoardLook *look, int x, int y, int w, int h)
{
    static const StrId views[] = {S_AR_VIEW_MAP, S_AR_VIEW_API, S_AR_VIEW_RES, S_AR_VIEW_THREAT, S_AR_VIEW_HEALTH};
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const char *title = look->view == VIEW_MAP ? field_at(s->field)->title[i18n_lang()] : tr(views[look->view]);
    grid_window(g, x, y, w, h, title, BOX_SINGLE, st[ST_FRAME]);
    paint(s, look->view, &picture);
    int cx;
    int cy;
    focus_of(s, look, &cx, &cy);
    bool rulers = look->zoom != ZOOM_WHOLE;
    BoardCamera c = rulers ? aim(a, look->zoom, cx, cy, x + 4, y + 2, w - 5, h - 3)
                      : aim(a, look->zoom, cx, cy, x + 1, y + 1, w - 2, h - 2);
    if (rulers) {
        show_rulers(a, &c, look, g);
    }
    show_cells(a, &picture, &c, look, g);
}

void board_draw_minimap(const ArenaSession *s, Grid *g, const BoardLook *look, int x, int y, int w, int h)
{
    BoardLook whole = *look;
    whole.zoom = ZOOM_WHOLE;
    whole.view = VIEW_MAP;
    grid_window(g, x, y, w, h, tr(S_AR_WIN_MINIMAP), BOX_SINGLE, arena_styles()[ST_DIM]);
    paint(s, VIEW_MAP, &picture);
    BoardCamera c = aim(&s->match.arena, ZOOM_WHOLE, 0, 0, x + 1, y + 1, w - 2, h - 2);
    show_cells(&s->match.arena, &picture, &c, &whole, g);
}

void board_draw_preview(const Arena *a, Grid *g, int x, int y, int w, int h)
{
    char title[32];
    snprintf(title, sizeof title, "%d x %d", a->w, a->h);
    grid_window(g, x, y, w, h, title, BOX_SINGLE, arena_styles()[ST_DIM]);
    for (int cy = 0; cy < a->h; cy++) {
        for (int cx = 0; cx < a->w; cx++) {
            picture.cells[cy][cx] = look_tile(a, NULL, cx, cy, VIEW_MAP);
        }
    }
    BoardLook look = {VIEW_MAP, ZOOM_WHOLE, false, 0, 0};
    BoardCamera c = aim(a, ZOOM_WHOLE, 0, 0, x + 1, y + 1, w - 2, h - 2);
    show_cells(a, &picture, &c, &look, g);
}

/* The operations and their colors, on the bottom border. */
static void draw_legend(Grid *g)
{
    static const struct {
        const char *name;
        Highlight tone;
    } ops[] = {{"move", HL_MOVE}, {"gather", HL_CARGO}, {"drop", HL_CARGO}, {"attack", HL_FIGHT}};
    int x = BOARD_X + 2;
    for (int i = 0; i < 4; i++) {
        x += grid_print(g, x, BOARD_Y + BOARD_H - 1, ops[i].name, code_style(ops[i].tone, PAL_BG)) + 1;
    }
}

void board_draw(const ArenaSession *s, Grid *g, const BoardLook *look)
{
    board_draw_in(s, g, look, BOARD_X, BOARD_Y, BOARD_W, BOARD_H);
    draw_legend(g);
}

/* --- objective --------------------------------------------------------------------- */

void objective_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const ArenaField *f = field_at(s->field);
    const Arena *a = &s->match.arena;
    Lang lang = i18n_lang();
    char line[300];
    int stage = trail_of(STAGE_FIELD, s->field);
    snprintf(line, sizeof line, tr(S_AR_WIN_GOAL), stage + 1, trail_count());
    grid_window(g, x, y, w, h, line, BOX_SINGLE, st[ST_FRAME]);
    int last = y + h - 2;
    int row = y + 1;
    row += grid_print_wrapped(g, x + 2, row, w - 4, last - row, f->brief[lang], st[ST_TEXT]);
    if (row < last) {
        bool stuck = s->defeats > 0 && a->outcome != OUTCOME_WON;
        snprintf(line, sizeof line, tr(stuck ? S_AR_HINT : S_STUDIO_IDEA), stuck ? f->hint[lang] : trail_idea(stage));
        grid_print_wrapped(g, x + 2, row, w - 4, last - row, line, st[ST_WARM]);
    }
    snprintf(line, sizeof line, tr(S_AR_PROGRESS), arena_progress(a), a->goal, a->turn, a->max_turns);
    grid_print_n(g, x + 2, last, line, w - 4, st[a->outcome == OUTCOME_WON ? ST_TEXT : ST_DIM]);
}

/* --- battle ------------------------------------------------------------------------- */

static void foe_line(const ArenaSession *s, char *out, size_t size)
{
    const Colony *home = &s->match.arena.colony[SIDE_COLONY];
    const Colony *rival = &s->match.arena.colony[SIDE_RIVAL];
    if (session_over(s) || home->visible[rival->nest_y][rival->nest_x]) {
        snprintf(out, size, tr(S_BT_FOE_SEEN), s->foe_name, rival->nest_hp > 0 ? rival->nest_hp : 0, NEST_HP);
    } else {
        snprintf(out, size, tr(S_BT_FOE_HIDDEN), s->foe_name);
    }
}

void battle_small_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    char line[200];
    snprintf(line, sizeof line, tr(S_BT_SMALL_TITLE), a->turn, a->max_turns);
    grid_window(g, x, y, w, h, line, BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_BT_SMALL_1), c->stored, arena_score(a, SIDE_COLONY));
    grid_print_n(g, x + 2, y + 1, line, w - 3, st[ST_WARM]);
    snprintf(line, sizeof line, tr(S_BT_SMALL_2), c->nest_hp > 0 ? c->nest_hp : 0, NEST_HP, arena_population(a, SIDE_COLONY),
             arena_population_max(a, SIDE_COLONY));
    grid_print_n(g, x + 2, y + 2, line, w - 3, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_BT_SMALL_3), arena_upkeep(a, SIDE_COLONY), c->debt);
    grid_print_n(g, x + 2, y + 3, line, w - 3, st[c->debt > 0 ? ST_FAULT : ST_DIM]);
    if (a->round_every > 0) {
        snprintf(line, sizeof line, tr(S_RD_SMALL), round_name(a->now), arena_round_left(a));
        grid_print_n(g, x + 2, y + 4, line, w - 3, st[ST_WARM]);
    }
    foe_line(s, line, sizeof line);
    grid_print_wrapped(g, x + 2, y + 5, w - 3, h - 6, line, st[ST_DIM]);
}

void battle_state_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    char line[200];
    snprintf(line, sizeof line, tr(S_BT_WIN_STATE), a->turn, a->max_turns);
    grid_window(g, x, y, w, h, line, BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_BT_STATE_1), c->stored, arena_score(a, SIDE_COLONY), c->nest_hp > 0 ? c->nest_hp : 0, NEST_HP);
    grid_print_n(g, x + 2, y + 1, line, w - 4, st[ST_WARM]);
    snprintf(line, sizeof line, tr(S_BT_STATE_2), arena_population(a, SIDE_COLONY), arena_population_max(a, SIDE_COLONY),
             arena_upkeep(a, SIDE_COLONY), UPKEEP_EVERY);
    grid_print_n(g, x + 2, y + 2, line, w - 4, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_BT_STATE_3), bot_budget(a, SIDE_COLONY), c->debt);
    grid_print_n(g, x + 2, y + 3, line, w - 4, st[c->debt > 0 ? ST_FAULT : ST_DIM]);
    foe_line(s, line, sizeof line);
    grid_print_n(g, x + 2, y + 4, line, w - 4, st[ST_DIM]);
    round_line(s, line, sizeof line);
    grid_print_n(g, x + 2, y + 5, line, w - 4, st[ST_WARM]);
    if (h > 7) {
        int none = snprintf(line, sizeof line, "%s", tr(S_BT_WORKS));
        int n = none;
        for (int k = BUILD_STORE; k < BUILD_END && n < (int)sizeof line - 40; k++) {
            int count = arena_count(a, SIDE_COLONY, (Kind)k);
            n += count > 0 ? snprintf(line + n, sizeof line - (size_t)n, "  %s %d", kind_name((Kind)k), count) : 0;
        }
        if (n > none) {
            grid_print_n(g, x + 2, y + 6, line, w - 4, st[ST_DIM]);
        }
    }
}

/* --- lens --------------------------------------------------------------------------- */

static void draw_rehearsal(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    char title[64];
    snprintf(title, sizeof title, tr(S_AR_WIN_HAND), s->match.arena.units[s->rat].id);
    grid_window(g, x, y, w, h, title, BOX_SINGLE, st[ST_WARM]);
    int rows = h - 2;
    if (s->hand_count == 0) {
        grid_print_wrapped(g, x + 2, y + 1, w - 4, rows, tr(S_AR_HAND_HELP), st[ST_TEXT]);
        return;
    }
    int shown = s->hand_count < HAND_CALLS ? s->hand_count : HAND_CALLS;
    shown = shown < rows ? shown : rows;
    for (int i = 0; i < shown; i++) {
        const Intent *in = &s->hand[(s->hand_count - shown + i) % HAND_CALLS];
        char call[40];
        char line[48];
        arena_intent_text(in, call, sizeof call);
        snprintf(line, sizeof line, "%s;", call);
        bool newest = i == shown - 1;
        int n = grid_print(g, x + 2, y + 1 + i, line, newest ? stamp(arena_op_color(in->kind)) : ink(arena_op_color(in->kind)));
        if (newest) {
            grid_print_n(g, x + 4 + n, y + 1 + i, tr(S_AR_HAND_THIS), w - 6 - n, st[ST_DIM]);
        }
    }
}

static const char *next_line(const char *p)
{
    p = strchr(p, '\n');
    return p != NULL ? p + 1 : NULL;
}

void lens_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    if (s->by_hand) {
        draw_rehearsal(s, g, x, y, w, h);
        return;
    }
    const Style *st = arena_styles();
    const BotReport *r = &s->match.reports[s->rat];
    int action = r->failed ? r->error.line : r->intent.line;
    int file = r->acted_in;
    const char *path = r->error.file;
    const char *text = r->failed ? bot_source(&s->bot, path, &file) : bot_source_at(&s->bot, file, &path);
    char title[96 + WT_PATH_BYTES];
    char call[40];
    arena_intent_text(&r->intent, call, sizeof call);
    bool acted = text != NULL && action > 0;
    snprintf(title, sizeof title, tr(S_AR_WIN_LENS), s->match.arena.units[s->rat].id, r->failed ? tr(S_AR_ERR) : call,
             acted ? " · " : "", acted ? path : "");
    grid_window(g, x, y, w, h, title, BOX_SINGLE, st[ST_FRAME]);
    if (!acted) {
        bool played = s->match.arena.turn > 0;
        grid_print_wrapped(g, x + 2, y + 1, w - 4, h - 2, tr(played ? S_AR_LENS_IDLE : S_AR_LENS_EMPTY), st[ST_DIM]);
        return;
    }
    int rows = h - 2;
    if (!r->failed && r->seen[0] != 0) { /* the values that led to the action */
        rows--;
        grid_print_n(g, x + 2, y + h - 2, r->seen, w - 4, st[ST_WARM]);
    }
    int first = action - rows / 2 > 1 ? action - rows / 2 : 1;
    int count;
    const KnownWord *words = bot_words(&count);
    bool in_comment = false;
    unsigned char kinds[BUFFER_LINE_BYTES];
    const char *p = text;
    for (int n = 1; p != NULL && *p != 0 && n < first + rows; n++, p = next_line(p)) {
        char line[BUFFER_LINE_BYTES];
        snprintf(line, sizeof line, "%.*s", (int)strcspn(p, "\n"), p);
        memset(kinds, 0, sizeof kinds);
        highlight_line(line, kinds, &in_comment, words, count);
        if (n < first) {
            continue;
        }
        int sy = y + 1 + n - first;
        bool here = n == action;
        bool ran = vm_line_ran(&r->lines, file, n);
        PaletteIndex bg = here ? PAL_CIRCUIT : PAL_BG;
        PaletteIndex color = r->failed ? PAL_FAULT : arena_op_color(r->intent.kind);
        char number[16];
        snprintf(number, sizeof number, "%3d", n);
        grid_hline(g, x + 1, sy, w - 2, ' ', style_of(PAL_SIGNAL, bg, ATTR_NONE));
        grid_print(g, x + 1, sy, number, style_of(here ? color : ran ? PAL_SIGNAL : PAL_DIM, bg, ATTR_NONE));
        grid_put(g, x + 5, sy, here ? 0x25B8 : ran ? 0x2502 : ' ', style_of(here ? color : PAL_PHOSPHOR, bg, ATTR_NONE));
        code_line_draw(g, x + 7, sy, 0, w - 9, line, kinds, bg);
        code_turns_draw(g, x + w - 2, sy, vm_line_turns(&r->lines, file, n), bg);
    }
}
