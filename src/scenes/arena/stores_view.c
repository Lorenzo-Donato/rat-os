#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>

#include "core/i18n.h"
#include "scenes/arena/graph.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"

/* Tab 2: what the colony has, at home, on the bench and on its rats. */

enum { HOME_W = 48, HOME_H = 8, AWAY_X = HOME_W, AWAY_W = SCREEN_COLS - HOME_W };

static void draw_materials(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    char line[96];
    int most = 10;
    int away[MAT_COUNT] = {0};
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        away[u->load] += u->side == SIDE_COLONY && u->alive ? u->cargo : 0;
    }
    for (int m = 0; m < MAT_COUNT; m++) {
        const int has = arena_stock(a, SIDE_COLONY, (Matter)m);
        most = has > most ? has : most;
    }
    grid_window(g, 0, TAB_Y, HOME_W, HOME_H, tr(S_MO_WIN_HOME), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, TAB_Y + 1, tr(S_MO_HOME_HEAD), HOME_W - 4, st[ST_DIM]);
    for (int m = 0; m < MAT_COUNT; m++) {
        const int y = TAB_Y + 2 + m;
        const int has = arena_stock(a, SIDE_COLONY, (Matter)m);
        grid_put(g, 2, y, stock_mark((Matter)m), st[ST_WARM]);
        snprintf(line, sizeof line, "%4d", has);
        grid_print(g, 4, y, material_name((Matter)m), st[ST_TEXT]);
        grid_print(g, 12, y, line, st[ST_TEXT]);
        graph_level(g, 18, y, 18, has, most, PAL_AMBER);
        snprintf(line, sizeof line, "%+5d", away[m]);
        grid_print(g, 38, y, line, st[away[m] > 0 ? ST_TEXT : ST_DIM]);
    }
}

static void draw_bench(const Arena *a, Grid *g, int x, int y, int w)
{
    const Style *st = arena_styles();
    const Job *j = &a->colony[SIDE_COLONY].job;
    char line[160];
    if (j->item != ITEM_NONE) {
        snprintf(line, sizeof line, tr(S_ST_JOB), item_name(j->item), pile_name(craft_pile(j)), j->work);
    } else {
        snprintf(line, sizeof line, "%s", tr(arena_count(a, SIDE_COLONY, BUILD_WORKSHOP) > 0 ? S_ST_IDLE : S_MO_NO_WORKSHOP));
    }
    grid_print_n(g, x, y, line, w, st[j->item != ITEM_NONE ? ST_WARM : ST_DIM]);
}

/* Each item by how well it was made: in the nest, and worn. */
static void draw_items(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const int y = TAB_Y + HOME_H;
    const int h = TAB_H - HOME_H;
    char line[120];
    grid_window(g, 0, y, HOME_W, h, tr(S_MO_WIN_ITEMS), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, y + 1, tr(S_MO_ITEMS_HEAD), HOME_W - 4, st[ST_DIM]);
    for (int i = ITEM_NONE + 1; i < ITEM_COUNT; i++) {
        const int *kept = a->colony[SIDE_COLONY].items[i];
        int worn = 0;
        for (int u = 0; u < a->unit_count; u++) {
            worn += a->units[u].side == SIDE_COLONY && a->units[u].alive && (int)a->units[u].item == i;
        }
        const int fine = kept[1] + kept[2] + kept[3];
        grid_print_n(g, 2, y + 1 + i, item_name((Item)i), 16, st[ST_TEXT]);
        snprintf(line, sizeof line, "%5d %6d %7d", kept[0], fine, worn);
        grid_print(g, 18, y + 1 + i, line, st[kept[0] + fine + worn > 0 ? ST_WARM : ST_DIM]);
    }
    const int low = y + ITEM_COUNT + 2;
    draw_bench(a, g, 2, low, HOME_W - 4);
    snprintf(line, sizeof line, tr(S_MO_CRAFTED), a->colony[SIDE_COLONY].stats.crafted, a->colony[SIDE_COLONY].stats.fine,
             arena_mastered(a, SIDE_COLONY), MASTERY_FINE);
    grid_print_wrapped(g, 2, low + 1, HOME_W - 4, 2, line, st[ST_TEXT]);
    grid_print_wrapped(g, 2, low + 4, HOME_W - 4, y + h - low - 5, tr(S_MO_ITEMS_HOW), st[ST_DIM]);
}

/* Who carries or wears something, the fullest first. */
static void draw_away(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    char line[160];
    int y = TAB_Y + 2;
    grid_window(g, AWAY_X, TAB_Y, AWAY_W, TAB_H, tr(S_MO_WIN_AWAY), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, AWAY_X + 2, TAB_Y + 1, tr(S_MO_AWAY_HEAD), AWAY_W - 4, st[ST_DIM]);
    for (int full = 100; full >= 0; full--) {
        for (int i = 0; i < a->unit_count && y < TAB_Y + TAB_H - 1; i++) {
            const Unit *u = &a->units[i];
            const int share = u->cargo_max > 0 ? 100 * u->cargo / u->cargo_max : 0;
            if (u->side != SIDE_COLONY || !u->alive || share != full) {
                continue;
            }
            const Style row = st[i == s->rat ? ST_SEL : u->cargo > 0 || u->item != ITEM_NONE ? ST_TEXT : ST_DIM];
            snprintf(line, sizeof line, "r%-3d %-2d/%-2d", u->id, u->cargo, u->cargo_max);
            grid_hline(g, AWAY_X + 1, y, AWAY_W - 2, ' ', row);
            grid_print(g, AWAY_X + 2, y, line, row);
            grid_put(g, AWAY_X + 13, y, u->cargo > 0 ? stock_mark(u->load) : ' ', row);
            grid_print_n(g, AWAY_X + 15, y, u->cargo > 0 ? material_name(u->load) : "-", 8, row);
            snprintf(line, sizeof line, "%s%s", u->item != ITEM_NONE ? item_name(u->item) : "-", u->quality > 0 ? " *" : "");
            grid_print_n(g, AWAY_X + 25, y, line, 12, row);
            grid_print_n(g, AWAY_X + 38, y, kind_name(u->kind), AWAY_W - 40, row);
            y++;
        }
    }
}

void stores_draw(ArenaSession *s, Grid *g)
{
    draw_materials(s, g);
    draw_items(s, g);
    draw_away(s, g);
}
