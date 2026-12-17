#include "scenes/arena/diag.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "arena/profile.h"
#include "core/i18n.h"
#include "scenes/arena/ui.h"

/* The step shown of the chosen rat's turn, and whose it is. */
static struct {
    int step;
    int turn;
    int rat;
    bool costs;   /* the profile in place of the rat's turn */
} walk;

enum { STEP_H = 4, LIST_W = 30, LIST_H = 10, DETAIL_H = 17, MATCH_Y = 18, MATCH_W = 58, MATCH_H = SCREEN_ROWS - 2 - MATCH_Y };

/* --- input ------------------------------------------------------------------ */

/* The next colony unit in a direction, or the same one at the end. */
static int neighbor_rat(const ArenaSession *s, int from, int step)
{
    for (int i = from + step; i >= 0 && i < s->match.arena.unit_count; i += step) {
        if (session_runs(s, i)) {
            return i;
        }
    }
    return from;
}

void diag_input(ArenaSession *s, App *app)
{
    (void)app;
    const Arena *a = &s->match.arena;
    if (IsKeyPressed(KEY_P)) walk.costs = !walk.costs;
    if (key_hit(KEY_UP)) s->rat = neighbor_rat(s, s->rat, -1);
    if (key_hit(KEY_DOWN)) s->rat = neighbor_rat(s, s->rat, 1);
    if (walk.turn != a->turn || walk.rat != s->rat) {
        walk.step = s->stop_step; /* another turn, or another rat */
        walk.turn = a->turn;
        walk.rat = s->rat;
    }
    int last = s->match.reports[s->rat].trail_count - 1;
    int next = walk.step + key_page();
    next = next > last ? last : next;
    walk.step = next < 0 ? 0 : next;
    key_discard_text();
}

/* --- drawing ---------------------------------------------------------------- */

static void draw_rats(const Match *m, int chosen, Grid *g)
{
    const Style *st = arena_styles();
    grid_window(g, 0, 1, LIST_W, LIST_H, tr(S_AR_WIN_UNITS), BOX_SINGLE, st[ST_FRAME]);
    int y = 2;
    int skip = 0; /* keeps the chosen one in the window */
    for (int i = 0; i <= chosen && i < m->arena.unit_count; i++) {
        skip += m->arena.units[i].side == SIDE_COLONY;
    }
    skip = skip > LIST_H - 2 ? skip - (LIST_H - 2) : 0;
    for (int i = 0; i < m->arena.unit_count && y < LIST_H; i++) {
        const Unit *u = &m->arena.units[i];
        const BotReport *r = &m->reports[i];
        if (u->side != SIDE_COLONY) {
            continue;
        }
        if (skip-- > 0) {
            continue;
        }
        char state[32];
        char line[64];
        snprintf(state, sizeof state, "%s", !u->alive ? tr(S_AR_FALLEN) : r->failed ? tr(S_AR_ERR) : "ok");
        snprintf(line, sizeof line, tr(S_AR_DIAG_ROW), u->id, state, r->steps);
        grid_print_n(g, 2, y++, line, LIST_W - 4, i == chosen ? st[ST_SEL] : r->failed ? st[ST_FAULT] : st[ST_TEXT]);
    }
}

/* Writes lines down the detail window. */
typedef struct {
    Grid *g;
    int y;
} DetailPen;

enum { DETAIL_X = LIST_W + 2, DETAIL_TEXT_W = SCREEN_COLS - LIST_W - 4 };

static void put(DetailPen *pen, const char *line, Style st)
{
    grid_print_n(pen->g, DETAIL_X, pen->y++, line, DETAIL_TEXT_W, st);
}

static void put_wrapped(DetailPen *pen, const char *line, Style st)
{
    pen->y += grid_print_wrapped(pen->g, DETAIL_X, pen->y, DETAIL_TEXT_W, 2, line, st);
}

/* What the program did: calls, steps, the action, what went wrong. */
static void draw_decision(const BotProgram *bot, const BotReport *r, int budget, DetailPen *pen)
{
    const Style *st = arena_styles();
    char line[400];
    snprintf(line, sizeof line, tr(S_AR_D_CALLED), r->called[0] != 0 ? r->called : "-");
    put(pen, line, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_AR_D_STEPS), r->steps, budget);
    put(pen, line, r->steps > budget / 2 ? st[ST_WARM] : st[ST_TEXT]);
    if (r->intent.kind != ACT_NONE) {
        char act[48];
        char where[WT_PATH_BYTES + 12];
        arena_intent_text(&r->intent, act, sizeof act);
        bot_acted_at(bot, r, where, sizeof where);
        snprintf(line, sizeof line, tr(S_AR_D_INTENT), act, where);
    } else {
        snprintf(line, sizeof line, "%s", tr(S_AR_D_NO_INTENT));
    }
    put(pen, line, st[ST_TEXT]);
    if (r->intent.kind != ACT_NONE && r->seen[0] != 0) {
        snprintf(line, sizeof line, tr(S_AR_D_SEEN), r->seen);
        put(pen, line, st[ST_TEXT]);
    }
    if (r->ignored > 0) {
        snprintf(line, sizeof line, tr(S_AR_D_IGNORED), r->ignored, r->ignored_line);
        put_wrapped(pen, line, st[ST_WARM]);
    }
    if (r->failed) {
        vm_format_diag(&r->error, "bot.c", line, sizeof line);
        put_wrapped(pen, line, st[ST_FAULT]);
    }
}

/* What the rat carries between turns: totals and memory. */
static void draw_unit_state(const Unit *u, DetailPen *pen)
{
    const Style *st = arena_styles();
    char line[200];
    snprintf(line, sizeof line, tr(S_AR_D_TOTALS), u->gathered, u->delivered, u->invalid, u->blocked, u->damage_taken);
    put(pen, line, st[ST_DIM]);
    put(pen, tr(S_AR_D_MEMORY), st[ST_DIM]);
    line[0] = 0;
    for (int k = 0; k < ARENA_MEMORY; k++) {
        char item[24];
        snprintf(item, sizeof item, "[%d]=%d  ", k, u->memory[k]);
        strncat(line, item, sizeof line - strlen(line) - 1);
    }
    put(pen, line, st[ST_TEXT]);
}

/* Copies line n of text (from 1), without its indentation. */
static void copy_line(const char *text, int n, char *out, size_t size)
{
    for (; n > 1 && *text != 0; n--) {
        text += strcspn(text, "\n");
        text += *text == '\n';
    }
    text += strspn(text, " \t");
    snprintf(out, size, "%.*s", (int)strcspn(text, "\r\n"), text);
}

/* The turn from the inside: the line of one step and the variables just
 * before it. PgUp and PgDn walk. */
static void draw_step(const BotProgram *bot, const BotReport *r, DetailPen *pen)
{
    const Style *st = arena_styles();
    char line[300];
    if (r->trail_count == 0) {
        put(pen, tr(S_AR_D_NO_STEP), st[ST_DIM]);
        return;
    }
    const BotStep *s = &r->trail[walk.step < r->trail_count ? walk.step : 0];
    const char *path = "?";
    const char *text = bot_source_at(bot, s->file, &path);
    char code[160] = "";
    if (text != NULL) {
        copy_line(text, s->line, code, sizeof code);
    }
    snprintf(line, sizeof line, tr(r->steps > r->trail_count ? S_AR_D_STEP_MORE : S_AR_D_STEP), walk.step + 1, r->trail_count, r->steps);
    put(pen, line, st[ST_DIM]);
    snprintf(line, sizeof line, "%s:%d  %s", path, s->line, code);
    bool acted = r->intent.kind != ACT_NONE && r->acted_in == s->file && r->intent.line == s->line;
    put(pen, line, st[acted ? ST_WARM : ST_TEXT]);
    put(pen, s->vars[0] != 0 ? s->vars : tr(S_MEM_NONE), st[ST_TEXT]);
}

static void draw_detail(const Match *m, const BotProgram *bot, int chosen, Grid *g)
{
    const Style *st = arena_styles();
    const Unit *u = chosen < m->arena.unit_count ? &m->arena.units[chosen] : NULL;
    char title[48];
    snprintf(title, sizeof title, tr(S_AR_WIN_DETAIL), u != NULL ? u->id : 0);
    grid_window(g, LIST_W, 1, SCREEN_COLS - LIST_W, DETAIL_H, title, BOX_SINGLE, st[ST_FRAME]);
    if (u == NULL) {
        return;
    }
    const BotReport *r = &m->reports[chosen];
    DetailPen pen = {g, 2};
    draw_decision(bot, r, bot_budget(&m->arena, SIDE_COLONY), &pen);
    draw_unit_state(u, &pen);
    put(&pen, tr(S_AR_D_OUTPUT), st[ST_DIM]);
    grid_print_wrapped(g, DETAIL_X, pen.y, DETAIL_TEXT_W, DETAIL_H - STEP_H - pen.y, r->output[0] != 0 ? r->output : "-", st[ST_TEXT]);
    pen.y = DETAIL_H - STEP_H + 1;
    draw_step(bot, r, &pen);
}

/* Which functions the last turn's steps went to, all rats together. */
static void draw_costs(const Match *m, const BotProgram *bot, Grid *g)
{
    static ProfileRow rows[VM_MAX_FUNCS];
    const Style *st = arena_styles();
    int total;
    int count = profile_turn(bot, &m->arena, SIDE_COLONY, m->reports, rows, &total);
    char line[300];
    DetailPen pen = {g, 2};
    grid_window(g, LIST_W, 1, SCREEN_COLS - LIST_W, DETAIL_H, tr(S_AR_WIN_COSTS), BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_AR_COST_TOTAL), total, m->arena.turn);
    put(&pen, line, st[ST_TEXT]);
    put(&pen, tr(S_AR_COST_HEAD), st[ST_DIM]);
    for (int i = 0; i < count && pen.y < DETAIL_H; i++) {
        const ProfileRow *r = &rows[i];
        const char *path;
        char code[160] = "";
        const char *text = bot_source_at(bot, r->fn->file_index, &path);
        if (text != NULL) {
            copy_line(text, r->hot_line, code, sizeof code);
        }
        snprintf(line, sizeof line, "%-18.18s %6d %3d%%  %4d: %s", r->fn->name, r->steps,
                 total > 0 ? (int)(100LL * r->steps / total) : 0, r->hot_line, code);
        put(&pen, line, st[i == 0 ? ST_WARM : ST_TEXT]);
    }
}

static void draw_match_row(Grid *g, int y, const char *label, const MatchSummary *m, Style st)
{
    char line[200];
    snprintf(line, sizeof line, "%-10s %6d %6d %6d %8d %8d", label, m->build, m->turn, m->stored, m->steps, m->refused);
    grid_print_n(g, 2, y, line, MATCH_W - 4, st);
}

/* This match against the one before, side by side in columns. */
static void draw_comparison(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    MatchSummary now = match_summary(&s->match, s->build_number);
    grid_window(g, 0, MATCH_Y, MATCH_W, MATCH_H, tr(S_AR_WIN_MATCH), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, MATCH_Y + 1, tr(S_AR_D_TABLE), MATCH_W - 4, st[ST_DIM]);
    draw_match_row(g, MATCH_Y + 2, tr(S_AR_D_THIS), &now, st[ST_TEXT]);
    if (s->match.previous.valid) {
        draw_match_row(g, MATCH_Y + 3, tr(S_AR_D_BEFORE), &s->match.previous, st[ST_DIM]);
    } else {
        grid_print_wrapped(g, 2, MATCH_Y + 3, MATCH_W - 4, 3, tr(S_AR_D_NO_BEFORE), st[ST_DIM]);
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
    const int x = MATCH_W + 2;
    const int w = SCREEN_COLS - MATCH_W - 4;
    grid_window(g, MATCH_W, MATCH_Y, SCREEN_COLS - MATCH_W, MATCH_H, tr(S_AR_WIN_HISTORY), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, x, MATCH_Y + 1, tr(S_AR_D_HIST_HEAD), w, st[ST_DIM]);
    grid_print_wrapped(g, x, MATCH_Y + MATCH_H - 3, w, 2, tr(S_AR_D_LEGEND), st[ST_DIM]);
    int rows = MATCH_H - 5;
    int kept = match_turns_kept(m);
    int first = kept > rows ? kept - rows : 0;
    for (int k = first; k < kept; k++) {
        const TurnSummary *t = match_turn(m, k);
        char flags[8];
        char line[80];
        trigger_marks(t->triggers, flags);
        snprintf(line, sizeof line, "%5d %5d %7d %6d %s", t->turn, t->stored, t->events, t->steps, flags);
        bool hurt = (t->triggers & (STOP_ERROR | STOP_DAMAGE)) != 0;
        grid_print_n(g, x, MATCH_Y + 2 + k - first, line, w, hurt ? st[ST_WARM] : st[ST_TEXT]);
    }
}

void diag_draw(ArenaSession *s, Grid *g)
{
    draw_rats(&s->match, s->rat, g);
    if (walk.costs) {
        draw_costs(&s->match, session_program(s), g);
    } else {
        draw_detail(&s->match, session_program(s), s->rat, g);
    }
    arena_draw_build(s, g, 0, 1 + LIST_H, LIST_W, DETAIL_H - LIST_H);
    draw_comparison(s, g);
    draw_turns(&s->match, g);
}
