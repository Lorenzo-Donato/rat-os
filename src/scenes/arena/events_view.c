#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/told_view.h"
#include "scenes/arena/ui.h"

/* Tab 6: what happened, by subject, with the way back to the turn. */

typedef enum { ABOUT_ALL, ABOUT_TROUBLE, ABOUT_FIGHT, ABOUT_HAUL, ABOUT_WORK, ABOUT_ROUND, ABOUT_TOLD, ABOUTS } About;

static About about;
static int back;  /* how many of those shown are newer than the chosen one */

static int picked[MATCH_EVENTS];

static About about_of(EventKind k)
{
    switch (k) {
    case EV_INVALID:
    case EV_BLOCKED:
    case EV_COLLISION:
    case EV_SWAP:
    case EV_CONTESTED:
    case EV_SCRIPT_ERROR:
    case EV_ORDER_REFUSED:
    case EV_FAULT:
    case EV_HUNGRY:
    case EV_OVERHEATED: return ABOUT_TROUBLE;
    case EV_BITE:
    case EV_DIED:
    case EV_EATEN:
    case EV_SPAWNED:
    case EV_ENEMY_SEEN:
    case EV_STRUCK:
    case EV_SHOT:
    case EV_RUINED:
    case EV_LOOT: return ABOUT_FIGHT;
    case EV_GATHERED:
    case EV_DELIVERED:
    case EV_DEPLETED:
    case EV_INVENTORY_FULL:
    case EV_GAVE:
    case EV_QUARRIED: return ABOUT_HAUL;
    case EV_MOVED: return ABOUT_ALL; /* only there */
    case EV_OUTCOME:
    case EV_ROUND:
    case EV_CAST:
    case EV_STUMBLED:
    case EV_MARK:
    case EV_SLIP:
    case EV_SOLVED:
    case EV_TILE:
    case EV_SPRUNG:
    case EV_TRAP_SEEN: return ABOUT_ROUND;
    default: return ABOUT_WORK;
    }
}

static int pick(const Match *m)
{
    int n = 0;
    for (int i = 0; i < match_events_kept(m); i++) {
        if (about == ABOUT_ALL || about == ABOUT_TOLD || about_of(match_event(m, i)->ev.kind) == about) {
            picked[n++] = i;
        }
    }
    back = back >= n ? n - 1 : back;
    back = back < 0 ? 0 : back;
    return n;
}

void events_input(ArenaSession *s, App *app)
{
    if (!key_alt() && (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_LEFT))) {
        about = (About)((about + (IsKeyPressed(KEY_RIGHT) ? 1 : ABOUTS - 1)) % ABOUTS);
        back = 0;
    }
    if (about == ABOUT_TOLD) {
        told_input(s, app);
        return;
    }
    back += key_hit(KEY_UP) - key_hit(KEY_DOWN) - (TAB_H - 4) * key_page();
    const int n = pick(&s->match);
    if (n > 0 && key_enter()) {
        const PastEvent *p = match_event(&s->match, picked[n - 1 - back]);
        monitor_show_turn(s, p->turn, p->ev.side == SIDE_COLONY ? p->ev.unit : 0);
    }
}

void events_draw(ArenaSession *s, Grid *g)
{
    static const StrId names[ABOUTS] = {S_MO_EV_ALL, S_MO_EV_TROUBLE, S_MO_EV_FIGHT, S_MO_EV_HAUL, S_MO_EV_WORK, S_MO_EV_ROUND, S_MO_EV_TOLD};
    const Style *st = arena_styles();
    const Match *m = &s->match;
    const int rows = TAB_H - 4;
    const int n = pick(m);
    char text[220];
    char line[240];
    snprintf(line, sizeof line, tr(S_MO_WIN_EVENTS), n);
    grid_window(g, 0, TAB_Y, SCREEN_COLS, TAB_H, line, BOX_SINGLE, st[ST_FRAME]);
    int x = 2;
    for (int i = 0; i < ABOUTS; i++) {
        snprintf(line, sizeof line, " %s ", tr(names[i]));
        x += grid_print(g, x, TAB_Y + 1, line, st[i == (int)about ? ST_SEL : ST_DIM]) + 1;
    }
    if (about == ABOUT_TOLD) {
        told_draw(s, g);
        return;
    }
    if (n == 0) {
        grid_print_n(g, 2, TAB_Y + 3, tr(S_MO_EV_NONE), SCREEN_COLS - 4, st[ST_DIM]);
        return;
    }
    const int at = n - 1 - back;
    int last = at + rows / 2 < n - 1 ? at + rows / 2 : n - 1;
    const int first = last - rows + 1 > 0 ? last - rows + 1 : 0;
    last = first + rows - 1 < n - 1 ? first + rows - 1 : n - 1;
    for (int i = first; i <= last; i++) {
        const PastEvent *p = match_event(m, picked[i]);
        const int y = TAB_Y + 3 + i - first;
        const Style row = i == at ? st[ST_SEL] : arena_event_style(p->ev.kind);
        arena_event_text(&m->arena, &p->ev, text, sizeof text);
        snprintf(line, sizeof line, "%4d  %s", p->turn, text);
        grid_hline(g, 1, y, SCREEN_COLS - 2, ' ', i == at ? row : st[ST_TEXT]);
        grid_print_n(g, 2, y, line, SCREEN_COLS - 4, row);
    }
}
