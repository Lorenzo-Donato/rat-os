#include "scenes/arena/board.h"

#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "core/i18n.h"
#include "scenes/arena/picture.h"
#include "scenes/arena/ui.h"
#include "scenes/code_line.h"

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
    picture_paint(s, look, &picture);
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
    picture_paint(s, &whole, &picture);
    BoardCamera c = aim(&s->match.arena, ZOOM_WHOLE, 0, 0, x + 1, y + 1, w - 2, h - 2);
    show_cells(&s->match.arena, &picture, &c, &whole, g);
}

void board_draw_preview(const Arena *a, Grid *g, int x, int y, int w, int h)
{
    char title[32];
    snprintf(title, sizeof title, "%d x %d", a->w, a->h);
    grid_window(g, x, y, w, h, title, BOX_SINGLE, arena_styles()[ST_DIM]);
    picture_map(a, &picture);
    BoardLook look = {VIEW_MAP, ZOOM_WHOLE, false, 0, 0};
    BoardCamera c = aim(a, ZOOM_WHOLE, 0, 0, x + 1, y + 1, w - 2, h - 2);
    show_cells(a, &picture, &c, &look, g);
}

/* The operations and their colors, on the bottom border. */
static void draw_legend(Grid *g, int width, int height)
{
    static const struct {
        const char *name;
        Highlight tone;
    } ops[] = {{"move", HL_MOVE}, {"gather", HL_CARGO}, {"drop", HL_CARGO}, {"attack", HL_FIGHT}};
    int x = BOARD_X + 2;
    for (int i = 0; i < 4 && x + (int)strlen(ops[i].name) < BOARD_X + width - 1; i++) {
        x += grid_print(g, x, BOARD_Y + height - 1, ops[i].name, code_style(ops[i].tone, PAL_BG)) + 1;
    }
}

void board_draw(const ArenaSession *s, Grid *g, const BoardLook *look, int width, int height)
{
    board_draw_in(s, g, look, BOARD_X, BOARD_Y, width, height);
    draw_legend(g, width, height);
}
