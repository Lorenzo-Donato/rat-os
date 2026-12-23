/* F1 Operations: the panels beside the board. */
#include <stdio.h>

#include "core/i18n.h"
#include "scenes/arena/board.h"
#include "scenes/arena/ops_parts.h"
#include "scenes/arena/replay.h"
#include "scenes/arena/report.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/side_panels.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"
#include "term/split.h"

/* --- drawing ---------------------------------------------------------------- */

enum { SIDE_W = SCREEN_COLS - BOARD_W, LEFT_W = 34, CELL_H = 6, CONTROL_H = 6, GOAL_H = 7, STATE_H = 8, LENS_H = 7 };

static void unit_label(const Unit *u, char *out, size_t size)
{
    snprintf(out, size, tr(u->side == SIDE_COLONY ? S_UNIT_RAT : u->side == SIDE_RIVAL ? S_UNIT_RIVAL : S_UNIT_BUG), u->id);
}

static void building_text(const Arena *a, int x, int y, char *out, size_t size)
{
    int b = arena_building_at(a, x, y);
    if (b < 0 || !a->colony[SIDE_COLONY].visible[y][x]) {
        snprintf(out, size, "%s", tr(S_AR_TILE_BUILDING_FAR));
    } else if (a->buildings[b].work > 0) {
        snprintf(out, size, tr(S_AR_TILE_SITE), kind_name(a->buildings[b].kind), a->buildings[b].work);
    } else {
        const Building *work = &a->buildings[b];
        int hp = arena_integrity(a, work);
        StrId state = hp > 100 ? S_BRACED : hp == 100 ? S_INTACT : hp <= 25 ? S_CRITICAL : S_DAMAGED;
        snprintf(out, size, tr(S_AR_TILE_BUILDING), kind_name(work->kind), work->level, work->hp, hp, tr(state));
    }
}

/* A mark of the round's task. */
static bool mark_text(const Arena *a, int x, int y, char *out, size_t size)
{
    const int i = a->run ? task_mark_at(a, SIDE_COLONY, x, y) : -1;
    if (i < 0) {
        return false;
    }
    const RunSide *r = &a->colony[SIDE_COLONY].run;
    const bool done = r->solved > 0 || (a->task.kind == TASK_SUPPLY ? r->lit[i] >= a->task.value[i] : r->lit[i] > 0);
    snprintf(out, size, tr(S_RN_MARK), i, a->task.value[i], tr(done ? S_RN_MARK_DONE : S_RN_MARK_OPEN));
    return true;
}

/* An object the colony knows of. */
static bool find_text(const Arena *a, int x, int y, char *out, size_t size)
{
    for (int i = 0; i < a->find_count; i++) {
        const Find *f = &a->finds[i];
        if (f->known[SIDE_COLONY] && f->x == x && f->y == y) {
            char item[48];
            item_label(f->item, f->quality, item, sizeof item);
            snprintf(out, size, tr(S_AR_TILE_FIND), item, item_effect(f->item, f->quality));
            return true;
        }
    }
    return false;
}

static void tile_text(const Arena *a, int x, int y, char *out, size_t size)
{
    const Colony *c = &a->colony[SIDE_COLONY];
    if (mark_text(a, x, y, out, size) || find_text(a, x, y, out, size)) {
        return;
    }
    switch (c->seen[y][x]) {
    case TILE_UNKNOWN: snprintf(out, size, "%s", tr(S_AR_TILE_UNKNOWN)); break;
    case TILE_WALL: snprintf(out, size, "%s", tr(S_AR_TILE_WALL)); break;
    case TILE_CRUMBS: snprintf(out, size, tr(S_AR_TILE_CRUMBS), a->amount[y][x]); break;
    case TILE_GROVE: snprintf(out, size, tr(S_AR_TILE_GROVE), a->amount[y][x]); break;
    case TILE_HEAP: snprintf(out, size, tr(S_AR_TILE_HEAP), a->amount[y][x]); break;
    case TILE_NEST: snprintf(out, size, tr(S_AR_TILE_NEST), c->stored); break;
    case TILE_RIVAL_NEST: snprintf(out, size, "%s", tr(S_AR_TILE_RIVAL_NEST)); break;
    case TILE_CORRUPT: snprintf(out, size, tr(S_AR_TILE_CORRUPT), a->amount[y][x]); break;
    case TILE_BUILDING: building_text(a, x, y, out, size); break;
    default: snprintf(out, size, "%s", tr(S_AR_TILE_FLOOR)); break;
    }
}

/* The call that would act on the cell, if it is beside the rat followed. */
static bool call_for_cell(const ArenaSession *s, int x, int y, char *out, size_t size)
{
    const Arena *a = &s->match.arena;
    const Unit *rat = &a->units[s->rat];
    for (int d = 0; d < DIR_COUNT && rat->alive; d++) {
        if (rat->x + dir_dx(d) == x && rat->y + dir_dy(d) == y) {
            char call[40];
            Intent in = {session_natural_action(a, x, y), d, 0, 0};
            arena_intent_text(&in, call, sizeof call);
            snprintf(out, size, "r%d: %s", rat->id, call);
            return true;
        }
    }
    return false;
}

/* A rat of a battle in two lines: what it can still take, and what it
 * still has. How tired a rival is stays its own business. */
static void draw_fighter(const Unit *u, Grid *g, int x, int y, int w)
{
    const Style *st = arena_styles();
    char line[96];
    snprintf(line, sizeof line, tr(S_ST_HEALTH), kind_name(u->kind), u->id, u->hp, u->max_hp);
    grid_print_n(g, x, y, line, w, st[ST_TEXT]);
    int at = x;
    if (u->cargo_max > 0) {
        snprintf(line, sizeof line, tr(S_ST_LOAD), u->cargo, u->cargo_max, "");
        at += grid_print(g, at, y + 1, line, st[ST_TEXT]);
        grid_put(g, at, y + 1, u->cargo > 0 ? stock_mark(u->load) : ' ', st[ST_WARM]);
        at += 2;
    }
    if (u->side == SIDE_COLONY) {
        bool tired = u->breath * 4 < arena_breath_max(u);
        snprintf(line, sizeof line, tr(S_ST_BREATH), u->breath, arena_breath_max(u));
        grid_print_n(g, at, y + 1, line, x + w - at, st[tired ? ST_FAULT : ST_TEXT]);
    }
}

static void draw_cell_info(const ArenaSession *s, Grid *g, int x0, int y0, int w, int h)
{
    const Arena *a = &s->match.arena;
    const Style *st = arena_styles();
    grid_pane(g, x0, y0, w, h, tr(S_AR_WIN_CELL), BOX_SINGLE, st[ST_FRAME]);
    int x = ops_view.look.cur_x;
    int y = ops_view.look.cur_y;
    char line[128];
    snprintf(line, sizeof line, tr(S_AR_CELL_POS), x, y, x, y, a->colony[SIDE_COLONY].seen[y][x]);
    grid_print_n(g, x0 + 2, y0 + 1, line, w - 4, st[ST_TEXT]);
    const Unit *un = board_unit(a, x, y);
    const bool fighter = un != NULL && session_battle(s) && un->side != SIDE_BUGS;
    if (fighter) {
        stock_wears(un, line, sizeof line); /* it says more than the floor */
    } else {
        tile_text(a, x, y, line, sizeof line);
    }
    grid_print_n(g, x0 + 2, y0 + 2, line, w - 4, st[ST_WARM]);
    if (fighter) {
        draw_fighter(un, g, x0 + 2, y0 + 3, w - 4);
    } else if (un != NULL) {
        char name[32];
        unit_label(un, name, sizeof name);
        snprintf(line, sizeof line, tr(S_AR_UNIT_LINE), name, un->hp, un->max_hp, un->cargo, un->cargo_max);
        grid_print_wrapped(g, x0 + 2, y0 + 3, w - 4, 2, line, st[ST_TEXT]);
    } else if (call_for_cell(s, x, y, line, sizeof line)) {
        grid_print_n(g, x0 + 2, y0 + 3, line, w - 4, st[ST_TEXT]);
    } else {
        grid_print_wrapped(g, x0 + 2, y0 + 3, w - 4, 2, tr(a->colony[SIDE_COLONY].visible[y][x] ? S_AR_NOBODY : S_AR_HIDDEN), st[ST_DIM]);
    }
}

/* "1 erro  2 dano ...", the chosen ones bright. Returns the rows used. */
static int draw_stops(const Playback *p, Grid *g, int x, int y)
{
    static const StrId names[STOP_CHOICES] = {S_AR_STOP_ERROR, S_AR_STOP_DAMAGE, S_AR_STOP_ENEMY,
                                              S_AR_STOP_REFUSED, S_AR_STOP_DEPLETED, S_AR_STOP_DELIVERED};
    const Style *st = arena_styles();
    int at = x;
    for (int i = 0; i < STOP_CHOICES; i++) {
        char label[24];
        snprintf(label, sizeof label, "%d %s ", i + 1, tr(names[i]));
        at = i == STOP_CHOICES / 2 ? x : at;
        at += grid_print(g, at, y + i / (STOP_CHOICES / 2), label, (p->stops & ops_stop_flags[i]) != 0 ? st[ST_WARM] : st[ST_DIM]);
    }
    return 2;
}

/* Paused, one turn at a time, or going on by itself: never two of them. */
static StrId state_text(const Playback *p)
{
    if (!playback_runs(p)) {
        return p->state == PLAY_STEPPING ? S_AR_STEPPING : S_AR_PAUSED;
    }
    return p->mode == MODE_AUTO ? S_AR_RUNS_ALONE : S_AR_RUNNING;
}

static void ops_draw_control(const ArenaSession *s, Grid *g, int y0, int width, int h)
{
    const Style *st = arena_styles();
    grid_pane(g, BOARD_X, y0, width, h, tr(S_AR_WIN_CONTROL), BOX_SINGLE, st[ST_FRAME]);
    const bool runs = playback_runs(&s->play);
    const bool waits = !runs && s->match.arena.outcome == OUTCOME_RUNNING;
    const StrId modes[] = {S_AR_MODE_MANUAL, s->match.arena.round_every > 0 ? S_AR_MODE_SEMI_ROUNDS : S_AR_MODE_SEMI,
                           waits ? S_AR_MODE_AUTO_WAITS : desk_run(s) ? S_RN_MODE_AUTO : S_AR_MODE_AUTO};
    int y = y0 + 1;
    y += grid_print_wrapped(g, BOARD_X + 2, y, width - 4, 2, tr(modes[s->play.mode]), st[ST_TEXT]);
    if (s->play.mode == MODE_SEMI) {
        y += draw_stops(&s->play, g, BOARD_X + 2, y);
    }
    char line[128];
    snprintf(line, sizeof line, tr(state_text(&s->play)), session_rate(s));
    grid_print_n(g, BOARD_X + 2, y++, line, width - 4, runs ? st[ST_WARM] : st[ST_DIM]);
    if (y >= y0 + h - 1) {
        return; /* the stops took the room */
    }
    if (session_sealed(s)) {
        grid_print_n(g, BOARD_X + 2, y++, tr(session_stale(s) ? S_AU_SEALED_OTHER : S_AU_SEALED), width - 4, st[ST_WARM]);
    } else if (s->build_number > 0 && session_stale(s)) {
        grid_print_n(g, BOARD_X + 2, y++, tr(S_AR_BUILD_OLD), width - 4, st[ST_WARM]);
    } else if (s->bot.ok) {
        snprintf(line, sizeof line, tr(S_AR_BUILD_SHORT), s->build_number, s->bot.result.warning_count);
        grid_print_n(g, BOARD_X + 2, y++, line, width - 4, s->bot.result.warning_count > 0 ? st[ST_WARM] : st[ST_DIM]);
    } else {
        grid_print_n(g, BOARD_X + 2, y++, tr(s->build_number == 0 ? S_AR_BUILD_NONE : S_AR_BUILD_FAIL),
                     width - 4, s->build_number == 0 ? st[ST_DIM] : st[ST_FAULT]);
    }
    snprintf(line, sizeof line, "seed %u", s->match.start.seed);
    if (y < y0 + h - 1) {
        grid_print_n(g, BOARD_X + 2, y, line, width - 4, st[ST_DIM]);
    }
}

/* What the rat did last: an action with its line, an error, or nothing. */
static void doing_text(const Unit *u, const BotReport *r, char *out, size_t size)
{
    if (!u->alive) {
        snprintf(out, size, "%s", tr(S_AR_FALLEN));
    } else if (r->failed) {
        snprintf(out, size, tr(S_AR_ERR_AT), r->error.line);
    } else {
        char act[32];
        arena_intent_text(&r->intent, act, sizeof act);
        if (r->intent.kind == ACT_NONE || r->intent.line == 0) {
            snprintf(out, size, "%s", act);
        } else {
            snprintf(out, size, "%s l.%d", act, r->intent.line);
        }
    }
}

/* How hot its head is, in six marks. Only a battle heats anyone. */
static void draw_heat(const Unit *u, Grid *g, int x, int y)
{
    enum { MARKS = 6 };
    const int lit = (u->heat * MARKS + HEAT_MAX / 2) / HEAT_MAX;
    const PaletteIndex color = u->heat * 10 >= HEAT_MAX * 7 ? PAL_FAULT : u->heat * 10 >= HEAT_MAX * 4 ? PAL_AMBER : PAL_PHOSPHOR;
    for (int i = 0; i < MARKS; i++) {
        grid_put(g, x + i, y, i < lit ? 0x2588 : 0xB7, arena_ink(i < lit ? color : PAL_DIM));
    }
}

static void draw_rat_row(const ArenaSession *s, Grid *g, int i, int y, int sw)
{
    const Style *st = arena_styles();
    const Unit *u = &s->match.arena.units[i];
    const BotReport *r = &s->match.reports[i];
    char act[48];
    char line[160];
    if (session_runs(s, i)) {
        doing_text(u, r, act, sizeof act);
    } else {
        snprintf(act, sizeof act, "%s", tr(S_BT_ALLY_RAT));
    }
    snprintf(line, sizeof line, "%c%-5d %d/%-3d %d/%-4d (%2d,%2d)  %-22.22s %5d", kind_letter(u->kind), u->id, u->hp, u->max_hp,
             u->cargo, u->cargo_max, u->x, u->y, act, r->steps);
    Style row = i == s->rat && u->alive ? st[ST_SEL] : !u->alive ? st[ST_DIM] : r->failed ? st[ST_FAULT] : st[ST_TEXT];
    grid_print_n(g, g->cols - sw + 2, y, line, sw - 4, row);
    if (session_battle(s)) {
        if (sw >= 24) grid_put(g, g->cols - sw + 20, y, u->cargo > 0 ? stock_mark(u->load) : ' ', row);
        draw_heat(u, g, g->cols - 9, y);
    }
}

static bool in_list(const ArenaSession *s, const Unit *u)
{
    return u->side == SIDE_COLONY && (u->alive || !session_battle(s));
}

/* The height of the list of rats, until the player chooses another. */
static int colony_height(const ArenaSession *s)
{
    const int most = session_battle(s) ? 5 : 6;
    const Arena *a = &s->match.arena;
    int count = 0;
    for (int i = 0; i < a->unit_count; i++) {
        count += in_list(s, &a->units[i]);
    }
    return 3 + (count < most ? count : most);
}

/* The rats, with the one followed always in the window. A big colony
 * leaves the fallen out. */
static void draw_colony(const ArenaSession *s, Grid *g, int sw, int h)
{
    const Arena *a = &s->match.arena;
    const Style *st = arena_styles();
    int shown[ARENA_MAX_UNITS];
    int count = 0;
    int at = 0;
    for (int i = 0; i < a->unit_count; i++) {
        if (in_list(s, &a->units[i])) {
            at = i == s->rat ? count : at;
            shown[count++] = i;
        }
    }
    const int rows = count < h - 3 ? count : h - 3;
    int first = at >= rows ? at - rows + 1 : 0;
    char title[120];
    snprintf(title, sizeof title, tr(S_AR_WIN_COLONY), arena_colony_alive(a));
    grid_pane(g, g->cols - sw, BOARD_Y, sw, h, title, BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, g->cols - sw + 2, BOARD_Y + 1, tr(S_AR_COL_HEADER), sw - 4, st[ST_DIM]);
    if (session_battle(s)) {
        grid_print(g, g->cols - 9, BOARD_Y + 1, tr(S_AR_COL_HEAT), st[ST_DIM]);
    }
    for (int k = 0; k < rows; k++) {
        draw_rat_row(s, g, shown[first + k], BOARD_Y + 2 + k, sw);
    }
}

static void draw_events(const Match *m, Grid *g, int y0, int sw, int h)
{
    const Style *st = arena_styles();
    if (h < 3) {
        return;
    }
    grid_window(g, g->cols - sw, y0, sw, h, tr(S_AR_WIN_EVENTS), BOX_SINGLE, st[ST_FRAME]);
    int rows = h - 2;
    int kept = match_events_kept(m);
    ops_view.log_rows = rows;
    int limit = kept > rows ? kept - rows : 0;
    ops_view.log_scroll = ops_view.log_scroll < 0 ? 0 : ops_view.log_scroll > limit ? limit : ops_view.log_scroll;
    if (ops_view.log_scroll < limit) grid_put(g, g->cols - 2, y0 + 1, 0x2191, st[ST_FRAME]);
    if (ops_view.log_scroll > 0) grid_put(g, g->cols - 2, y0 + rows, 0x2193, st[ST_FRAME]);
    int last = kept - 1 - ops_view.log_scroll;
    int first = last - rows + 1;
    if (first < 0) {
        first = 0;
    }
    int y = y0 + 1;
    for (int k = first; k <= last; k++) {
        const PastEvent *p = match_event(m, k);
        char text[220];
        char line[240];
        arena_event_text(&m->arena, &p->ev, text, sizeof text);
        snprintf(line, sizeof line, "%3d %s", p->turn, text);
        grid_print_n(g, g->cols - sw + 2, y++, line, sw - 4, arena_event_style(p->ev.kind));
    }
}

/* The map on the whole screen, with the little one beside it. */
void ops_draw_wide(const ArenaSession *s, Grid *g)
{
    static Split columns_split, side_split;
    const int height = g->rows - 2 - BOARD_Y;
    const SplitRow columns = split_columns(&columns_split, 0, g->cols, 0, 2, (SplitPane[]){{0, 30}, {28, 20}});
    const SplitRow side = split_lines(&side_split, BOARD_Y, height, 0, 3,
                                      (SplitPane[]){{session_battle(s) ? 12 : 14, 5}, {CELL_H, 4}, {0, 5}});
    const int x = columns.at[1], w = columns.size[1];
    board_draw_in(s, g, &ops_view.look, 0, BOARD_Y, columns.size[0], height);
    board_draw_minimap(s, g, &ops_view.look, x, side.at[0], w, side.size[0]);
    draw_cell_info(s, g, x, side.at[1], w, side.size[1]);
    if (session_battle(s)) {
        battle_small_draw(s, g, x, side.at[2], w, side.size[2]);
    } else {
        ops_view.hint_scroll = objective_draw(s, g, x, side.at[2], w, side.size[2], ops_view.hint_scroll);
    }
    split_show(g, &columns, BOARD_Y, g->rows - 3);
    split_show(g, &side, x, g->cols - 1);
}

/* The board, the cell looked at and the controls. */
static void draw_left(const ArenaSession *s, Grid *g, int w)
{
    static Split split;
    const SplitRow lines = split_lines(&split, BOARD_Y, g->rows - 2 - BOARD_Y, 0, 3,
                                       (SplitPane[]){{0, 6}, {CELL_H, 4}, {CONTROL_H, 4}});
    board_draw(s, g, &ops_view.look, w, lines.size[0]);
    draw_cell_info(s, g, BOARD_X, lines.at[1], w, lines.size[1]);
    ops_draw_control(s, g, lines.at[2], w, lines.size[2]);
    split_show(g, &lines, BOARD_X, w - 1);
}

/* The rats, how it goes, and the round that starts or what one rat did. */
static void draw_right(ArenaSession *s, Grid *g, int x, int w)
{
    static Split round_split, turn_split;
    const bool battle = session_battle(s);
    const bool news = round_is_new(s);
    const SplitPane colony = {colony_height(s), 4};
    const SplitPane state = battle ? (SplitPane){STATE_H, 4} : (SplitPane){GOAL_H, 5};
    const int height = g->rows - 2 - BOARD_Y;
    const SplitRow lines = news ? split_lines(&round_split, BOARD_Y, height, 0, 3, (SplitPane[]){colony, state, {0, 6}})
                                : split_lines(&turn_split, BOARD_Y, height, 0, 4, (SplitPane[]){colony, state, {LENS_H, 4}, {0, 3}});
    draw_colony(s, g, w, lines.size[0]);
    if (battle && s->replaying) {
        replay_draw(s, g, x, lines.at[1], w, lines.size[1]);
    } else if (battle) {
        battle_state_draw(s, g, x, lines.at[1], w, lines.size[1]);
    } else {
        ops_view.hint_scroll = objective_draw(s, g, x, lines.at[1], w, lines.size[1], ops_view.hint_scroll);
    }
    if (news) {
        (desk_run(s) ? run_draw : round_draw)(s, g, x, lines.at[2], w, lines.size[2]);
    } else {
        lens_draw(s, g, x, lines.at[2], w, lines.size[2]);
        draw_events(&s->match, g, lines.at[3], w, lines.size[3]);
    }
    split_show(g, &lines, x, g->cols - 1);
}

void ops_draw_panels(ArenaSession *s, Grid *g)
{
    static Split split;
    const int side = SIDE_W < g->cols - LEFT_W ? SIDE_W : g->cols - LEFT_W;
    const SplitRow columns = split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{0, 20}, {side, 32}});
    const int x = columns.at[1], w = columns.size[1];
    draw_left(s, g, columns.size[0]);
    if (session_battle(s) && !s->replaying && s->match.arena.outcome != OUTCOME_RUNNING) {
        report_draw(s, g, x, BOARD_Y, w, g->rows - 2 - BOARD_Y);
    } else {
        draw_right(s, g, x, w);
    }
    split_show(g, &columns, BOARD_Y, g->rows - 3);
}
