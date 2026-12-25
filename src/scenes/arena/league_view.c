#include "battle/battles.h"
#include "scenes/arena/league_view.h"

#include <stdio.h>

#include "app/keys.h"
#include "battle/conquest.h"
#include "battle/league.h"
#include "core/i18n.h"
#include "scenes/arena/ui.h"

enum { TURNS_PER_FRAME = 8, NAME_COLS = 20 };

static struct {
    bool open;
    League league; /* large */
} view;

void league_view_close(void)
{
    if (view.open) {
        league_free(&view.league);
        view.open = false;
    }
}

static void open_league(ArenaSession *s, LeagueKind kind)
{
    if (!session_save(s, true)) {
        return;
    }
    const Battles next = battle_next(); /* the map that the setup shows */
    view.open = league_start(&view.league, kind, &next, &s->project->wt);
    session_say(s, "%s", view.open ? "" : tr(S_LG_NO_BUILD));
}

bool league_view_input(ArenaSession *s)
{
    const bool everyone = IsKeyPressed(KEY_L);
    if (everyone || IsKeyPressed(KEY_V)) {
        const LeagueKind kind = everyone ? LEAGUE_EVERYONE : LEAGUE_VERSIONS;
        const bool leaves = view.open && view.league.kind == kind;
        league_view_close();
        key_discard_text();
        if (leaves) {
            return true;
        }
        open_league(s, kind);
    }
    if (view.open) {
        league_step(&view.league, TURNS_PER_FRAME);
        key_discard_text();
    }
    return view.open;
}

static void draw_row(const LeagueRow *r, bool now, Grid *g, int x, int y, int w)
{
    const Style *st = arena_styles();
    char line[160];
    Style look = st[ST_DIM];
    grid_print_n(g, x, y, r->name, NAME_COLS - 1, st[now ? ST_SEL : ST_TEXT]);
    if (r->played) {
        char metric[16];
        snprintf(line, sizeof line, "%6d%6d%6d%7s", r->mine, r->theirs, r->turns, battle_metric(r->cost, metric));
        look = st[r->outcome == OUTCOME_WON ? ST_WARM : r->outcome == OUTCOME_DRAW ? ST_TEXT : ST_FAULT];
    } else {
        snprintf(line, sizeof line, "  %s", tr(r->broken ? S_LG_BROKEN : now ? S_LG_PLAYING : S_LG_WAITING));
    }
    grid_print_n(g, x + NAME_COLS, y, line, w - NAME_COLS, look);
}

bool league_view_draw(Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const League *l = &view.league;
    if (!view.open) {
        return false;
    }
    const bool versions = l->kind == LEAGUE_VERSIONS;
    char line[160];
    int played = 0;
    grid_pane(g, x, y, w, h, tr(versions ? S_LG_MINE : S_LG_TITLE), BOX_SINGLE, st[ST_WARM]);
    grid_print_n(g, x + 2, y + 1, tr(S_LG_HEAD), w - 4, st[ST_DIM]);
    for (int i = 0; i < l->count; i++) {
        draw_row(&l->at[i], i == l->now, g, x + 2, y + 2 + i, w - 4);
        played += l->at[i].played;
    }
    if (l->count == 0) {
        grid_print_wrapped(g, x + 2, y + 3, w - 4, 6, tr(S_LG_NO_VERSIONS), st[ST_TEXT]);
    }
    snprintf(line, sizeof line, tr(versions ? S_LG_MINE_TOTAL : S_LG_TOTAL), league_wins(l), played);
    grid_print_wrapped(g, x + 2, y + h - 3, w - 4, 2, line, st[ST_WARM]);
    return true;
}
