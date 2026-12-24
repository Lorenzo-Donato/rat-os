/* The troops view: what one rat thinks, keeps and did. */
#include <stdio.h>
#include <string.h>

#include "core/i18n.h"
#include "scenes/arena/monitor_tabs.h"
#include "scenes/arena/troops_parts.h"
#include "scenes/arena/ui.h"

/* The board and the followed rat's slots as they were shown last turn, to
 * mark what changed. */
static struct {
    int turn;
    int32_t before[ARENA_SHARED];
    bool changed[ARENA_SHARED];
} troops_board = {.turn = -1};

static struct {
    int turn;
    int id; /* the unit's */
    int32_t before[ARENA_MEMORY_MAX];
    bool changed[ARENA_MEMORY_MAX];
} troops_slots = {.turn = -1};

/* Writes lines down the detail window. */
typedef struct {
    Grid *g;
    int y;
    int last; /* the last row it may use */
} DetailPen;

static void put(DetailPen *pen, const char *line, Style st)
{
    if (pen->y > pen->last) {
        return;
    }
    grid_print_n(pen->g, troops_panes.text_x, pen->y++, line, troops_panes.text_w, st);
}

static void put_wrapped(DetailPen *pen, const char *line, Style st)
{
    if (pen->y > pen->last) {
        return;
    }
    pen->y += grid_print_wrapped(pen->g, troops_panes.text_x, pen->y, troops_panes.text_w, 2, line, st);
}

/* Compares the board and the rat's slots with the ones shown last turn. A
 * replay goes back and forth, so there nothing is marked as changed. */
void troops_note_memory(const Arena *a, int rat, bool replaying)
{
    if (replaying) {
        memset(troops_board.changed, 0, sizeof troops_board.changed);
        memset(troops_slots.changed, 0, sizeof troops_slots.changed);
        troops_board.turn = -1;
        troops_slots.turn = -1;
        return;
    }
    const int32_t *shared = a->colony[SIDE_COLONY].shared;
    if (troops_board.turn != a->turn) {
        for (int i = 0; i < ARENA_SHARED; i++) {
            troops_board.changed[i] = troops_board.turn >= 0 && troops_board.before[i] != shared[i];
            troops_board.before[i] = shared[i];
        }
        troops_board.turn = a->turn;
    }
    const Unit *u = rat >= 0 && rat < a->unit_count ? &a->units[rat] : NULL;
    if (u != NULL && (troops_slots.turn != a->turn || troops_slots.id != u->id)) {
        int count = arena_memory(u);
        for (int i = 0; i < count; i++) {
            troops_slots.changed[i] = troops_slots.turn >= 0 && troops_slots.id == u->id && troops_slots.before[i] != u->memory[i];
            troops_slots.before[i] = u->memory[i];
        }
        troops_slots.turn = a->turn;
        troops_slots.id = u->id;
    }
}

/* The last read and the last write of the turn, in this rat's memory or on
 * the board, and which rat did it. */
static void draw_access(DetailPen *pen, const MemoryAccess pair[2], int rat, bool shared)
{
    if (!pair[0].valid && !pair[1].valid) {
        return;
    }
    char what[120] = "";
    size_t used = 0;
    if (pair[0].valid) {
        used = (size_t)snprintf(what, sizeof what, tr(S_MO_ACCESS_READ), pair[0].slot, (int)pair[0].after);
    }
    if (pair[1].valid && used + 1 < sizeof what) {
        used += (size_t)snprintf(what + used, sizeof what - used, "%s", used > 0 ? " " : "");
        snprintf(what + used, sizeof what - used, tr(S_MO_ACCESS_WRITE), pair[1].slot, (int)pair[1].before,
                 (int)pair[1].after);
    }
    char line[160];
    snprintf(line, sizeof line, tr(shared ? S_MO_ACCESS_BOARD : S_MO_ACCESS_LOCAL), rat, what);
    put(pen, line, arena_styles()[ST_WARM]);
}

/* The memory regions watched between turns, if any. */
static void draw_watches(const Breaks *b, DetailPen *pen)
{
    if (b->watch_count == 0) {
        return;
    }
    char text[160] = "";
    size_t used = 0;
    for (int i = 0; i < b->watch_count && used + 8 < sizeof text; i++) {
        const MemWatch *w = &b->watch[i];
        const char *where = tr(w->shared ? S_AR_WATCH_BOARD : S_AR_WATCH_LOCAL);
        used += (size_t)snprintf(text + used, sizeof text - used, "%s", i > 0 ? " " : "");
        if (w->from == w->to) {
            used += (size_t)snprintf(text + used, sizeof text - used, tr(S_AR_WATCH_AT), where, w->from);
        } else {
            used += (size_t)snprintf(text + used, sizeof text - used, tr(S_AR_WATCH_RANGE), where, w->from, w->to);
        }
    }
    char line[192];
    snprintf(line, sizeof line, tr(S_AR_WATCH), text);
    put(pen, line, arena_styles()[ST_WARM]);
}

/* The shared board: what the colony wrote for everyone, in amber when it
 * changed this turn. */
static void draw_board(const Arena *a, DetailPen *pen)
{
    const Style *st = arena_styles();
    const int32_t *shared = a->colony[SIDE_COLONY].shared;
    int used = 0;
    for (int i = 0; i < ARENA_SHARED; i++) {
        used += shared[i] != 0;
    }
    char line[64];
    snprintf(line, sizeof line, tr(S_AR_D_BOARD), used);
    put(pen, line, st[ST_DIM]);
    int x = troops_panes.text_x;
    int y = pen->y++;
    int drawn = 0;
    for (int i = 0; i < ARENA_SHARED && drawn < 8 && x < troops_panes.text_x + troops_panes.text_w - 8; i++) {
        if (shared[i] == 0 && !troops_board.changed[i]) {
            continue;
        }
        char item[24];
        snprintf(item, sizeof item, "%d=%d ", i, shared[i]);
        x += grid_print(pen->g, x, y, item, troops_board.changed[i] ? st[ST_WARM] : st[ST_TEXT]);
        drawn += shared[i] != 0;
    }
    if (used > drawn) {
        snprintf(line, sizeof line, tr(S_AR_D_BOARD_MORE), used - drawn);
        grid_print(pen->g, x, y, line, st[ST_DIM]);
    }
}

/* What the program did: calls, steps, the action, what went wrong. */
static void draw_decision(const BotProgram *bot, const BotReport *r, int budget, DetailPen *pen)
{
    const Style *st = arena_styles();
    char line[400];
    snprintf(line, sizeof line, tr(S_AR_D_CALLED), r->called[0] != 0 ? r->called : "-");
    put_wrapped(pen, line, st[ST_TEXT]);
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

/* Where its turns went, since it was born. */
static void draw_turns(const RatTally *r, DetailPen *pen)
{
    char line[200];
    if (r == NULL || r->turns == 0) {
        return;
    }
    snprintf(line, sizeof line, tr(S_MO_RAT_TURNS), r->turns, r->did[DID_WALK], r->did[DID_HAUL], r->did[DID_WORK], r->did[DID_FIGHT]);
    put(pen, line, arena_styles()[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_MO_RAT_IDLE), r->did[DID_REST], r->did[DID_NOTHING], ledger_busy(r));
    put(pen, line, arena_styles()[ledger_busy(r) < HALF ? ST_WARM : ST_TEXT]);
}

/* What the rat carries between turns: totals and memory. */
static void draw_unit_state(const Unit *u, const RatTally *tally, DetailPen *pen)
{
    const Style *st = arena_styles();
    char line[400];
    snprintf(line, sizeof line, tr(S_AR_D_TOTALS), u->gathered, u->delivered, u->invalid, u->blocked, u->damage_taken);
    put_wrapped(pen, line, st[ST_DIM]);
    draw_turns(tally, pen);
    put(pen, tr(S_AR_D_MEMORY), st[ST_DIM]);
    int x = troops_panes.text_x;
    int y = pen->y++;
    for (int k = 0; k < arena_memory(u) && y <= pen->last; k++) {
        char item[24];
        snprintf(item, sizeof item, "[%d]=%d ", k, u->memory[k]);
        int width = (int)strlen(item);
        if (x + width > troops_panes.text_x + troops_panes.text_w) {
            x = troops_panes.text_x;
            y = pen->y++;
        }
        if (y > pen->last) {
            break;
        }
        x += grid_print(pen->g, x, y, item, troops_slots.changed[k] ? st[ST_WARM] : st[ST_TEXT]);
    }
}

/* The turn from the inside: the line of one step and the variables just
 * before it. PgUp and PgDn walk. */
static void draw_step(const BotProgram *bot, const BotReport *r, DetailPen *pen)
{
    const Style *st = arena_styles();
    char line[300];
    if (r->trail_count == 0) {
        put_wrapped(pen, tr(S_AR_D_NO_STEP), st[ST_DIM]);
        return;
    }
    const BotStep *s = &r->trail[troops_walk.step < r->trail_count ? troops_walk.step : 0];
    const char *path = "?";
    char code[160];
    bot_source_at(bot, s->file, &path);
    bot_line_at(bot, s->file, s->line, code, sizeof code);
    snprintf(line, sizeof line, tr(r->steps > r->trail_count ? S_AR_D_STEP_MORE : S_AR_D_STEP), troops_walk.step + 1, r->trail_count, r->steps);
    put(pen, line, st[ST_DIM]);
    snprintf(line, sizeof line, "%s:%d  %s", path, s->line, code);
    bool acted = r->intent.kind != ACT_NONE && r->acted_in == s->file && r->intent.line == s->line;
    put(pen, line, st[acted ? ST_WARM : ST_TEXT]);
    put(pen, s->vars[0] != 0 ? s->vars : tr(S_MEM_NONE), st[ST_TEXT]);
    if (troops_walk.watch[0] != 0) {
        char value[24];
        bool has = troops_var_value(s->vars, troops_walk.watch, value, sizeof value);
        snprintf(line, sizeof line, tr(S_AR_D_WATCH), troops_walk.watch, has ? value : "-");
        put(pen, line, st[ST_WARM]);
    } else {
        put(pen, tr(S_AR_D_WATCH_HINT), st[ST_DIM]);
    }
}

/* The VM provides integers, not type metadata. Only interpret the user's
 * selected convention, and validate both indices before doing arithmetic. */
static void draw_structure(const Arena *a, const Unit *u, Grid *g)
{
    const Style *st = arena_styles();
    const int32_t *values = troops_tab == VECTOR ? u->memory : a->colony[SIDE_COLONY].shared;
    const bool *changed = troops_tab == VECTOR ? troops_slots.changed : troops_board.changed;
    StrId title = troops_tab == VECTOR ? S_MO_VECTOR : troops_tab == STACK ? S_MO_STACK : S_MO_QUEUE;
    StrId rule = troops_tab == VECTOR ? S_MO_VECTOR_RULE : troops_tab == STACK ? S_MO_STACK_RULE : S_MO_QUEUE_RULE;
    int x = troops_panes.text_x, y = TAB_Y + 2;
    grid_print(g, x, y, tr(title), st[ST_WARM]);
    grid_print_wrapped(g, x, y + 1, troops_panes.text_w, 2, tr(rule), st[ST_TEXT]);
    grid_print(g, x, TAB_Y + tab_height(g) - 2, tr(S_MO_STRUCT_KEYS), st[ST_DIM]);
    int count = arena_memory(u), first = 0;
    char line[96];
    if (troops_tab != VECTOR) {
        int start = troops_tab == STACK ? 0 : values[0];
        int end = troops_tab == STACK ? values[0] : values[1];
        int offset = troops_tab == STACK ? 1 : 2;
        if (troops_tab == STACK) snprintf(line, sizeof line, "[0] = %d", values[0]);
        else snprintf(line, sizeof line, "[0] = %d    [1] = %d", values[0], values[1]);
        grid_print(g, x, y + 3, line, st[ST_DIM]);
        if (start < 0 || end < start || end > ARENA_SHARED - offset) {
            grid_print(g, x, y + 5, tr(S_MO_INVALID), st[ST_FAULT]);
            return;
        }
        first = troops_tab == STACK ? end : offset + start;
        count = end - start;
    }
    if (count == 0) {
        grid_print(g, x, y + 5, tr(S_MO_EMPTY_STRUCT), st[ST_DIM]);
        return;
    }
    int pages = (count + PAGE_SIZE - 1) / PAGE_SIZE;
    if (troops_page >= pages) troops_page = pages - 1;
    snprintf(line, sizeof line, "%d / %d", troops_page + 1, pages);
    grid_print(g, x + troops_panes.text_w - 9, y, line, st[ST_DIM]);
    for (int row = 0; row < PAGE_SIZE && troops_page * PAGE_SIZE + row < count; row++) {
        int i = troops_page * PAGE_SIZE + row;
        int at = first + (troops_tab == STACK ? -i : i);
        const char *mark = i || troops_tab == VECTOR ? "" : tr(troops_tab == STACK ? S_MO_TOP : S_MO_HEAD);
        snprintf(line, sizeof line, "%s(%3d)   %11d   %s", troops_tab == VECTOR ? "recall" : "shared", at, values[at], mark);
        grid_print(g, x, y + 4 + row, line, st[changed[at] ? ST_WARM : ST_TEXT]);
    }
}

static void draw_history(const ArenaSession *s, const Unit *u, Grid *g)
{
    const Style *st = arena_styles();
    DetailPen pen = {g, TAB_Y + 1, TAB_Y + tab_height(g) - 2};
    const MemoryHistory *h = &s->waste.memory;
    char line[180];
    snprintf(line, sizeof line, tr(S_MO_HISTORY), u->id);
    put(&pen, line, st[ST_WARM]);
    put(&pen, tr(S_MO_HISTORY_KEYS), st[ST_DIM]);
    const MemoryEvent *selected = troops_selected_access(s);
    if (!selected) {
        put(&pen, tr(S_MO_NO_ACCESS), st[ST_TEXT]);
        return;
    }
    if (h->truncated) {
        snprintf(line, sizeof line, tr(S_MO_TRUNCATED), MEMORY_HISTORY);
        put(&pen, line, st[ST_WARM]);
    }
    put(&pen, tr(S_MO_ACCESS_HEAD), st[ST_DIM]);
    const int first = troops_page / PAGE_SIZE * PAGE_SIZE;
    for (int i = first; i < first + PAGE_SIZE; i++) {
        const MemoryEvent *ev = bot_access(h, u->id, i);
        if (!ev) break;
        char who[20], call[24], values[40];
        const MemoryAccess *a = &ev->access;
        if (ev->unit) snprintf(who, sizeof who, "r%d", ev->unit);
        else snprintf(who, sizeof who, "%s", tr(S_MO_COLONY));
        const char *fn = ev->shared ? (a->write ? "share" : "shared") : (a->write ? "remember" : "recall");
        snprintf(call, sizeof call, "%s[%d]", fn, a->slot);
        if (a->write) snprintf(values, sizeof values, "%d → %d", (int)a->before, (int)a->after);
        else snprintf(values, sizeof values, "%d", (int)a->after);
        snprintf(line, sizeof line, "%4d   %-8s %-15s %s", ev->turn, who, call, values);
        put(&pen, line, st[i == troops_page ? ST_SEL : ST_TEXT]);
    }
    snprintf(line, sizeof line, "%s:%d", selected->path, selected->line);
    put_wrapped(&pen, line, st[ST_WARM]);
    if (selected->revision != s->bot.revision) put(&pen, tr(S_MO_OLD_CODE), st[ST_DIM]);
}

static void draw_recent(const ArenaSession *s, const Unit *u, Grid *g)
{
    const RatWindow *w = &s->waste.recent[s->rat];
    const Style *st = arena_styles();
    DetailPen pen = {g, TAB_Y + 1, TAB_Y + tab_height(g) - 2};
    char line[160];
    if (s->replaying || w->unit != u->id || w->last != s->match.arena.turn || !w->count) {
        put(&pen, tr(S_MO_LIVE), st[ST_DIM]);
        return;
    }
    const RatFacts f = waste_facts(w);
    snprintf(line, sizeof line, tr(S_MO_WINDOW), f.count, u->id);
    put(&pen, line, st[ST_WARM]);
    const BotReport *r = &s->match.reports[s->rat];
    const int x = s->match.from_x[s->rat], y = s->match.from_y[s->rat];
    snprintf(line, sizeof line, tr(S_MO_ROUTE), x, y, u->x, u->y, u->cargo);
    put(&pen, line, st[ST_TEXT]);
    if (r->intent.kind == ACT_MOVE && r->intent.dir >= 0 && r->intent.dir < DIR_COUNT) {
        snprintf(line, sizeof line, tr(S_MO_DEST), x + dir_dx(r->intent.dir), y + dir_dy(r->intent.dir));
        put(&pen, line, st[ST_TEXT]);
    }
    if (r->intent.kind != ACT_NONE) {
        char act[48], where[WT_PATH_BYTES + 12];
        arena_intent_text(&r->intent, act, sizeof act);
        bot_acted_at(session_program(s), r, where, sizeof where);
        snprintf(line, sizeof line, tr(S_AR_D_INTENT), act, where);
        put(&pen, line, st[ST_TEXT]);
    }
    put(&pen, tr(S_MO_CONSECUTIVE), st[ST_DIM]);
    snprintf(line, sizeof line, tr(S_MO_STILL), f.still, f.idle);
    put(&pen, line, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_MO_BLOCKED), f.refused);
    put(&pen, line, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_MO_CARGO), f.same_cargo);
    put(&pen, line, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_MO_BUDGET), f.rests, f.limits);
    put(&pen, line, st[ST_TEXT]);
    if (f.period) {
        snprintf(line, sizeof line, tr(S_MO_PERIOD), f.period);
        put(&pen, line, st[ST_WARM]);
    }
    put(&pen, tr(S_MO_TURN_END), st[ST_DIM]);
    for (int i = 0; i < f.count; i++) {
        int turn = w->last - i;
        const RatTurn *t = &w->turns[turn % RECENT_TURNS];
        const char *why = t->cause != REFUSE_NONE ? waste_name(t->cause) : t->resting ? "stay()" : "";
        snprintf(line, sizeof line, "%4d      (%2d,%2d)         %3d     %s", turn, t->x, t->y, t->cargo, why);
        put(&pen, line, st[ST_TEXT]);
    }
}

void troops_draw_detail(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Match *m = &s->match;
    const BotProgram *bot = session_program(s);
    const Unit *u = s->rat < m->arena.unit_count ? &m->arena.units[s->rat] : NULL;
    char title[48];
    snprintf(title, sizeof title, tr(S_AR_WIN_DETAIL), u != NULL ? u->id : 0);
    grid_pane(g, troops_panes.list_w, TAB_Y, g->cols - troops_panes.list_w, tab_height(g), title, BOX_SINGLE, st[ST_FRAME]);
    if (u == NULL) {
        return;
    }
    if (troops_tab == HISTORY) {
        draw_history(s, u, g);
        return;
    }
    if (troops_tab == RECENT) {
        draw_recent(s, u, g);
        return;
    }
    if (troops_tab != DETAIL) {
        draw_structure(&m->arena, u, g);
        return;
    }
    const BotReport *r = &m->reports[s->rat];
    const int bottom = TAB_Y + tab_height(g) - 1 - STEP_H;
    DetailPen pen = {g, TAB_Y + 1, TAB_Y + tab_height(g) - 2};
    if (monitor_has_reports(s)) {
        draw_decision(bot, r, bot_budget(&m->arena, SIDE_COLONY), &pen);
        if (r->unit_id == u->id) {
            draw_access(&pen, r->personal, u->id, false);
            draw_access(&pen, r->board, u->id, true);
        }
    } else {
        put_wrapped(&pen, tr(S_MO_NO_REPORTS), st[ST_DIM]);
    }
    draw_watches(&s->breaks, &pen);
    draw_unit_state(u, ledger_rat(&s->ledger, u->id), &pen);
    draw_board(&m->arena, &pen);
    put(&pen, tr(S_AR_D_OUTPUT), st[ST_DIM]);
    grid_print_wrapped(g, troops_panes.text_x, pen.y, troops_panes.text_w, bottom - pen.y, r->output[0] != 0 ? r->output : "-", st[ST_TEXT]);
    pen.y = bottom;
    draw_step(bot, r, &pen);
}
