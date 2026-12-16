#include "scenes/arena/board.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/fields.h"
#include "core/i18n.h"
#include "core/trail.h"
#include "scenes/arena/ui.h"
#include "scenes/code_line.h"

/* --- cells -------------------------------------------------------------------- */

typedef struct {
    uint32_t left, right;   /* two characters per cell keep the board square-ish */
    Style style;
} CellLook;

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
    return (CellLook){(uint32_t)(unsigned char)num[0], (uint32_t)(unsigned char)num[1], ink(color)};
}

static CellLook look_tile(const Arena *a, int x, int y, bool amounts)
{
    if (x == a->target_x && y == a->target_y) {
        return (CellLook){'>', '<', ink(PAL_AMBER)}; /* shown from the start: it is the goal */
    }
    if (a->colony[SIDE_COLONY].seen[y][x] == TILE_UNKNOWN) {
        return (CellLook){0x2591, 0x2591, ink(PAL_CIRCUIT)};
    }
    switch (a->tile[y][x]) {
    case TILE_WALL:
        return (CellLook){0x2593, 0x2593, ink(PAL_PHOSPHOR)};
    case TILE_CRUMBS:
        return (CellLook){0x2666, amounts ? (uint32_t)('0' + a->amount[y][x] % 10) : ' ', ink(PAL_AMBER)};
    case TILE_NEST:
        return (CellLook){0x2302, amounts ? (uint32_t)('0' + a->colony[SIDE_COLONY].stored % 10) : 0x2302, ink(PAL_SIGNAL)};
    default:
        return (CellLook){0xB7, ' ', ink(a->colony[SIDE_COLONY].visible[y][x] ? PAL_PHOSPHOR : PAL_DIM)};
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
    *c = (CellLook){(uint32_t)(unsigned char)sign, (uint32_t)('0' + value % 10), st};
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
    case EV_INVALID:
    case EV_BLOCKED:
    case EV_COLLISION:
        c->style = stamp(PAL_FAULT);
        break;
    case EV_DIED:
        *c = (CellLook){'x', 'x', now == STAGE_BITES ? stamp(PAL_FAULT) : ink(PAL_FAULT)};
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

static void place_units(const ArenaSession *s, TurnStage now, Picture *p)
{
    const Match *m = &s->match;
    const Arena *a = &m->arena;
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        bool rat = u->side == SIDE_COLONY;
        if (!u->alive || (!rat && !a->colony[SIDE_COLONY].visible[u->y][u->x])) {
            continue;
        }
        int x;
        int y;
        unit_from(m, i, &x, &y);
        bool walked = x != u->x || y != u->y;
        if (walked && now != STAGE_BITES) {
            p->cells[y][x] = (CellLook){arrow(u->x - x, u->y - y), ' ', ink(i == s->rat ? PAL_SIGNAL : PAL_DIM)};
            x = u->x;
            y = u->y;
        }
        Style st = !rat ? ink(PAL_FAULT) : i == s->rat ? stamp(PAL_SIGNAL) : ink(PAL_SIGNAL);
        p->cells[y][x] = rat ? (CellLook){'r', (uint32_t)('0' + u->id % 10), st} : (CellLook){0x0436 /* ж */, ' ', st};
    }
}

/* The map, the units on their way and what the last turn did. */
static void paint(const ArenaSession *s, BoardView view, Picture *p)
{
    const Match *m = &s->match;
    const Arena *a = &m->arena;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            p->cells[y][x] = view == VIEW_API ? look_api(a, x, y) : look_tile(a, x, y, view == VIEW_RESOURCES);
        }
    }
    if (view == VIEW_API) {
        return;
    }
    TurnStage now = stage_now(s);
    place_units(s, now, p);
    for (int i = match_events_kept(m) - 1; i >= 0 && match_event(m, i)->turn == a->turn; i--) {
        mark_event(s, &match_event(m, i)->ev, now, p);
    }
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
    static const StrId views[] = {S_AR_VIEW_MAP, S_AR_VIEW_API, S_AR_VIEW_RES};
    static Picture picture;
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const char *title = look->view == VIEW_MAP ? field_at(s->field)->title[i18n_lang()] : tr(views[look->view]);
    grid_window(g, BOARD_X, BOARD_Y, BOARD_W, BOARD_H, title, BOX_SINGLE, st[ST_FRAME]);
    paint(s, look->view, &picture);
    int cols = (BOARD_W - 2 - 3) / 2;
    int rows = BOARD_H - 3;
    int ox = look->cur_x >= cols ? look->cur_x - cols + 1 : 0;
    int oy = look->cur_y >= rows ? look->cur_y - rows + 1 : 0;
    for (int x = ox; x < ox + cols && x < a->w; x++) {
        char n[16];
        snprintf(n, sizeof n, "%d", x % 10);  /* one digit per column keeps them apart */
        bool here = look->cursor && x == look->cur_x;
        grid_print(g, BOARD_X + 4 + (x - ox) * 2, BOARD_Y + 1, n, st[here ? ST_TEXT : ST_DIM]);
    }
    for (int y = oy; y < oy + rows && y < a->h; y++) {
        char n[16];
        int sy = BOARD_Y + 2 + y - oy;
        snprintf(n, sizeof n, "%2d", y);
        grid_print(g, BOARD_X + 1, sy, n, st[look->cursor && y == look->cur_y ? ST_TEXT : ST_DIM]);
        for (int x = ox; x < ox + cols && x < a->w; x++) {
            CellLook c = picture.cells[y][x];
            if (look->cursor && x == look->cur_x && y == look->cur_y && c.style.bg == PAL_BG) {
                c.style.bg = PAL_CIRCUIT;
            }
            grid_put(g, BOARD_X + 4 + (x - ox) * 2, sy, c.left, c.style);
            grid_put(g, BOARD_X + 5 + (x - ox) * 2, sy, c.right, c.style);
        }
    }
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
    const char *path = r->failed && r->error.file[0] != 0 ? r->error.file : "bot.c";
    int file = 0;
    const char *text = bot_source(&s->bot, path, &file);
    char title[96];
    char call[40];
    arena_intent_text(&r->intent, call, sizeof call);
    snprintf(title, sizeof title, tr(S_AR_WIN_LENS), s->match.arena.units[s->rat].id, r->failed ? tr(S_AR_ERR) : call);
    grid_window(g, x, y, w, h, title, BOX_SINGLE, st[ST_FRAME]);
    if (text == NULL || action <= 0) {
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
