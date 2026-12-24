#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/board.h"
#include "scenes/arena/monitor_tabs.h"
#include "scenes/arena/ops.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/troops_parts.h"
#include "scenes/arena/ui.h"

int troops_tab, troops_page;

TroopsWalk troops_walk;
TroopsPanes troops_panes;

/* --- input ------------------------------------------------------------------ */

/* The variables of a step come as "a=1  b=2". */

/* Copies the value of name to out; false if the step does not have it. */
bool troops_var_value(const char *vars, const char *name, char *out, size_t size)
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

const MemoryEvent *troops_selected_access(const ArenaSession *s)
{
    const Arena *a = &s->match.arena;
    if (s->replaying || s->rat >= a->unit_count || !session_runs(s, s->rat)) return NULL;
    const MemoryHistory *h = &s->waste.memory;
    const int id = a->units[s->rat].id;
    while (troops_page > 0 && !bot_access(h, id, troops_page)) troops_page--;
    return bot_access(h, id, troops_page);
}

/* 1, V and L choose what the view shows. */
static void tab_keys(void)
{
    if (IsKeyPressed(KEY_ONE) && !key_ctrl()) troops_tab = DETAIL;
    if (IsKeyPressed(KEY_V) && !key_ctrl()) {
        troops_tab = (troops_tab + 1) % VIEWS;
        troops_page = 0;
    }
    if (IsKeyPressed(KEY_L) && !key_ctrl()) {
        troops_tab = troops_tab == HISTORY ? DETAIL : HISTORY;
        troops_page = 0;
    }
}

/* The history of what the rat's program did to its memory. */
static void history_keys(ArenaSession *s, App *app)
{
    const Arena *a = &s->match.arena;
    if (troops_walk.rat != s->rat || troops_walk.turn != a->turn) troops_page = 0;
    troops_walk.rat = s->rat;
    troops_walk.turn = a->turn;
    troops_page += key_hit(KEY_RIGHT) - key_hit(KEY_LEFT) + reading_delta(PAGE_SIZE);
    if (troops_page < 0) troops_page = 0;
    const MemoryEvent *ev = troops_selected_access(s);
    if (IsKeyPressed(KEY_C) && !key_ctrl() && ev) {
        if (ev->revision != s->bot.revision || session_stale(s)) {
            session_say(s, "%s", tr(S_MO_OLD_CODE));
        } else {
            monitor_show_line(s, app, ev->path, ev->line);
        }
    }
}

/* Watches the memory the turn touched. */
static void watch_touched(ArenaSession *s, const BotReport *r)
{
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

/* Goes through the variables of the step, then none. */
static void watch_next(const BotReport *r)
{
    char names[8][16];
    int count = r->trail_count > 0 ? var_names(r->trail[troops_walk.step].vars, names, 8) : 0;
    int at = -1;
    for (int i = 0; i < count; i++) {
        if (strcmp(names[i], troops_walk.watch) == 0) {
            at = i;
        }
    }
    at = (at + 1) % (count + 1); /* through every name, then none */
    snprintf(troops_walk.watch, sizeof troops_walk.watch, "%s", at < count ? names[at] : "");
}

/* To the step where the watched variable changes. */
static void jump_to_change(const BotReport *r)
{
    char value[24];
    if (troops_var_value(r->trail[troops_walk.step].vars, troops_walk.watch, value, sizeof value)) {
        for (int i = troops_walk.step + 1; i < r->trail_count; i++) {
            char other[24];
            if (troops_var_value(r->trail[i].vars, troops_walk.watch, other, sizeof other) && strcmp(other, value) != 0) {
                troops_walk.step = i;
                break;
            }
        }
    }
}

void troops_input(ArenaSession *s, App *app)
{
    const Arena *a = &s->match.arena;
    if (key_hit(KEY_UP)) s->rat = troops_neighbor(s, s->rat, -1);
    if (key_hit(KEY_DOWN)) s->rat = troops_neighbor(s, s->rat, 1);
    tab_keys();
    if (troops_tab == HISTORY) {
        history_keys(s, app);
        return;
    }
    if (troops_tab != DETAIL) {
        troops_page += key_hit(KEY_RIGHT) - key_hit(KEY_LEFT);
        if (troops_page < 0) troops_page = 0;
        if (troops_page > ARENA_SHARED / PAGE_SIZE) troops_page = ARENA_SHARED / PAGE_SIZE;
    }
    if (troops_walk.turn != a->turn || troops_walk.rat != s->rat) {
        troops_walk.step = s->stop_step; /* another turn, or another rat */
        troops_walk.turn = a->turn;
        troops_walk.rat = s->rat;
    }
    const BotReport *r = &s->match.reports[s->rat];
    int last = r->trail_count - 1;
    int next = troops_walk.step + key_page();
    next = next > last ? last : next;
    troops_walk.step = next < 0 ? 0 : next;
    /* W picks a variable of the step to watch; N jumps to where it changes.
     * Shift+W watches the memory the turn touched, Shift+X clears it. */
    if (key_shift() && IsKeyPressed(KEY_W)) {
        watch_touched(s, r);
    }
    if (key_shift() && IsKeyPressed(KEY_X)) {
        breaks_unwatch(&s->breaks);
        session_say(s, "%s", tr(S_AR_WATCH_OFF));
    }
    if (!key_shift() && IsKeyPressed(KEY_W)) {
        watch_next(r);
    }
    if (IsKeyPressed(KEY_N) && troops_walk.watch[0] != 0 && r->trail_count > 0) {
        jump_to_change(r);
    }
    if (key_enter()) {
        ops_look_at_rat(s);
        s->go_to = 1;
    } else if (IsKeyPressed(KEY_C) && !key_ctrl()) {
        const BotStep *step = r->trail_count > 0 ? &r->trail[troops_walk.step] : NULL;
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
    grid_hline(g, 1, y, troops_panes.list_w - 2, ' ', row);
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
    const int rows = troops_panes.list_h - 3;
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
    grid_pane(g, 0, TAB_Y, troops_panes.list_w, troops_panes.list_h, tr(S_AR_WIN_UNITS), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, 2, TAB_Y + 1, tr(S_MO_RATS_HEAD), troops_panes.list_w - 3, st[ST_DIM]);
    for (int k = first; k < count && k - first < rows; k++) {
        draw_rat(s, g, shown[k], TAB_Y + 2 + k - first);
    }
}

void troops_draw(ArenaSession *s, Grid *g)
{
    troops_note_memory(&s->match.arena, s->rat, s->replaying);
    const BoardLook look = {VIEW_MAP, ZOOM_NEAR, false, 0, 0}; /* it follows the rat */
    static Split columns_split, left_split;
    const SplitRow columns = split_columns(&columns_split, 0, g->cols, 0, 2, (SplitPane[]){{38, 20}, {0, 34}});
    const SplitRow left = split_lines(&left_split, TAB_Y, tab_height(g), 0, 2, (SplitPane[]){{tab_share(g, 14), 5}, {0, 6}});
    troops_panes = (TroopsPanes){columns.size[0], left.size[0], columns.at[1] + 2, columns.size[1] - 4};
    draw_rats(s, g);
    board_draw_in(s, g, &look, 0, TAB_Y + troops_panes.list_h, troops_panes.list_w, tab_height(g) - troops_panes.list_h);
    troops_draw_detail(s, g);
    split_show(g, &columns, TAB_Y, TAB_Y + tab_height(g) - 1);
    split_show(g, &left, 0, columns.size[0] - 1);
}
