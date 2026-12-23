#include "core/battles.h"
#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "core/matches.h"
#include "scenes/arena/ui.h"

/* Tab 8: the rats side by side, the match against the one before it, and
 * the turns one by one. */

enum {
    PER = 100, /* turns */
    NEWBORN = 10, /* too few turns to say anything: after all the others */
};

/* The panes, as the player left them. */
static struct {
    int rank_h, rows, low_y, low_h, match_w;
} at = {.rows = 11};

typedef enum { BY_BUSY, BY_LOAD, BY_LOST, BY_AGE, BYS } By;

typedef struct {
    const RatTally *rat;
    int lost;
} Place;

static struct {
    By by;
    int row;
} view;

static Place places[LEDGER_RATS];

static int per_hundred(int n, const RatTally *r)
{
    return r->turns > 0 ? n * PER / r->turns : 0;
}

static int worth(const Place *p)
{
    const int late = p->rat->turns < NEWBORN ? -1000 * PER : 0;
    switch (view.by) {
    case BY_BUSY: return late + ledger_busy(p->rat);
    case BY_LOAD: return late + per_hundred(p->rat->delivered, p->rat);
    case BY_LOST: return late + per_hundred(p->lost, p->rat);
    default: return p->rat->turns;
    }
}

/* Best first; of those that tie, the oldest. */
static int rank(const ArenaSession *s)
{
    int n = 0;
    for (int i = 0; i < s->ledger.rat_count; i++) {
        const Place p = {&s->ledger.rats[i], waste_of_rat(&s->waste, s->ledger.rats[i].id)};
        if (p.rat->turns == 0) {
            continue;
        }
        int k = n++;
        for (; k > 0 && worth(&places[k - 1]) < worth(&p); k--) {
            places[k] = places[k - 1];
        }
        places[k] = p;
    }
    view.row = view.row >= n ? n - 1 : view.row;
    view.row = view.row < 0 ? 0 : view.row;
    return n;
}

void ranking_input(ArenaSession *s, App *app)
{
    (void)app;
    if (!key_alt() && (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_LEFT))) {
        view.by = (By)((view.by + (IsKeyPressed(KEY_RIGHT) ? 1 : BYS - 1)) % BYS);
        view.row = 0;
    }
    view.row += key_hit(KEY_DOWN) - key_hit(KEY_UP) + reading_delta(at.rows);
    if (rank(s) > 0 && key_enter()) {
        monitor_show_rat(s, places[view.row].rat->id);
    }
}

static void draw_places(const ArenaSession *s, Grid *g)
{
    static const StrId orders[BYS] = {S_MO_BY_BUSY, S_MO_BY_LOAD, S_MO_BY_LOST, S_MO_BY_AGE};
    const Style *st = arena_styles();
    const int n = rank(s);
    const int first = view.row >= at.rows ? view.row - at.rows + 1 : 0;
    char line[160];
    snprintf(line, sizeof line, tr(S_MO_WIN_RANKING), tr(orders[view.by]));
    grid_pane(g, 0, TAB_Y, SCREEN_COLS, at.rank_h, line, BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, TAB_Y + 1, tr(S_MO_RANKING_HEAD), SCREEN_COLS - 4, st[ST_DIM]);
    if (n == 0) {
        grid_print_n(g, 2, TAB_Y + 3, tr(S_MO_RANKING_NONE), SCREEN_COLS - 4, st[ST_DIM]);
    }
    for (int i = first; i < n && i - first < at.rows; i++) {
        const RatTally *r = places[i].rat;
        const int y = TAB_Y + 2 + i - first;
        const Style row = st[i == view.row ? ST_SEL : r->alive ? ST_TEXT : ST_DIM];
        grid_hline(g, 1, y, SCREEN_COLS - 2, ' ', row);
        snprintf(line, sizeof line, "%2d  r%d%s", i + 1, r->id, r->alive ? "" : " †");
        grid_print_n(g, 2, y, line, 11, row);
        grid_print_n(g, 14, y, kind_name(r->kind), 11, row);
        snprintf(line, sizeof line, "%6d %6d%% %6d %6d %6d %6d %7d %6d %6d%% %5d", r->turns, ledger_busy(r), r->did[DID_WALK],
                 r->did[DID_HAUL], r->did[DID_WORK], r->did[DID_FIGHT], r->delivered, per_hundred(r->delivered, r), per_hundred(places[i].lost, r), r->hurt);
        grid_print_n(g, 25, y, line, SCREEN_COLS - 27, row);
    }
    grid_print_n(g, 2, TAB_Y + at.rank_h - 2, tr(S_MO_RANKING_HOW), SCREEN_COLS - 4, st[ST_DIM]);
}

static void draw_match_row(Grid *g, int y, const char *label, const MatchSummary *m, Style st)
{
    char line[200];
    snprintf(line, sizeof line, "%-10s %6d %6d %6d %8d %8d", label, m->build, m->turn, m->stored, m->steps, m->refused);
    grid_print_n(g, 2, y, line, at.match_w - 4, st);
}

/* This match against the one before, side by side in columns. */
static void draw_comparison(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    MatchSummary now = match_summary(&s->match, s->build_number);
    grid_pane(g, 0, at.low_y, at.match_w, at.low_h, tr(S_AR_WIN_MATCH), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, at.low_y + 1, tr(S_AR_D_TABLE), at.match_w - 4, st[ST_DIM]);
    draw_match_row(g, at.low_y + 2, tr(S_AR_D_THIS), &now, st[ST_TEXT]);
    if (s->match.previous.valid) {
        draw_match_row(g, at.low_y + 3, tr(S_AR_D_BEFORE), &s->match.previous, st[ST_DIM]);
    } else {
        grid_print_wrapped(g, 2, at.low_y + 3, at.match_w - 4, 3, tr(S_AR_D_NO_BEFORE), st[ST_DIM]);
    }
}

/* The average of what was lost in some of the last matches. */
static int average_wasted(const Matches *m, int from, int to)
{
    int sum = 0;
    for (int i = from; i < to; i++) {
        sum += m->at[i].wasted;
    }
    return to > from ? sum / (to - from) : 0;
}

/* The last matches of the save, newest first, and where it is going. */
static void draw_matches(Grid *g)
{
    static const StrId modes[MATCH_MODES] = {S_BT_RUN, S_BT_CONQUEST, S_HI_FREE, S_AU_NAME};
    enum { GROUP = 5 };
    const Style *st = arena_styles();
    const Matches *m = matches();
    const int rows = at.low_h - 4;
    char line[200];
    grid_pane(g, 0, at.low_y, at.match_w, at.low_h, tr(S_HI_TITLE), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, at.low_y + 1, tr(S_HI_HEAD), at.match_w - 4, st[ST_DIM]);
    for (int k = 0; k < m->count && k < rows; k++) {
        const MatchNote *n = &m->at[m->count - 1 - k];
        const int y = at.low_y + 2 + k;
        const Style row = st[n->won ? ST_WARM : ST_TEXT];
        char score[24];
        grid_print_n(g, 2, y, tr(modes[n->mode]), 8, row);
        grid_print_n(g, 11, y, n->foe, 11, row);
        snprintf(score, sizeof score, "%s%d-%d", n->draw ? "=" : "", n->mine, n->theirs);
        char metric[16];
        snprintf(line, sizeof line, "%3d %7s %5d %4d%% %5s", n->size, score, n->turns, n->wasted, battle_metric(n->cost, metric));
        grid_print_n(g, 22, y, line, 28, row);
        if (n->version > 0) {
            snprintf(line, sizeof line, "%4d", n->version);
            grid_print(g, 52, y, line, row);
        }
    }
    if (m->count == 0) {
        grid_print_wrapped(g, 2, at.low_y + 3, at.match_w - 4, 3, tr(S_HI_NONE), st[ST_DIM]);
    } else if (m->count >= 2 * GROUP) {
        snprintf(line, sizeof line, tr(S_HI_TREND), GROUP, average_wasted(m, m->count - GROUP, m->count), average_wasted(m, m->count - 2 * GROUP, m->count - GROUP));
        grid_print_n(g, 2, at.low_y + at.low_h - 2, line, at.match_w - 4, st[ST_DIM]);
    }
}

/* One letter per STOP_* flag, in bit order; the legend explains them. */
static void trigger_marks(unsigned triggers, char out[8])
{
    static const char marks[] = "mirXdbF";
    int n = 0;
    for (int b = 0; marks[b] != 0; b++) {
        if (triggers & (1u << b)) {
            out[n++] = marks[b];
        }
    }
    out[n] = 0;
}

static void draw_turns(const Match *m, Grid *g)
{
    const Style *st = arena_styles();
    const int x = at.match_w + 2;
    const int w = SCREEN_COLS - at.match_w - 4;
    grid_pane(g, at.match_w, at.low_y, SCREEN_COLS - at.match_w, at.low_h, tr(S_AR_WIN_HISTORY), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, x, at.low_y + 1, tr(S_AR_D_HIST_HEAD), w, st[ST_DIM]);
    grid_print_wrapped(g, x, at.low_y + at.low_h - 3, w, 2, tr(S_AR_D_LEGEND), st[ST_DIM]);
    int rows = at.low_h - 5;
    int kept = match_turns_kept(m);
    int first = kept > rows ? kept - rows : 0;
    for (int k = first; k < kept; k++) {
        const TurnSummary *t = match_turn(m, k);
        char flags[8];
        char line[80];
        trigger_marks(t->triggers, flags);
        snprintf(line, sizeof line, "%5d %5d %7d %6d %s", t->turn, t->stored, t->events, t->steps, flags);
        bool hurt = (t->triggers & (STOP_ERROR | STOP_DAMAGE)) != 0;
        grid_print_n(g, x, at.low_y + 2 + k - first, line, w, hurt ? st[ST_WARM] : st[ST_TEXT]);
    }
}

void ranking_draw(ArenaSession *s, Grid *g)
{
    static Split lines_split, low_split;
    const SplitRow lines = split_lines(&lines_split, TAB_Y, TAB_H, 0, 2, (SplitPane[]){{15, 6}, {0, 7}});
    const SplitRow low = split_columns(&low_split, 0, SCREEN_COLS, 0, 2, (SplitPane[]){{58, 24}, {0, 20}});
    at.rank_h = lines.size[0];
    at.rows = at.rank_h - 4;
    at.low_y = lines.at[1];
    at.low_h = lines.size[1];
    at.match_w = low.size[0];
    draw_places(s, g);
    if (session_battle(s)) {
        draw_matches(g);
    } else {
        draw_comparison(s, g);
    }
    draw_turns(&s->match, g);
    split_show(g, &lines, 0, SCREEN_COLS - 1);
    split_show(g, &low, at.low_y, TAB_Y + TAB_H - 1);
}
