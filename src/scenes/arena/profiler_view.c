#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>

#include "app/keys.h"
#include "arena/profile.h"
#include "core/i18n.h"
#include "scenes/arena/graph.h"
#include "scenes/arena/ui.h"

/* Tab 5: what thinking costs, by function and by rat. */

/* The panes, as the player left them. */
static struct {
    int costs_h, low_y, low_h, rats_w, curve_x, curve_w;
} at;

static ProfileRow rows[VM_MAX_FUNCS];
static int order[VM_MAX_FUNCS]; /* the rows the filter keeps */
static int shown;
static int chosen;
static ProfileFilter filter;

static int take(const ArenaSession *s, int *total)
{
    const int count = profile_turn(session_program(s), &s->match.arena, SIDE_COLONY, s->match.reports, rows, total);
    shown = profile_keep(rows, count, filter, *total, order);
    chosen = chosen >= shown ? shown - 1 : chosen;
    chosen = chosen < 0 ? 0 : chosen;
    return count;
}

void profiler_input(ArenaSession *s, App *app)
{
    if (key_hit(KEY_F)) {
        filter = (ProfileFilter)((filter + 1) % 3);
        chosen = 0;
    }
    int total;
    chosen += key_hit(KEY_DOWN) - key_hit(KEY_UP);
    take(s, &total);
    if (shown > 0 && key_enter()) {
        const ProfileRow *r = &rows[order[chosen]];
        const char *path = NULL;
        bot_source_at(session_program(s), r->fn->file_index, &path);
        monitor_show_line(s, app, path, r->hot_line);
    }
}

/* Which functions the last turn's steps went to, all rats together. */
static void draw_costs(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const BotProgram *bot = session_program(s);
    const int room = at.costs_h - 4;
    int total;
    take(s, &total);
    const int first = chosen >= room ? chosen - room + 1 : 0;
    char line[300];
    int all = 0;
    grid_pane(g, 0, TAB_Y, SCREEN_COLS, at.costs_h, tr(S_AR_WIN_COSTS), BOX_SINGLE, st[ST_FRAME]);
    for (int i = 0; i < s->match.arena.unit_count; i++) {
        all += session_runs(s, i) ? match_steps(&s->match, i) : 0;
    }
    snprintf(line, sizeof line, tr(S_AR_COST_TOTAL), all, s->match.arena.turn);
    grid_print_n(g, 2, TAB_Y + 1, line, SCREEN_COLS - 38, st[ST_WARM]);
    static const StrId names[3] = {S_MO_FILTER_ALL, S_MO_FILTER_ALLOCS, S_MO_FILTER_HOT};
    snprintf(line, sizeof line, tr(S_MO_FILTER), tr(names[filter]));
    grid_print_n(g, SCREEN_COLS - 34, TAB_Y + 1, line, 32, st[ST_DIM]);
    grid_print_n(g, 2, TAB_Y + 2, tr(S_AR_COST_HEAD), SCREEN_COLS - 4, st[ST_DIM]);
    if (!monitor_has_reports(s)) {
        grid_print_wrapped(g, 2, TAB_Y + 4, SCREEN_COLS - 4, 2, tr(S_MO_NO_REPORTS), st[ST_DIM]);
        return;
    }
    for (int i = first; i < shown && i - first < room; i++) {
        const ProfileRow *r = &rows[order[i]];
        const int y = TAB_Y + 3 + i - first;
        const Style row = st[i == chosen ? ST_SEL : ST_TEXT];
        const char *path = "?";
        char code[160];
        bot_source_at(bot, r->fn->file_index, &path);
        bot_line_at(bot, r->fn->file_index, r->hot_line, code, sizeof code);
        grid_hline(g, 1, y, SCREEN_COLS - 2, ' ', row);
        snprintf(line, sizeof line, "%-18.18s %5d %3d%% %4d %3d", r->fn->name, r->steps,
                 total > 0 ? (int)(100LL * r->steps / total) : 0, r->calls, r->allocs);
        grid_print(g, 2, y, line, row);
        graph_level(g, 41, y, 7, r->steps, total, PAL_AMBER);
        snprintf(line, sizeof line, "%s:%d  %s", path, r->hot_line, code);
        grid_print_n(g, 50, y, line, SCREEN_COLS - 52, row);
    }
}

/* The rats that thought the most, with how hot their heads are. */
static void draw_thinkers(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const int budget = bot_budget(a, SIDE_COLONY);
    bool done[ARENA_MAX_UNITS] = {false};
    char line[120];
    grid_pane(g, 0, at.low_y, at.rats_w, at.low_h, tr(S_MO_WIN_THINKERS), BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_MO_THINKERS_HEAD), budget);
    grid_print_n(g, 2, at.low_y + 1, line, at.rats_w - 4, st[ST_DIM]);
    for (int row = 0; row < at.low_h - 3; row++) {
        int top = -1;
        for (int i = 0; i < a->unit_count; i++) {
            if (session_runs(s, i) && a->units[i].alive && !done[i] && (top < 0 || match_steps(&s->match, i) > match_steps(&s->match, top))) {
                top = i;
            }
        }
        if (top < 0) {
            return;
        }
        done[top] = true;
        const int steps = match_steps(&s->match, top);
        const int y = at.low_y + 2 + row;
        snprintf(line, sizeof line, "r%-4d %5d", a->units[top].id, steps);
        grid_print(g, 2, y, line, st[top == s->rat ? ST_WARM : ST_TEXT]);
        graph_level(g, 14, y, 18, steps, budget, steps * 2 > budget ? PAL_FAULT : PAL_AMBER);
        if (session_battle(s)) {
            const int heat = a->units[top].heat;
            snprintf(line, sizeof line, tr(S_MO_HEAT), heat * 100 / HEAT_MAX);
            grid_print_n(g, 34, y, line, at.rats_w - 35, st[heat * 10 >= HEAT_MAX * 7 ? ST_FAULT : ST_DIM]);
        }
    }
}

static void draw_curve(const ArenaSession *s, Grid *g)
{
    static int values[MATCH_MAX_TURNS];
    const Style *st = arena_styles();
    const Ledger *l = &s->ledger;
    const GraphBox box = {at.curve_x + 2, at.low_y + 3, at.curve_w - 4, at.low_h - 5};
    int most = 0;
    char line[160];
    for (int t = 1; t <= l->last; t++) {
        values[t - 1] = l->at[t - 1].rats > 0 ? (l->at[t].steps - l->at[t - 1].steps) / l->at[t - 1].rats : 0;
        most = values[t - 1] > most ? values[t - 1] : most;
    }
    grid_pane(g, at.curve_x, at.low_y, at.curve_w, at.low_h, tr(S_MO_WIN_STEPS), BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_MO_STEPS_MOST), most, l->last > 0 ? values[l->last - 1] : 0);
    grid_print_n(g, at.curve_x + 2, at.low_y + 1, line, at.curve_w - 4, st[ST_DIM]);
    graph_draw(g, box, values, l->last, most, PAL_AMBER);
    graph_rebuilds(g, box, &s->waste);
}

void profiler_draw(ArenaSession *s, Grid *g)
{
    static Split lines_split, low_split;
    const SplitRow lines = split_lines(&lines_split, TAB_Y, TAB_H, 0, 2, (SplitPane[]){{14, 6}, {0, 7}});
    const SplitRow low = split_columns(&low_split, 0, SCREEN_COLS, 0, 2, (SplitPane[]){{44, 20}, {0, 20}});
    at.costs_h = lines.size[0];
    at.low_y = lines.at[1];
    at.low_h = lines.size[1];
    at.rats_w = low.size[0];
    at.curve_x = low.at[1];
    at.curve_w = low.size[1];
    draw_costs(s, g);
    draw_thinkers(s, g);
    draw_curve(s, g);
    split_show(g, &lines, 0, SCREEN_COLS - 1);
    split_show(g, &low, at.low_y, TAB_Y + TAB_H - 1);
}
