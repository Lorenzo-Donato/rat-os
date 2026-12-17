#include "scenes/arena/monitor.h"

#include <stdio.h>

#include "app/keys.h"
#include "scenes/arena/code.h"
#include "scenes/arena/draft.h"
#include "scenes/arena/monitor_tabs.h"
#include "scenes/arena/ops.h"
#include "scenes/arena/ui.h"
#include "scenes/arena/waste_view.h"

typedef struct {
    StrId name;
    StrId help;
    bool battle;     /* there is nothing to show on a field of the trail */
    void (*input)(ArenaSession *s, App *app);  /* NULL: only to look at */
    void (*draw)(ArenaSession *s, Grid *g);
} Page;

static const Page tabs[] = {
    {S_MO_TROOPS, S_MO_HELP_TROOPS, false, troops_input, troops_draw},
    {S_MO_STORES, S_MO_HELP_LOOK, true, NULL, stores_draw},
    {S_MO_ECONOMY, S_MO_HELP_LOOK, true, NULL, economy_draw},
    {S_MO_TACTICS, S_MO_HELP_TACTICS, true, tactics_input, tactics_draw},
    {S_MO_PROFILER, S_MO_HELP_PROFILER, false, profiler_input, profiler_draw},
    {S_MO_EVENTS, S_MO_HELP_EVENTS, false, events_input, events_draw},
    {S_MO_LOSSES, S_WV_HELP, false, waste_view_input, waste_view_draw},
    {S_MO_ANALYTICS, S_MO_HELP_RANKING, false, ranking_input, ranking_draw},
};
enum { TABS = sizeof tabs / sizeof tabs[0], TAB_PROFILER = 4, TAB_LOSSES = 6 };

static int open_tab;
static int stopped_at; /* the turn a breakpoint opened the troops for */

void monitor_open_losses(void)
{
    open_tab = TAB_LOSSES;
}

/* A field may have something to wear, lying about or worn already. */
static bool items_about(const Arena *a)
{
    bool worn = false;
    for (int i = 0; i < a->unit_count; i++) {
        worn = worn || a->units[i].item != ITEM_NONE;
    }
    return worn || a->find_count > 0;
}

static bool there(const ArenaSession *s, int tab)
{
    return !tabs[tab].battle || session_battle(s) || (tabs[tab].draw == stores_draw && items_about(&s->match.arena));
}

static int shown(const ArenaSession *s)
{
    return there(s, open_tab) ? open_tab : 0;
}

bool monitor_has_reports(const ArenaSession *s)
{
    for (int i = 0; i < s->match.arena.unit_count; i++) {
        if (session_runs(s, i) && match_steps(&s->match, i) > 0 && s->match.reports[i].steps == 0) {
            return false;
        }
    }
    return true;
}

/* --- going elsewhere ---------------------------------------------------------------- */

static bool at_the_table(ArenaSession *s)
{
    if (draft_is_open(s)) {
        session_say(s, "%s", tr(S_WV_CARD_FIRST));
        return true;
    }
    return false;
}

static bool follow(ArenaSession *s, int unit)
{
    for (int i = 0; i < s->match.arena.unit_count; i++) {
        if (unit > 0 && s->match.arena.units[i].id == unit && session_runs(s, i)) {
            s->rat = i;
            return true;
        }
    }
    return false;
}

bool monitor_show_rat(ArenaSession *s, int unit)
{
    if (!follow(s, unit)) {
        session_say(s, "%s", tr(S_MO_RAT_GONE));
        return false;
    }
    open_tab = 0;
    return true;
}

void monitor_show_turn(ArenaSession *s, int turn, int unit)
{
    if (at_the_table(s)) {
        return;
    }
    session_replay(s, true);
    session_replay_to(s, turn);
    follow(s, unit);
    ops_look_at_rat(s);
    s->go_to = 1;
}

void monitor_show_line(ArenaSession *s, App *app, const char *path, int line)
{
    if (at_the_table(s)) {
        return;
    }
    if (path == NULL || path[0] == 0 || session_text(s, path) == NULL) {
        session_say(s, "%s", tr(S_WV_NOT_YOURS));
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    code_open_at(s, path, line);
    s->go_to = 2;
}

/* --- the tabs ------------------------------------------------------------------------- */

static void choose(const ArenaSession *s)
{
    for (int i = 0; i < TABS; i++) {
        if (!key_ctrl() && !key_alt() && IsKeyPressed(KEY_ONE + i) && there(s, i)) {
            open_tab = i;
        }
    }
    if (IsKeyPressed(KEY_TAB) && !key_ctrl() && !key_alt()) {
        const int step = key_shift() ? TABS - 1 : 1;
        do {
            open_tab = (open_tab + step) % TABS;
        } while (!there(s, open_tab));
    }
    if (IsKeyPressed(KEY_P) && !key_ctrl()) open_tab = open_tab == TAB_PROFILER ? 0 : TAB_PROFILER;
    if (IsKeyPressed(KEY_A) && !key_ctrl()) open_tab = open_tab == TAB_LOSSES ? 0 : TAB_LOSSES;
}

void monitor_input(ArenaSession *s, App *app)
{
    if (s->stop_step > 0 && s->match.arena.turn != stopped_at) {
        stopped_at = s->match.arena.turn;
        open_tab = 0;
    }
    open_tab = shown(s);
    choose(s);
    if (tabs[open_tab].input != NULL) {
        tabs[open_tab].input(s, app);
    }
    key_discard_text();
}

void monitor_draw(ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const int now = shown(s);
    char label[40];
    int x = 1;
    for (int i = 0; i < TABS; i++) {
        if (there(s, i)) {
            snprintf(label, sizeof label, " %d %s ", i + 1, tr(tabs[i].name));
            x += grid_print(g, x, 1, label, st[i == now ? ST_SEL : ST_DIM]);
        }
    }
    tabs[now].draw(s, g);
}

StrId monitor_help(const ArenaSession *s)
{
    return tabs[shown(s)].help;
}
