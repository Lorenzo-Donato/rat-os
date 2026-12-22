#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/board.h"
#include "scenes/arena/ops.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"

/* Tab 1: the rats, where the chosen one is, and how it decided. */

enum { DETAIL, VECTOR, STACK, QUEUE, RECENT, HISTORY, VIEWS, PAGE_SIZE = 16 };
static int view, page;

/* The step shown of the chosen rat's turn, and whose it is. */
static struct {
    int step;
    int turn;
    int rat;
    char watch[16]; /* the variable being watched, or empty */
} walk;

/* The board and the followed rat's slots as they were shown last turn, to
 * mark what changed. */
static struct {
    int turn;
    int32_t before[ARENA_SHARED];
    bool changed[ARENA_SHARED];
} board = {.turn = -1};

static struct {
    int turn;
    int id; /* the unit's */
    int32_t before[ARENA_MEMORY_MAX];
    bool changed[ARENA_MEMORY_MAX];
} slots = {.turn = -1};

enum {
    LIST_W = 38, LIST_H = 14, STEP_H = 4, HALF = 50,
    DETAIL_X = LIST_W + 2, DETAIL_TEXT_W = SCREEN_COLS - LIST_W - 4,
};

/* --- input ------------------------------------------------------------------ */

/* The variables of a step come as "a=1  b=2". */

/* Copies the value of name to out; false if the step does not have it. */
static bool var_value(const char *vars, const char *name, char *out, size_t size)
{
    size_t len = strlen(name);
    out[0] = 0;
    for (const char *p = vars; *p != 0;) {
        const char *eq = strchr(p, '=');
        if (eq == NULL) {
            break;
        }
        if ((size_t)(eq - p) == len && strncmp(p, name, len) == 0) {
            const char *end = strstr(eq + 1, "  ");
            size_t n = end != NULL ? (size_t)(end - eq - 1) : strlen(eq + 1);
            if (n >= size) {
                n = size - 1;
            }
            memcpy(out, eq + 1, n);
            out[n] = 0;
            return true;
        }
        p = eq + 1;
        const char *next = strstr(p, "  ");
        if (next == NULL) {
            break;
        }
        p = next + 2;
    }
    return false;
}

/* The names of the variables in a step, up to max; returns how many. */
static int var_names(const char *vars, char names[][16], int max)
{
    int count = 0;
    for (const char *p = vars; *p != 0 && count < max;) {
        const char *eq = strchr(p, '=');
        if (eq == NULL) {
            break;
        }
        size_t n = (size_t)(eq - p);
        if (n >= 16) {
            n = 15;
        }
        memcpy(names[count], p, n);
        names[count][n] = 0;
        count++;
        p = eq + 1;
        const char *next = strstr(p, "  ");
        if (next == NULL) {
            break;
        }
        p = next + 2;
    }
    return count;
}

int troops_neighbor(const ArenaSession *s, int from, int step)
{
    for (int i = from + step; i >= 0 && i < s->match.arena.unit_count; i += step) {
        if (session_runs(s, i) && (s->match.arena.units[i].alive || !session_battle(s))) {
            return i;
        }
    }
    return from;
}

static const MemoryEvent *selected_access(const ArenaSession *s)
{
    const Arena *a = &s->match.arena;
    if (s->replaying || s->rat >= a->unit_count || !session_runs(s, s->rat)) return NULL;
    const MemoryHistory *h = &s->waste.memory;
    const int id = a->units[s->rat].id;
    while (page > 0 && !bot_access(h, id, page)) page--;
    return bot_access(h, id, page);
}

void troops_input(ArenaSession *s, App *app)
{
    const Arena *a = &s->match.arena;
    if (key_hit(KEY_UP)) s->rat = troops_neighbor(s, s->rat, -1);
    if (key_hit(KEY_DOWN)) s->rat = troops_neighbor(s, s->rat, 1);
    if (IsKeyPressed(KEY_ONE) && !key_ctrl()) view = DETAIL;
    if (IsKeyPressed(KEY_V) && !key_ctrl()) {
        view = (view + 1) % VIEWS;
        page = 0;
    }
    if (IsKeyPressed(KEY_L) && !key_ctrl()) {
        view = view == HISTORY ? DETAIL : HISTORY;
        page = 0;
    }
    if (view == HISTORY) {
        if (walk.rat != s->rat || walk.turn != a->turn) page = 0;
        walk.rat = s->rat;
        walk.turn = a->turn;
        page += key_hit(KEY_RIGHT) - key_hit(KEY_LEFT) + reading_delta(PAGE_SIZE);
        if (page < 0) page = 0;
        const MemoryEvent *ev = selected_access(s);
        if (IsKeyPressed(KEY_C) && !key_ctrl() && ev) {
            if (ev->revision != s->bot.revision || session_stale(s)) {
                session_say(s, "%s", tr(S_MO_OLD_CODE));
            } else {
                monitor_show_line(s, app, ev->path, ev->line);
            }
        }
        return;
    }
    if (view != DETAIL) {
        page += key_hit(KEY_RIGHT) - key_hit(KEY_LEFT);
        if (page < 0) page = 0;
        if (page > ARENA_SHARED / PAGE_SIZE) page = ARENA_SHARED / PAGE_SIZE;
    }
    if (walk.turn != a->turn || walk.rat != s->rat) {
        walk.step = s->stop_step; /* another turn, or another rat */
        walk.turn = a->turn;
        walk.rat = s->rat;
    }
    const BotReport *r = &s->match.reports[s->rat];
    int last = r->trail_count - 1;
    int next = walk.step + key_page();
    next = next > last ? last : next;
    walk.step = next < 0 ? 0 : next;
    /* W picks a variable of the step to watch; N jumps to where it changes.
     * Shift+W watches the memory the turn touched, Shift+X clears it. */
    if (key_shift() && IsKeyPressed(KEY_W)) {
        for (int shared = 0; shared < 2; shared++) {
            const MemoryAccess *pair = shared ? r->board : r->personal;
            int from = -1, to = -1;
            for (int i = 0; i < 2; i++) {
                if (!pair[i].valid) {
                    continue;
                }
                from = from < 0 || pair[i].slot < from ? pair[i].slot : from;
                to = pair[i].slot > to ? pair[i].slot : to;
            }
            if (from >= 0) {
                breaks_watch(&s->breaks, shared != 0, from, to);
            }
        }
    }
    if (key_shift() && IsKeyPressed(KEY_X)) {
        breaks_unwatch(&s->breaks);
        session_say(s, "%s", tr(S_AR_WATCH_OFF));
    }
    if (!key_shift() && IsKeyPressed(KEY_W)) {
        char names[8][16];
        int count = r->trail_count > 0 ? var_names(r->trail[walk.step].vars, names, 8) : 0;
        int at = -1;
        for (int i = 0; i < count; i++) {
            if (strcmp(names[i], walk.watch) == 0) {
                at = i;
            }
        }
        at = (at + 1) % (count + 1); /* through every name, then none */
        snprintf(walk.watch, sizeof walk.watch, "%s", at < count ? names[at] : "");
    }
    if (IsKeyPressed(KEY_N) && walk.watch[0] != 0 && r->trail_count > 0) {
        char value[24];
        if (var_value(r->trail[walk.step].vars, walk.watch, value, sizeof value)) {
            for (int i = walk.step + 1; i < r->trail_count; i++) {
                char other[24];
                if (var_value(r->trail[i].vars, walk.watch, other, sizeof other) && strcmp(other, value) != 0) {
                    walk.step = i;
                    break;
                }
            }
        }
    }
    if (key_enter()) {
        ops_look_at_rat(s);
        s->go_to = 1;
    } else if (IsKeyPressed(KEY_C) && !key_ctrl()) {
        const BotStep *step = r->trail_count > 0 ? &r->trail[walk.step] : NULL;
        const char *path = NULL;
        if (step != NULL) {
            bot_source_at(session_program(s), step->file, &path);
        }
        monitor_show_line(s, app, path, step != NULL ? step->line : 0);
    }
}

/* --- drawing ---------------------------------------------------------------- */

static void draw_rat(const ArenaSession *s, Grid *g, int i, int y)
{
    const Style *st = arena_styles();
    const Unit *u = &s->match.arena.units[i];
    const BotReport *r = &s->match.reports[i];
    const RatTally *t = ledger_rat(&s->ledger, u->id);
    char line[96];
    const char *state = !u->alive ? tr(S_AR_FALLEN) : r->failed ? tr(S_AR_ERR) : !session_runs(s, i) ? tr(S_BT_ALLY_RAT) : kind_name(u->kind);
    const Style row = i == s->rat ? st[ST_SEL] : r->failed ? st[ST_FAULT] : st[u->alive ? ST_TEXT : ST_DIM];
    snprintf(line, sizeof line, "r%-3d ", u->id);
    grid_hline(g, 1, y, LIST_W - 2, ' ', row);
    grid_print(g, 2, y, line, row);
    grid_print_n(g, 7, y, state, 10, row);
    snprintf(line, sizeof line, "%d/%d", u->hp, u->max_hp);
    grid_print(g, 18, y, line, row);
    snprintf(line, sizeof line, "%d/%d", u->cargo, u->cargo_max);
    grid_print(g, 24, y, line, row);
    grid_put(g, 28, y, u->cargo > 0 ? stock_mark(u->load) : ' ', row);
    snprintf(line, sizeof line, "%3d%%", t != NULL ? ledger_busy(t) : 0);
    grid_print(g, 31, y, line, row);
}

static void draw_rats(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const int rows = LIST_H - 3;
    int shown[ARENA_MAX_UNITS];
    int count = 0;
    int at = 0;
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == SIDE_COLONY && (a->units[i].alive || !session_battle(s))) {
            at = i == s->rat ? count : at;
            shown[count++] = i;
        }
    }
    const int first = at >= rows ? at - rows + 1 : 0;
    grid_window(g, 0, TAB_Y, LIST_W, LIST_H, tr(S_AR_WIN_UNITS), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, TAB_Y + 1, tr(S_MO_RATS_HEAD), LIST_W - 3, st[ST_DIM]);
    for (int k = first; k < count && k - first < rows; k++) {
        draw_rat(s, g, shown[k], TAB_Y + 2 + k - first);
    }
}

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
    grid_print_n(pen->g, DETAIL_X, pen->y++, line, DETAIL_TEXT_W, st);
}

static void put_wrapped(DetailPen *pen, const char *line, Style st)
{
    if (pen->y > pen->last) {
        return;
    }
    pen->y += grid_print_wrapped(pen->g, DETAIL_X, pen->y, DETAIL_TEXT_W, 2, line, st);
}

/* Compares the board and the rat's slots with the ones shown last turn. A
 * replay goes back and forth, so there nothing is marked as changed. */
static void note_memory(const Arena *a, int rat, bool replaying)
{
    if (replaying) {
        memset(board.changed, 0, sizeof board.changed);
        memset(slots.changed, 0, sizeof slots.changed);
        board.turn = -1;
        slots.turn = -1;
        return;
    }
    const int32_t *shared = a->colony[SIDE_COLONY].shared;
    if (board.turn != a->turn) {
        for (int i = 0; i < ARENA_SHARED; i++) {
            board.changed[i] = board.turn >= 0 && board.before[i] != shared[i];
            board.before[i] = shared[i];
        }
        board.turn = a->turn;
    }
    const Unit *u = rat >= 0 && rat < a->unit_count ? &a->units[rat] : NULL;
    if (u != NULL && (slots.turn != a->turn || slots.id != u->id)) {
        int count = arena_memory(u);
        for (int i = 0; i < count; i++) {
            slots.changed[i] = slots.turn >= 0 && slots.id == u->id && slots.before[i] != u->memory[i];
            slots.before[i] = u->memory[i];
        }
        slots.turn = a->turn;
        slots.id = u->id;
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
    int x = DETAIL_X;
    int y = pen->y++;
    int drawn = 0;
    for (int i = 0; i < ARENA_SHARED && drawn < 8 && x < DETAIL_X + DETAIL_TEXT_W - 8; i++) {
        if (shared[i] == 0 && !board.changed[i]) {
            continue;
        }
        char item[24];
        snprintf(item, sizeof item, "%d=%d ", i, shared[i]);
        x += grid_print(pen->g, x, y, item, board.changed[i] ? st[ST_WARM] : st[ST_TEXT]);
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
    int x = DETAIL_X;
    int y = pen->y++;
    for (int k = 0; k < arena_memory(u) && y <= pen->last; k++) {
        char item[24];
        snprintf(item, sizeof item, "[%d]=%d ", k, u->memory[k]);
        int width = (int)strlen(item);
        if (x + width > DETAIL_X + DETAIL_TEXT_W) {
            x = DETAIL_X;
            y = pen->y++;
        }
        if (y > pen->last) {
            break;
        }
        x += grid_print(pen->g, x, y, item, slots.changed[k] ? st[ST_WARM] : st[ST_TEXT]);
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
    const BotStep *s = &r->trail[walk.step < r->trail_count ? walk.step : 0];
    const char *path = "?";
    char code[160];
    bot_source_at(bot, s->file, &path);
    bot_line_at(bot, s->file, s->line, code, sizeof code);
    snprintf(line, sizeof line, tr(r->steps > r->trail_count ? S_AR_D_STEP_MORE : S_AR_D_STEP), walk.step + 1, r->trail_count, r->steps);
    put(pen, line, st[ST_DIM]);
    snprintf(line, sizeof line, "%s:%d  %s", path, s->line, code);
    bool acted = r->intent.kind != ACT_NONE && r->acted_in == s->file && r->intent.line == s->line;
    put(pen, line, st[acted ? ST_WARM : ST_TEXT]);
    put(pen, s->vars[0] != 0 ? s->vars : tr(S_MEM_NONE), st[ST_TEXT]);
    if (walk.watch[0] != 0) {
        char value[24];
        bool has = var_value(s->vars, walk.watch, value, sizeof value);
        snprintf(line, sizeof line, tr(S_AR_D_WATCH), walk.watch, has ? value : "-");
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
    const int32_t *values = view == VECTOR ? u->memory : a->colony[SIDE_COLONY].shared;
    const bool *changed = view == VECTOR ? slots.changed : board.changed;
    StrId title = view == VECTOR ? S_MO_VECTOR : view == STACK ? S_MO_STACK : S_MO_QUEUE;
    StrId rule = view == VECTOR ? S_MO_VECTOR_RULE : view == STACK ? S_MO_STACK_RULE : S_MO_QUEUE_RULE;
    int x = DETAIL_X, y = TAB_Y + 2;
    grid_print(g, x, y, tr(title), st[ST_WARM]);
    grid_print_wrapped(g, x, y + 1, DETAIL_TEXT_W, 2, tr(rule), st[ST_TEXT]);
    grid_print(g, x, TAB_Y + TAB_H - 2, tr(S_MO_STRUCT_KEYS), st[ST_DIM]);
    int count = arena_memory(u), first = 0;
    char line[96];
    if (view != VECTOR) {
        int start = view == STACK ? 0 : values[0];
        int end = view == STACK ? values[0] : values[1];
        int offset = view == STACK ? 1 : 2;
        if (view == STACK) snprintf(line, sizeof line, "[0] = %d", values[0]);
        else snprintf(line, sizeof line, "[0] = %d    [1] = %d", values[0], values[1]);
        grid_print(g, x, y + 3, line, st[ST_DIM]);
        if (start < 0 || end < start || end > ARENA_SHARED - offset) {
            grid_print(g, x, y + 5, tr(S_MO_INVALID), st[ST_FAULT]);
            return;
        }
        first = view == STACK ? end : offset + start;
        count = end - start;
    }
    if (count == 0) {
        grid_print(g, x, y + 5, tr(S_MO_EMPTY_STRUCT), st[ST_DIM]);
        return;
    }
    int pages = (count + PAGE_SIZE - 1) / PAGE_SIZE;
    if (page >= pages) page = pages - 1;
    snprintf(line, sizeof line, "%d / %d", page + 1, pages);
    grid_print(g, x + DETAIL_TEXT_W - 9, y, line, st[ST_DIM]);
    for (int row = 0; row < PAGE_SIZE && page * PAGE_SIZE + row < count; row++) {
        int i = page * PAGE_SIZE + row;
        int at = first + (view == STACK ? -i : i);
        const char *mark = i || view == VECTOR ? "" : tr(view == STACK ? S_MO_TOP : S_MO_HEAD);
        snprintf(line, sizeof line, "%s(%3d)   %11d   %s", view == VECTOR ? "recall" : "shared", at, values[at], mark);
        grid_print(g, x, y + 4 + row, line, st[changed[at] ? ST_WARM : ST_TEXT]);
    }
}

static void draw_history(const ArenaSession *s, const Unit *u, Grid *g)
{
    const Style *st = arena_styles();
    DetailPen pen = {g, TAB_Y + 1, TAB_Y + TAB_H - 2};
    const MemoryHistory *h = &s->waste.memory;
    char line[180];
    snprintf(line, sizeof line, tr(S_MO_HISTORY), u->id);
    put(&pen, line, st[ST_WARM]);
    put(&pen, tr(S_MO_HISTORY_KEYS), st[ST_DIM]);
    const MemoryEvent *selected = selected_access(s);
    if (!selected) {
        put(&pen, tr(S_MO_NO_ACCESS), st[ST_TEXT]);
        return;
    }
    if (h->truncated) {
        snprintf(line, sizeof line, tr(S_MO_TRUNCATED), MEMORY_HISTORY);
        put(&pen, line, st[ST_WARM]);
    }
    put(&pen, tr(S_MO_ACCESS_HEAD), st[ST_DIM]);
    const int first = page / PAGE_SIZE * PAGE_SIZE;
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
        put(&pen, line, st[i == page ? ST_SEL : ST_TEXT]);
    }
    snprintf(line, sizeof line, "%s:%d", selected->path, selected->line);
    put_wrapped(&pen, line, st[ST_WARM]);
    if (selected->revision != s->bot.revision) put(&pen, tr(S_MO_OLD_CODE), st[ST_DIM]);
}

static void draw_recent(const ArenaSession *s, const Unit *u, Grid *g)
{
    const RatWindow *w = &s->waste.recent[s->rat];
    const Style *st = arena_styles();
    DetailPen pen = {g, TAB_Y + 1, TAB_Y + TAB_H - 2};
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

static void draw_detail(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Match *m = &s->match;
    const BotProgram *bot = session_program(s);
    const Unit *u = s->rat < m->arena.unit_count ? &m->arena.units[s->rat] : NULL;
    char title[48];
    snprintf(title, sizeof title, tr(S_AR_WIN_DETAIL), u != NULL ? u->id : 0);
    grid_window(g, LIST_W, TAB_Y, SCREEN_COLS - LIST_W, TAB_H, title, BOX_SINGLE, st[ST_FRAME]);
    if (u == NULL) {
        return;
    }
    if (view == HISTORY) {
        draw_history(s, u, g);
        return;
    }
    if (view == RECENT) {
        draw_recent(s, u, g);
        return;
    }
    if (view != DETAIL) {
        draw_structure(&m->arena, u, g);
        return;
    }
    const BotReport *r = &m->reports[s->rat];
    const int bottom = TAB_Y + TAB_H - 1 - STEP_H;
    DetailPen pen = {g, TAB_Y + 1, TAB_Y + TAB_H - 2};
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
    grid_print_wrapped(g, DETAIL_X, pen.y, DETAIL_TEXT_W, bottom - pen.y, r->output[0] != 0 ? r->output : "-", st[ST_TEXT]);
    pen.y = bottom;
    draw_step(bot, r, &pen);
}

void troops_draw(ArenaSession *s, Grid *g)
{
    note_memory(&s->match.arena, s->rat, s->replaying);
    const BoardLook look = {VIEW_MAP, ZOOM_NEAR, false, 0, 0}; /* it follows the rat */
    draw_rats(s, g);
    board_draw_in(s, g, &look, 0, TAB_Y + LIST_H, LIST_W, TAB_H - LIST_H);
    draw_detail(s, g);
}
