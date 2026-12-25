#include "scenes/arena/bench_view.h"

#include <stdio.h>
#include <stdlib.h>

#include "app/keys.h"
#include "battle/bench.h"
#include "battle/conquest.h"
#include "core/i18n.h"
#include "scenes/arena/ui.h"
#include "term/split.h"

enum { TOP = 1, FEWEST = 8 };

/* The panes, as the player left them. */
static struct {
    int h, rows; /* of the list, and the maps it shows */
    int list_w, side_x, side_w, sum_h, curve_h;
} at = {.rows = 1};

static struct {
    bool open, ecology;
    int maps;          /* asked for */
    int row;
    Commander other;   /* of a program */
    RunOther against;  /* of a run */
    Bench bench;       /* large */
} view = {.maps = 16, .other = {BY_NOBODY, 0}};

bool bench_view_open(void)
{
    return view.open;
}

void bench_view_close(void)
{
    if (view.open) {
        bench_free(&view.bench);
        view.open = false;
    }
}

/* Without a run before it, or with one of another size, it is compared
 * with its own first round. False if there is no run to repeat. */
static bool again_with_runs(ArenaSession *s)
{
    if (!bench_start_run(&view.bench, view.against, view.maps)) {
        view.against = RUN_ONCE;
        if (view.bench.broken[BENCH_NOW] || !bench_start_run(&view.bench, view.against, view.maps)) {
            session_say(s, "%s", tr(S_BR_NONE));
            return false;
        }
        session_say(s, "%s", tr(S_BR_ONLY_ONE));
        return true;
    }
    s->status[0] = 0;
    return true;
}

static void run_again(ArenaSession *s)
{
    const Battles next = battle_next();
    view.row = 0;
    if (view.bench.scripted) {
        again_with_runs(s);
        return;
    }
    if (bench_start(&view.bench, &next, &s->project->wt, view.other, view.maps)) {
        s->status[0] = 0;
    } else {
        session_say(s, "%s", tr(view.bench.broken[BENCH_NOW] ? S_LG_NO_BUILD : S_BN_BROKEN));
    }
}

static void open_bench(ArenaSession *s)
{
    view.ecology = false;
    if (!battles()->free) {
        view.row = 0;
        view.open = again_with_runs(s);
        return;
    }
    if (!session_save(s, true)) {
        return;
    }
    if (view.other.by != BY_NOBODY && !commander_exists(view.other)) {
        view.other = (Commander){BY_NOBODY, 0};
    }
    view.open = true;
    bench_free(&view.bench);
    run_again(s);
}

static void choose(ArenaSession *s)
{
    const int side = key_hit(KEY_RIGHT) - key_hit(KEY_LEFT);
    int maps = view.maps;
    int ch;
    while ((ch = key_char()) != 0) {
        maps = (ch == '+' || ch == '=') && maps < BENCH_MOST ? maps * 2 : ch == '-' && maps > FEWEST ? maps / 2 : maps;
    }
    if (side != 0) {
        if (view.bench.scripted) {
            view.against = view.against == RUN_ONCE ? RUN_BEFORE : RUN_ONCE;
        } else {
            view.other = bench_next_other(view.other, side);
        }
    }
    if (side != 0 || maps != view.maps) {
        view.maps = maps;
        run_again(s);
    }
}

bool bench_view_input(ArenaSession *s, bool *start)
{
    *start = false;
    if (IsKeyPressed(KEY_C) && !key_ctrl()) {
        key_discard_text();
        if (view.open) {
            bench_view_close();
        } else {
            open_bench(s);
        }
        return true;
    }
    if (!view.open) {
        return false;
    }
    if (IsKeyPressed(KEY_E) && !key_ctrl()) view.ecology = !view.ecology;
    choose(s);
    const double began = GetTime();
    while (bench_step(&view.bench, 4) && GetTime() - began < 0.012) {
    }
    const int pairs = bench_pairs(&view.bench);
    view.row += key_hit(KEY_DOWN) - key_hit(KEY_UP) + reading_delta(at.rows);
    view.row = view.row >= pairs ? pairs - 1 : view.row;
    view.row = view.row < 0 ? 0 : view.row;
    if (key_enter() && pairs > 0 && !view.bench.scripted) { /* a run draws its own cards when it begins */
        battles()->seed = bench_seed(&view.bench, view.row);
        *start = true;
    }
    return true;
}

StrId bench_view_help(void)
{
    return view.bench.scripted ? S_BR_HELP : S_BN_HELP;
}

/* --- drawing -------------------------------------------------------------------------- */

/* The same screen compares programs or runs, and says which. */
static const char *say(StrId program, StrId run)
{
    return tr(view.bench.scripted ? run : program);
}

static int ahead(const BenchGame *m)
{
    return m->mine - m->theirs;
}

/* From the middle: to the right, the code as it is now did better. */
static void draw_gap(Grid *g, int x, int y, int gap, int most)
{
    enum { HALF = 6 };
    const int n = most > 0 ? (abs(gap) * HALF + most - 1) / most : 0;
    for (int i = -HALF; i <= HALF; i++) {
        const bool lit = gap > 0 ? i > 0 && i <= n : i < 0 && -i <= n;
        grid_put(g, x + HALF + i, y, i == 0 ? 0x2502 : lit ? 0x2588 : ' ', arena_ink(i == 0 ? PAL_DIM : gap > 0 ? PAL_AMBER : PAL_FAULT));
    }
}

static void draw_maps(Grid *g)
{
    const Style *st = arena_styles();
    const Bench *b = &view.bench;
    const int pairs = bench_pairs(b);
    const int first = view.row >= at.rows ? view.row - at.rows + 1 : 0;
    int most = 1;
    char line[160];
    for (int i = 0; i < pairs; i++) {
        const int gap = abs(ahead(&b->at[i][BENCH_NOW]) - ahead(&b->at[i][BENCH_OTHER]));
        most = gap > most ? gap : most;
    }
    snprintf(line, sizeof line, tr(S_BN_MAPS), pairs, b->maps);
    grid_pane(g, 0, TOP, at.list_w, at.h, line, BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, TOP + 1, say(S_BN_MAPS_HEAD, S_BR_MAPS_HEAD), at.list_w - 4, st[ST_DIM]);
    for (int i = first; i < pairs && i - first < at.rows; i++) {
        const BenchGame *now = &b->at[i][BENCH_NOW];
        const BenchGame *other = &b->at[i][BENCH_OTHER];
        const int y = TOP + 2 + i - first;
        snprintf(line, sizeof line, "%8u", (unsigned)bench_seed(b, i));
        grid_print(g, 2, y, line, st[i == view.row ? ST_SEL : ST_TEXT]);
        snprintf(line, sizeof line, "%+7d", ahead(now));
        grid_print(g, 11, y, line, st[now->outcome == OUTCOME_WON ? ST_WARM : ST_FAULT]);
        snprintf(line, sizeof line, "%+8d", ahead(other));
        grid_print(g, 19, y, line, st[other->outcome == OUTCOME_WON ? ST_WARM : ST_FAULT]);
        draw_gap(g, 30, y, ahead(now) - ahead(other), most);
    }
}

static int draw_number(Grid *g, int y, StrId name, int now, int other, int better, const char *unit)
{
    const Style *st = arena_styles();
    const bool cost = name == S_BN_COST || name == S_BN_ACTIVE || name == S_BN_EQUIPPED;
    const int lead = cost && (now < 0 || other < 0) ? 0 : (now - other) * better;
    char line[60];
    grid_print_n(g, at.side_x + 2, y, tr(name), 24, st[ST_TEXT]);
    if (cost && now < 0) snprintf(line, sizeof line, "%8s", "N/A");
    else snprintf(line, sizeof line, "%8d%s", now, unit);
    grid_print(g, at.side_x + 26, y, line, st[lead > 0 ? ST_WARM : lead < 0 ? ST_FAULT : ST_TEXT]);
    if (cost && other < 0) snprintf(line, sizeof line, "%8s", "N/A");
    else snprintf(line, sizeof line, "%8d%s", other, unit);
    grid_print(g, at.side_x + 38, y, line, st[ST_TEXT]);
    return y + 1;
}

/* What may be said of it, and no more than that. */
static void verdict(const Bench *b, char *out, size_t size)
{
    enum { SURE = 5 }; /* in a hundred */
    const BenchDuel d = bench_duel(b);
    const int told = d.now + d.other;
    if (b->match == NULL && bench_pairs(b) == 0) {
        out[0] = 0; /* one of them does not build, and the status line says which */
    } else if (b->match != NULL) {
        snprintf(out, size, tr(S_BN_PLAYING), bench_pairs(b) + 1, b->maps);
    } else if (told == 0) {
        snprintf(out, size, say(S_BN_SAME, S_BR_SAME), d.same);
    } else if (d.luck <= SURE) {
        snprintf(out, size, d.now > d.other ? say(S_BN_BETTER, S_BR_BETTER) : tr(S_BN_WORSE), d.now > d.other ? d.now : d.other, told, d.luck);
    } else {
        snprintf(out, size, say(S_BN_UNSURE, S_BR_UNSURE), d.now, told, d.luck);
    }
}

static void draw_summary(Grid *g)
{
    const Style *st = arena_styles();
    const Bench *b = &view.bench;
    const BenchSum now = bench_sum(b, BENCH_NOW);
    const BenchSum other = bench_sum(b, BENCH_OTHER);
    char name[60];
    char line[300];
    commander_name(b->battle.foe, name, sizeof name);
    snprintf(line, sizeof line, say(S_BN_TITLE, S_BR_TITLE), name, b->battle.setup.size);
    grid_window(g, at.side_x, TOP, at.side_w, at.sum_h, line, BOX_SINGLE, st[ST_WARM]);
    grid_print(g, at.side_x + 2, TOP + at.sum_h - 1, tr(S_BN_ECOLOGY), st[ST_WARM]);
    grid_clip(g, at.side_x, TOP, at.side_w, at.sum_h);
    if (b->scripted) {
        snprintf(name, sizeof name, "%s", tr(b->against == RUN_ONCE ? S_BR_ONCE : S_BR_BEFORE));
    } else {
        bench_other_name(b->other, name, sizeof name);
    }
    grid_print(g, at.side_x + 2, TOP + 1, "< ", st[ST_SEL]);
    const int wide = grid_print_n(g, at.side_x + 4, TOP + 1, name, 20, st[ST_SEL]);
    grid_print(g, at.side_x + 4 + (wide < 20 ? wide : 20), TOP + 1, " >", st[ST_SEL]);
    grid_print(g, at.side_x + 29, TOP + 1, say(S_BN_NOW, S_BR_NOW), st[ST_DIM]);
    grid_print(g, at.side_x + 41, TOP + 1, tr(S_BN_OTHER), st[ST_DIM]);
    int y = TOP + 2;
    if (view.ecology) {
        grid_print_n(g, at.side_x + 2, y++, tr(S_BN_SIGHTINGS), at.side_w - 4, st[ST_DIM]);
        for (int k = 1; k < BUG_COUNT; k++) {
            grid_print(g, at.side_x + 2, y, species_name((Species)k), st[ST_TEXT]);
            snprintf(line, sizeof line, "%5d/%-5d %5d/%-5d", now.sightings[k], now.components[k],
                     other.sightings[k], other.components[k]);
            grid_print_n(g, at.side_x + 25, y++, line, at.side_w - 26, st[ST_TEXT]);
        }
        y = draw_number(g, y, S_BN_LAID, now.traps, other.traps, 0, "");
        y = draw_number(g, y, S_BN_DISARMED, now.disarmed, other.disarmed, 0, "");
        y = draw_number(g, y, S_BN_HYBRIDS, now.hybrids, other.hybrids, 0, "");
        draw_number(g, y, S_BN_RECLAIMED, now.reclaimed, other.reclaimed, 0, "");
        return;
    }
    y = draw_number(g, y, S_BN_WINS, now.wins, other.wins, 1, "");
    y = draw_number(g, y, S_BN_MEAN, now.mean, other.mean, 1, "");
    y = draw_number(g, y, S_BN_MIDDLE, now.middle, other.middle, 1, "");
    y = draw_number(g, y, S_BN_WORST, now.worst, other.worst, 1, "");
    y = draw_number(g, y, S_BN_BEST, now.best, other.best, 1, "");
    y = draw_number(g, y, S_BN_WASTED, now.wasted, other.wasted, -1, "%");
    y = draw_number(g, y, S_BN_COST, now.cost, other.cost, -1, "");
    y = draw_number(g, y, S_BN_FALLEN, now.fallen, other.fallen, -1, "");
    y = draw_number(g, y, S_BN_FAULTS, now.faults, other.faults, -1, "");
    y = draw_number(g, y, S_BN_ACTIVE, now.active ? (int)(now.steps / now.active) : COST_NA,
                    other.active ? (int)(other.steps / other.active) : COST_NA, -1, "");
    draw_number(g, y, S_BN_EQUIPPED, now.active ? (int)(100 * now.worn / now.active) : COST_NA,
                other.active ? (int)(100 * other.worn / other.active) : COST_NA, 0, "%");
}

/* Who was ahead of the rival, turn by turn, on the chosen map. */
static void draw_line(Grid *g, int x, int y, int w, const BenchGame *m, int last, int most)
{
    for (int k = 0; k < w; k++) {
        const int lead = m->lead[last * (k + 1) / w];
        const bool tall = abs(lead) * 2 > most;
        grid_put(g, x + k, y, lead > 0 ? (tall ? 0x2588 : 0x2584) : ' ', arena_ink(PAL_AMBER));
        grid_put(g, x + k, y + 1, lead < 0 ? (tall ? 0x2588 : 0x2580) : 0xB7, arena_ink(lead < 0 ? PAL_FAULT : PAL_DIM));
    }
}

static void draw_curves(Grid *g)
{
    const Style *st = arena_styles();
    const Bench *b = &view.bench;
    const int y = TOP + at.sum_h;
    const int w = at.side_w - 4 - 8;
    char line[300];
    const bool there = bench_pairs(b) > 0;
    snprintf(line, sizeof line, tr(S_BN_CURVES), (unsigned)bench_seed(b, view.row));
    grid_pane(g, at.side_x, y, at.side_w, at.curve_h, line, BOX_SINGLE, st[ST_FRAME]);
    if (there) {
        const BenchGame *now = &b->at[view.row][BENCH_NOW];
        const BenchGame *other = &b->at[view.row][BENCH_OTHER];
        const int last = now->turns > other->turns ? now->turns : other->turns;
        int most = 1;
        for (int t = 1; t <= last; t++) {
            most = abs(now->lead[t]) > most ? abs(now->lead[t]) : most;
            most = abs(other->lead[t]) > most ? abs(other->lead[t]) : most;
        }
        grid_print(g, at.side_x + 2, y + 1, say(S_BN_NOW, S_BR_NOW), st[ST_TEXT]);
        draw_line(g, at.side_x + 10, y + 1, w, now, last, most);
        grid_print(g, at.side_x + 2, y + 4, tr(S_BN_OTHER), st[ST_DIM]);
        draw_line(g, at.side_x + 10, y + 4, w, other, last, most);
        const int turn = bench_parting(b, view.row);
        snprintf(line, sizeof line, tr(turn > 0 ? S_BN_PART : S_BN_NO_PART), turn, last);
        grid_print_wrapped(g, at.side_x + 2, y + 6, at.side_w - 4, 1, line, st[ST_DIM]);
    }
    verdict(b, line, sizeof line);
    grid_print_wrapped(g, at.side_x + 2, y + 8, at.side_w - 4, at.curve_h - 9, line, st[ST_WARM]);
}

bool bench_view_draw(Grid *g)
{
    if (!view.open) {
        return false;
    }
    static Split columns_split, side_split;
    at.h = g->rows - 3;
    at.rows = at.h - 4;
    const SplitRow columns = split_columns(&columns_split, 0, g->cols, 0, 2, (SplitPane[]){{46, 24}, {0, 30}});
    const SplitRow side = split_lines(&side_split, TOP, at.h, 0, 2, (SplitPane[]){{14, 4}, {0, 4}});
    at.list_w = columns.size[0];
    at.side_x = columns.at[1];
    at.side_w = columns.size[1];
    at.sum_h = side.size[0];
    at.curve_h = side.size[1];
    draw_maps(g);
    draw_summary(g);
    draw_curves(g);
    split_show(g, &columns, TOP, TOP + at.h - 1);
    split_show(g, &side, at.side_x, g->cols - 1);
    return true;
}
