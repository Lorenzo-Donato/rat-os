#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>
#include <string.h>

#include "arena/run.h"
#include "arena/word_help.h"
#include "core/i18n.h"
#include "scenes/arena/graph.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"

/* Tab 3: what came in and what went out, and what it can buy now. */

/* The panes, as the player left them. */
static struct {
    int curves_w, curves_h, right_x, right_w;
} at;

typedef enum { CURVE_STORED, CURVE_IN, CURVE_OUT, CURVE_RATS, CURVES } Curve;

static int value_at(const Ledger *l, Curve c, int t)
{
    const LedgerTurn *now = &l->at[t];
    const LedgerTurn *was = &l->at[t - 1];
    switch (c) {
    case CURVE_STORED: return now->stored;
    case CURVE_IN: return ledger_income(l, t - 1, t) > 0 ? ledger_income(l, t - 1, t) : 0;
    case CURVE_OUT: return now->spent - was->spent;
    default: return now->rats;
    }
}

static void draw_curves(const ArenaSession *s, Grid *g)
{
    static const StrId names[CURVES] = {S_MO_CURVE_STORED, S_MO_CURVE_IN, S_MO_CURVE_OUT, S_MO_CURVE_RATS};
    static const PaletteIndex colors[CURVES] = {PAL_AMBER, PAL_SIGNAL, PAL_FAULT, PAL_PHOSPHOR};
    static int values[MATCH_MAX_TURNS];
    const Style *st = arena_styles();
    const Ledger *l = &s->ledger;
    char line[120];
    grid_pane(g, 0, TAB_Y, at.curves_w, at.curves_h, tr(S_MO_WIN_CURVES), BOX_SINGLE, st[ST_FRAME]);
    const int each = (at.curves_h - 2) / CURVES; /* rows, the marks below it included */
    for (int c = 0; c < CURVES; c++) {
        int most = 0;
        for (int t = 1; t <= l->last; t++) {
            values[t - 1] = value_at(l, (Curve)c, t);
            most = values[t - 1] > most ? values[t - 1] : most;
        }
        const GraphBox box = {20, TAB_Y + 1 + c * each, at.curves_w - 22, each - 1};
        snprintf(line, sizeof line, tr(S_MO_CURVE_MOST), most);
        grid_print_n(g, 2, box.y, tr(names[c]), 17, st[ST_TEXT]);
        if (box.h > 1) grid_print_n(g, 2, box.y + 1, line, 17, st[ST_DIM]);
        graph_draw(g, box, values, l->last, most, colors[c]);
        if (s->replaying && l->last > 0) {
            const int here = s->match.arena.turn;
            grid_put(g, graph_column(box, l->last, here > 0 ? here - 1 : 0), box.y + box.h, 0x2191, st[ST_WARM]);
        }
    }
}

/* What each round gave and took. */
static void draw_rounds(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Ledger *l = &s->ledger;
    const int every = s->match.arena.round_every > 0 ? s->match.arena.round_every : 40;
    const int y = TAB_Y + at.curves_h;
    const int rows = tab_height(g) - at.curves_h - 3;
    char line[160];
    grid_pane(g, 0, y, at.curves_w, tab_height(g) - at.curves_h, tr(S_MO_WIN_ROUNDS), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, y + 1, tr(S_MO_ROUNDS_HEAD), at.curves_w - 4, st[ST_DIM]);
    const int count = (l->last + every - 1) / every;
    const int first = count > rows ? count - rows : 0;
    for (int r = first; r < count; r++) {
        const LedgerTurn *was = &l->at[r * every];
        const int end = (r + 1) * every < l->last ? (r + 1) * every : l->last;
        const LedgerTurn *now = &l->at[end];
        const int in = ledger_income(l, r * every, end);
        const int hauled = now->hauled - was->hauled;
        const int made = now->produced - was->produced;
        const int out = now->spent - was->spent;
        snprintf(line, sizeof line, "%3d %4d-%-4d%6d %8d %6d %6d %5d %5d", r + 1, r * every + 1, end, hauled, made, in - hauled - made, out, now->rats, now->works);
        grid_print_n(g, 2, y + 2 + r - first, line, at.curves_w - 4, st[out > in ? ST_WARM : ST_TEXT]);
    }
}

/* Prices, of what this colony may ask for. */
static int draw_prices(const Arena *a, Grid *g, Kind from, Kind end, int y, int last)
{
    const Style *st = arena_styles();
    char line[120];
    for (int k = from; k < (int)end && y <= last; k++) {
        if (!module_owned(a, SIDE_COLONY, module_of_word(kind_word((Kind)k)))) {
            continue;
        }
        const Price p = arena_cost(a, SIDE_COLONY, (Kind)k);
        const bool yes = arena_affords(a, SIDE_COLONY, &p);
        int x = at.right_x + 17;
        grid_put(g, at.right_x + 2, y, yes ? '+' : ' ', st[ST_WARM]);
        grid_print_n(g, at.right_x + 4, y, kind_name((Kind)k), 12, st[yes ? ST_TEXT : ST_DIM]);
        for (int m = 0; m < MAT_COUNT; m++) {
            if (p.of[m] > 0) {
                const bool short_of = arena_stock(a, SIDE_COLONY, (Matter)m) < p.of[m];
                snprintf(line, sizeof line, "%d", p.of[m]);
                grid_put(g, x, y, stock_mark((Matter)m), st[short_of ? ST_FAULT : ST_WARM]);
                x += 1 + grid_print(g, x + 1, y, line, st[short_of ? ST_FAULT : ST_TEXT]) + 1;
            }
        }
        y++;
    }
    return y;
}

void economy_draw(ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    const int last = TAB_Y + tab_height(g) - 2;
    char line[200];
    static Split columns_split, left_split;
    const SplitRow columns = split_columns(&columns_split, 0, g->cols, 0, 2, (SplitPane[]){{0, 30}, {42, 24}});
    const SplitRow left = split_lines(&left_split, TAB_Y, tab_height(g), 0, 2, (SplitPane[]){{tab_share(g, 18), 10}, {0, 4}});
    at.curves_w = columns.size[0];
    at.right_x = columns.at[1];
    at.right_w = columns.size[1];
    at.curves_h = left.size[0];
    draw_curves(s, g);
    draw_rounds(s, g);
    grid_pane(g, at.right_x, TAB_Y, at.right_w, tab_height(g), tr(S_MO_WIN_REACH), BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_MO_UPKEEP), arena_upkeep(a, SIDE_COLONY), UPKEEP_EVERY, UPKEEP_EVERY - a->turn % UPKEEP_EVERY);
    int y = TAB_Y + 1;
    y += grid_print_wrapped(g, at.right_x + 2, y, at.right_w - 4, 2, line, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_MO_WORTH), arena_score(a, SIDE_COLONY), c->stored / IDLE_BYTES, c->debt);
    y += grid_print_wrapped(g, at.right_x + 2, y, at.right_w - 4, 2, line, st[c->debt > 0 ? ST_FAULT : ST_TEXT]) + 1;
    y = draw_prices(a, g, UNIT_WORKER, KIND_END, y, last);
    draw_prices(a, g, BUILD_STORE, BUILD_END, y, last);
    split_show(g, &columns, TAB_Y, TAB_Y + tab_height(g) - 1);
    split_show(g, &left, 0, at.curves_w - 1);
}
