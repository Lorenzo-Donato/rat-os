#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>

#include "arena/feedback.h"
#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/told_view.h"
#include "scenes/arena/ui.h"

/* Tab 6: what happened, by subject, with the way back to the turn. */

static About about;
static int back;  /* how many of those shown are newer than the chosen one */

static int page = 1;  /* lines the window holds */

static int picked[MATCH_EVENTS];

static int pick(const Match *m)
{
    int n = 0;
    for (int i = 0; i < match_events_kept(m); i++) {
        if (about == ABOUT_ALL || about == ABOUT_TOLD || feedback_rule(match_event(m, i)->ev.kind).about == about) {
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
    back += key_hit(KEY_UP) - key_hit(KEY_DOWN) - reading_delta(page);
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
    const int n = pick(m);
    page = tab_height(g) - 4;
    char text[220];
    char line[240];
    snprintf(line, sizeof line, tr(S_MO_WIN_EVENTS), n);
    grid_window(g, 0, TAB_Y, g->cols, tab_height(g), line, BOX_SINGLE, st[ST_FRAME]);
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
        grid_print_n(g, 2, TAB_Y + 3, tr(S_MO_EV_NONE), g->cols - 4, st[ST_DIM]);
        return;
    }
    enum { TEXT_X = 8 };
    const int text_w = g->cols - TEXT_X - 2;
    const int at = n - 1 - back;
    arena_event_text(&m->arena, &match_event(m, picked[at])->ev, text, sizeof text);
    const int tall = grid_print_slice(NULL, 0, 0, text_w, 0, 3, text, st[ST_SEL]); /* the chosen one shows whole */
    const int rows = tab_height(g) - 4 - (tall - 1);
    int last = at + rows / 2 < n - 1 ? at + rows / 2 : n - 1;
    const int first = last - rows + 1 > 0 ? last - rows + 1 : 0;
    last = first + rows - 1 < n - 1 ? first + rows - 1 : n - 1;
    for (int i = first; i <= last; i++) {
        const PastEvent *p = match_event(m, picked[i]);
        const int y = TAB_Y + 3 + i - first + (i > at ? tall - 1 : 0);
        const Style row = i == at ? st[ST_SEL] : arena_event_style(p->ev.kind);
        arena_event_text(&m->arena, &p->ev, text, sizeof text);
        snprintf(line, sizeof line, "%4d", p->turn);
        grid_fill(g, 1, y, g->cols - 2, i == at ? tall : 1, ' ', i == at ? row : st[ST_TEXT]);
        grid_print(g, 2, y, line, row);
        if (i == at) {
            grid_print_wrapped(g, TEXT_X, y, text_w, tall, text, row);
        } else {
            grid_print_n(g, TEXT_X, y, text, text_w, row);
        }
    }
}
