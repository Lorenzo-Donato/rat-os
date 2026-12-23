/* F1 Operations: what happened last, each message whole. */
#include <stdio.h>

#include "core/i18n.h"
#include "scenes/arena/ops_parts.h"
#include "scenes/arena/ui.h"

enum { TURN_W = 4 };    /* "%3d ", and the messages line up after it */

typedef struct {
    int rows, width;    /* of the messages, without the turn */
} LogRoom;

static void message(const Match *m, int k, char *out, size_t size)
{
    arena_event_text(&m->arena, &match_event(m, k)->ev, out, size);
}

static int height(const Match *m, int k, LogRoom room)
{
    char text[220];
    message(m, k, text, sizeof text);
    const int rows = grid_print_slice(NULL, 0, 0, room.width, 0, room.rows, text, (Style){0});
    return rows > 0 ? rows : 1;
}

/* The first event of a window that ends at last; the last always shows. */
static int first_shown(const Match *m, int last, LogRoom room)
{
    int left = room.rows - height(m, last, room);
    int first = last;
    while (first > 0 && (left -= height(m, first - 1, room)) >= 0) {
        first--;
    }
    return first;
}

/* How far up it goes: until the window begins at the oldest event. */
static int scroll_limit(const Match *m, int kept, LogRoom room)
{
    int last = 0;
    int used = height(m, 0, room);
    while (last + 1 < kept && (used += height(m, last + 1, room)) <= room.rows) {
        last++;
    }
    return kept - 1 - last;
}

void ops_draw_log(const Match *m, Grid *g, int x, int y0, int w, int h)
{
    const Style *st = arena_styles();
    if (h < 3) {
        return;
    }
    const LogRoom room = {h - 2, w - 4 - TURN_W};
    const int kept = match_events_kept(m);
    grid_window(g, x, y0, w, h, tr(S_AR_WIN_EVENTS), BOX_SINGLE, st[ST_FRAME]);
    if (kept == 0) {
        ops_view.log_scroll = 0;
        ops_view.log_rows = room.rows;
        return;
    }
    const int limit = scroll_limit(m, kept, room);
    ops_view.log_scroll = ops_view.log_scroll < 0 ? 0 : ops_view.log_scroll > limit ? limit : ops_view.log_scroll;
    const int last = kept - 1 - ops_view.log_scroll;
    const int first = first_shown(m, last, room);
    ops_view.log_rows = last - first + 1; /* a page is what is in sight */
    int y = y0 + 1;
    for (int k = first; k <= last; k++) {
        const PastEvent *p = match_event(m, k);
        const Style ink = arena_event_style(p->ev.kind);
        char text[220];
        char turn[16];
        snprintf(turn, sizeof turn, "%3d", p->turn);
        grid_print(g, x + 2, y, turn, ink);
        message(m, k, text, sizeof text);
        y += grid_print_wrapped(g, x + 2 + TURN_W, y, room.width, y0 + h - 1 - y, text, ink);
    }
    if (ops_view.log_scroll < limit) grid_put(g, x + w - 2, y0 + 1, 0x2191, st[ST_FRAME]);
    if (ops_view.log_scroll > 0) grid_put(g, x + w - 2, y0 + room.rows, 0x2193, st[ST_FRAME]);
}
