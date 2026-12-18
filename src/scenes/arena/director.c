#include "scenes/arena/director.h"

#include <stdio.h>
#include <stdlib.h>

#include "arena/feedback.h"
#include "core/i18n.h"
#include "scenes/arena/ops.h"

enum { LINGER = 4, YIELDED = 15 }; /* turns */

/* The player's rat nearest to where it happened. */
static int nearest_rat(const ArenaSession *s, int x, int y)
{
    const Arena *a = &s->match.arena;
    int best = -1;
    int least = 0;
    for (int i = 0; i < a->unit_count; i++) {
        const int far = abs(a->units[i].x - x) + abs(a->units[i].y - y);
        if (a->units[i].alive && session_runs(s, i) && (best < 0 || far < least)) {
            best = i;
            least = far;
        }
    }
    return best;
}

static bool somewhere(const ArenaEvent *ev)
{
    return ev->kind != EV_ROUND && ev->kind != EV_HUNGRY && ev->kind != EV_CAST && ev->kind != EV_RESEARCHED;
}

static void tell(ArenaSession *s, const ArenaEvent *ev)
{
    char what[220];
    arena_event_text(&s->match.arena, ev, what, sizeof what);
    const Callback cb = notice_of(&s->match.arena, ev, SIDE_COLONY);
    if (cb == CB_COUNT) {
        session_say(s, tr(S_AU_TOLD), s->match.arena.turn, what);
    } else {
        session_say(s, tr(s->bot.has[cb] ? S_AU_TOLD_HEARD : S_AU_TOLD_MISSED), s->match.arena.turn, what, bot_callback_name(cb));
    }
}

void director_note(ArenaSession *s)
{
    const int turn = s->match.arena.turn;
    const ArenaEvent *best = NULL;
    int weight = 0;
    /* only what the colony knows is in the history */
    for (int i = match_events_kept(&s->match) - 1; i >= 0 && match_event(&s->match, i)->turn == turn; i--) {
        const ArenaEvent *ev = &match_event(&s->match, i)->ev;
        const int w = feedback_priority(&s->match.arena, ev);
        if (w > 0 && w >= weight) {
            best = ev;
            weight = w;
        }
    }
    if (best == NULL || (turn < s->scene.until && weight <= s->scene.weight)) {
        return;
    }
    s->scene.weight = weight;
    s->scene.until = turn + LINGER;
    tell(s, best);
    const int rat = somewhere(best) ? nearest_rat(s, best->x, best->y) : -1;
    if (rat >= 0 && turn >= s->scene.yielded) {
        s->rat = rat;
        ops_look_at_rat(s);
    }
}

void director_yield(ArenaSession *s)
{
    s->scene.yielded = s->match.arena.turn + YIELDED;
}
