#include "scenes/arena/waste_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "battle/difficulty.h"
#include "scenes/arena/code.h"
#include "scenes/arena/draft.h"
#include "scenes/arena/graph.h"
#include "scenes/arena/monitor_tabs.h"
#include "scenes/arena/ui.h"

typedef enum { SPAN_MATCH, SPAN_ROUND, SPAN_RECENT, SPANS } Span;

static struct {
    int row;
    Span span;
} view;

static WasteRow rows[WASTE_SITES];

enum {
    RECENT = 10,
    WORTH_A_WORD = 20, /* percent lost */
};

/* The panes, as the player left them: each side has its own two. */
static struct {
    int list_w, list_h, curve_y, curve_h;
    int side_x, side_w, why_h, versions_y, versions_h;
} at = {.list_h = 17};

/* The turns being counted. */
static void span_of(const ArenaSession *s, int *from, int *to)
{
    const int every = s->match.arena.round_every;
    *to = s->waste.last;
    *from = 1;
    if (view.span == SPAN_ROUND && every > 0 && *to > 0) {
        *from = (*to - 1) / every * every + 1;
    } else if (view.span == SPAN_RECENT) {
        *from = *to - RECENT + 1;
    }
    *from = *from < 1 ? 1 : *from;
}

static int take_rows(const ArenaSession *s)
{
    int from = 1;
    int to = 0;
    span_of(s, &from, &to);
    const int count = waste_rows(&s->waste, from, to, rows);
    view.row = view.row >= count ? count - 1 : view.row;
    view.row = view.row < 0 ? 0 : view.row;
    return count;
}

/* --- input ------------------------------------------------------------------ */

static void open_line(ArenaSession *s, App *app, const WasteSite *site)
{
    const char *text = site->path[0] != 0 ? session_text(s, site->path) : NULL;
    const int line = text != NULL ? waste_line_in(site, text) : 0;
    if (site->path[0] == 0) {
        session_say(s, "%s", tr(S_WV_NOT_YOURS));
    } else if (text == NULL) {
        session_say(s, tr(S_WV_NO_FILE), site->path);
    } else {
        s->go_to = 2;
        code_open_at(s, site->path, line > 0 ? line : site->line);
        session_say(s, tr(line > 0 ? S_WV_AT_LINE : S_WV_REWRITTEN), waste_name(site->cause));
        return;
    }
    beeper_play(&app->beeper, BEEP_FAULT);
}

void waste_view_input(ArenaSession *s, App *app)
{
    const int count = take_rows(s);
    const int step = (key_hit(KEY_DOWN) - key_hit(KEY_UP)) + reading_delta(at.list_h - 5);
    view.row += step;
    view.row = view.row >= count ? count - 1 : view.row;
    view.row = view.row < 0 ? 0 : view.row;
    if (!key_alt() && (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_LEFT))) {
        view.span = (Span)((view.span + (IsKeyPressed(KEY_RIGHT) ? 1 : SPANS - 1)) % SPANS);
        view.row = 0;
    }
    const bool opens = key_enter() || (IsKeyPressed(KEY_R) && !key_ctrl());
    if (opens && draft_is_open(s)) {
        session_say(s, "%s", tr(S_WV_CARD_FIRST));
        beeper_play(&app->beeper, BEEP_FAULT);
    } else if (count > 0 && key_enter()) {
        open_line(s, app, &s->waste.sites[rows[view.row].site]);
    } else if (count > 0 && opens) {
        /* as it was when it last happened, with the rat it happened to */
        monitor_show_turn(s, rows[view.row].turn, rows[view.row].unit);
    }
}

/* --- drawing ---------------------------------------------------------------- */

static void place_text(const WasteSite *site, char *out, size_t size)
{
    if (site->path[0] == 0) {
        snprintf(out, size, "%s", tr(site->cause == SPARE_IDLE ? S_WV_NO_LINE : S_WV_OUTSIDE));
    } else {
        snprintf(out, size, "%s:%d %s", site->path, site->line, site->fn);
    }
}

static void draw_list(const ArenaSession *s, Grid *g, int count)
{
    static const StrId spans[SPANS] = {S_WV_MATCH, S_WV_ROUND, S_WV_RECENT};
    const Style *st = arena_styles();
    char line[240];
    char where[120];
    int from = 1;
    int to = 0;
    span_of(s, &from, &to);
    const WasteSum sum = waste_sum(&s->waste, from, to);
    snprintf(line, sizeof line, tr(S_WV_TITLE), tr(spans[view.span]));
    grid_pane(g, 0, TAB_Y, at.list_w, at.list_h, line, BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_WV_SUM), sum.lost, sum.rats, waste_percent(sum), sum.spare);
    grid_print_n(g, 2, TAB_Y + 1, line, at.list_w - 4, st[ST_WARM]);
    grid_print_n(g, 2, TAB_Y + 2, tr(S_WV_SPARE), at.list_w - 4, st[ST_DIM]);
    if (count == 0) {
        grid_print_wrapped(g, 2, TAB_Y + 4, at.list_w - 4, 4, tr(s->waste.last == 0 ? S_WV_NOTHING_YET : S_WV_NOTHING), st[ST_DIM]);
        return;
    }
    const int room = at.list_h - 4;
    const int top = view.row >= room ? view.row - room + 1 : 0;
    for (int i = top; i < count && i - top < room; i++) {
        const WasteSite *site = &s->waste.sites[rows[i].site];
        const bool real = waste_counts(site->cause);
        const Style style = i == view.row ? st[ST_SEL] : st[real ? ST_TEXT : ST_DIM];
        const int y = TAB_Y + 3 + i - top;
        place_text(site, where, sizeof where);
        grid_hline(g, 1, y, at.list_w - 2, ' ', style);
        snprintf(line, sizeof line, "%4d%c", rows[i].count, real ? ' ' : '*');
        grid_print(g, 2, y, line, style);
        grid_print_n(g, 8, y, waste_name(site->cause), 25, style);
        grid_print_n(g, 34, y, where, at.list_w - 36, style);
    }
}

/* What happened in one place, and the question that goes with it. */
static void draw_site(const ArenaSession *s, Grid *g, int count)
{
    const Style *st = arena_styles();
    const int x = at.side_x + 2;
    const int w = at.side_w - 4;
    char line[300];
    int y = TAB_Y + 1;
    grid_pane(g, at.side_x, TAB_Y, at.side_w, at.why_h, tr(S_WV_WHY), BOX_SINGLE, st[ST_FRAME]);
    if (count == 0) {
        return;
    }
    const WasteRow *r = &rows[view.row];
    const WasteSite *site = &s->waste.sites[r->site];
    grid_print_n(g, x, y++, waste_name(site->cause), w, st[ST_WARM]);
    if (r->unit > 0) {
        snprintf(line, sizeof line, tr(S_WV_HOW_OFTEN), r->count, r->rats, r->turn, r->unit);
    } else {
        snprintf(line, sizeof line, tr(S_WV_ORDERS), r->count, r->turn);
    }
    y += grid_print_wrapped(g, x, y, w, 2, line, st[ST_TEXT]) + 1;
    if (site->path[0] != 0) {
        place_text(site, line, sizeof line);
        grid_print_n(g, x, y++, line, w, st[ST_DIM]);
        y += grid_print_wrapped(g, x, y, w, 2, site->code, st[ST_TEXT]);
        if (site->seen[0] != 0) {
            snprintf(line, sizeof line, tr(S_AR_D_SEEN), site->seen);
            y += grid_print_wrapped(g, x, y, w, 2, line, st[ST_DIM]);
        }
        y++;
    }
    if (session_battle(s) || !level_rules(level_now())->hints) {
        return;
    }
    const int room = TAB_Y + at.why_h - 1 - y;
    y += grid_print_wrapped(g, x, y, w, room < 5 ? room : 5, waste_question(site->cause), st[ST_WARM]) + 1;
    if (y < TAB_Y + at.why_h - 1) {
        snprintf(line, sizeof line, tr(S_WV_WORDS), waste_words(site->cause));
        grid_print_n(g, x, y, line, w, st[ST_DIM]);
    }
}

/* Lost turns in a hundred, along the match. */
static void draw_curve(const ArenaSession *s, Grid *g)
{
    static int values[MATCH_MAX_TURNS];
    const Style *st = arena_styles();
    const Waste *w = &s->waste;
    const GraphBox box = {7, at.curve_y + 1, at.list_w - 10, at.curve_h - 5};
    grid_pane(g, 0, at.curve_y, at.list_w, at.curve_h, tr(S_WV_CURVE), BOX_SINGLE, st[ST_FRAME]);
    grid_print(g, 2, box.y, "100%", st[ST_DIM]);
    grid_print(g, 2, box.y + box.h - 1, "  0%", st[ST_DIM]);
    for (int t = 1; t <= w->last; t++) {
        values[t - 1] = waste_percent(waste_sum(w, t, t));
    }
    graph_draw(g, box, values, w->last, 100, PAL_FAULT);
    graph_rebuilds(g, box, w);
    grid_print_n(g, 2, at.curve_y + at.curve_h - 2, tr(S_WV_CURVE_LEGEND), at.list_w - 4, st[ST_DIM]);
}

/* The same numbers for each version of the code. */
static void draw_versions(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    WasteVersion v[TAB_MOST];
    char line[160];
    const int n = waste_versions(&s->waste, v, at.versions_h - 3);
    grid_pane(g, at.side_x, at.versions_y, at.side_w, at.versions_h, tr(S_WV_VERSIONS), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, at.side_x + 2, at.versions_y + 1, tr(S_WV_VERSIONS_HEAD), at.side_w - 4, st[ST_DIM]);
    for (int i = 0; i < n; i++) {
        const WasteSum sum = waste_sum(&s->waste, v[i].from, v[i].to);
        snprintf(line, sizeof line, "%4d   %3d-%-3d  %5d  %4d%%  %6d", v[i].version, v[i].from, v[i].to, sum.lost, waste_percent(sum), sum.spare);
        grid_print_n(g, at.side_x + 2, at.versions_y + 2 + i, line, at.side_w - 4, st[i == 0 ? ST_WARM : ST_TEXT]);
    }
}

void waste_view_draw(ArenaSession *s, Grid *g)
{
    const int count = take_rows(s);
    static Split columns_split, left_split, right_split;
    const SplitRow columns = split_columns(&columns_split, 0, g->cols, 0, 2, (SplitPane[]){{0, 30}, {42, 24}});
    const SplitRow left = split_lines(&left_split, TAB_Y, tab_height(g), 0, 2, (SplitPane[]){{tab_share(g, 17), 6}, {0, 7}});
    const SplitRow right = split_lines(&right_split, TAB_Y, tab_height(g), 0, 2, (SplitPane[]){{tab_share(g, 17), 6}, {0, 4}});
    at.list_w = columns.size[0];
    at.list_h = left.size[0];
    at.curve_y = left.at[1];
    at.curve_h = left.size[1];
    at.side_x = columns.at[1];
    at.side_w = columns.size[1];
    at.why_h = right.size[0];
    at.versions_y = right.at[1];
    at.versions_h = right.size[1];
    draw_list(s, g, count);
    draw_site(s, g, count);
    draw_curve(s, g);
    draw_versions(s, g);
    split_show(g, &columns, TAB_Y, TAB_Y + tab_height(g) - 1);
    split_show(g, &left, 0, at.list_w - 1);
    split_show(g, &right, at.side_x, g->cols - 1);
}

bool waste_worst(const ArenaSession *s, int from, int to, char *out, size_t size)
{
    static WasteRow worst[WASTE_SITES];
    char where[120];
    const WasteSum sum = waste_sum(&s->waste, from, to);
    if (waste_percent(sum) < WORTH_A_WORD || waste_rows(&s->waste, from, to, worst) == 0) {
        return false;
    }
    const WasteSite *site = &s->waste.sites[worst[0].site];
    snprintf(where, sizeof where, "%s:%d", site->path, site->line);
    snprintf(out, size, tr(S_WV_WORST), waste_percent(sum), waste_name(site->cause), worst[0].count, site->path[0] != 0 ? where : tr(S_WV_OUTSIDE));
    return true;
}
