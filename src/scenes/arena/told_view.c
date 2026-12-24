#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "arena/word_help.h"
#include "core/i18n.h"
#include "scenes/arena/told_view.h"
#include "scenes/arena/ui.h"

/* Inside tab 6: what the game told the program, and what went by without
 * a function to hear it. */

enum { X = 2, HEARD_X = 30, MISSED_X = 42, BAR_X = 56, TOP = TAB_Y + 4 };

static int chosen;

/* Where the player wrote a function; false if nowhere. */
static bool defined_at(const ArenaSession *s, const char *name, char *path, size_t size, int *line)
{
    const Worktree *wt = &s->project->wt;
    char want[48];
    snprintf(want, sizeof want, "void %s(", name);
    for (int i = 0; i < wt->count; i++) {
        if (wt->nodes[i].is_dir || !bot_is_source(wt->nodes[i].path)) {
            continue;
        }
        *line = 1;
        for (const char *p = session_text(s, wt->nodes[i].path); p != NULL && *p != 0; ++*line) {
            if (strncmp(p, want, strlen(want)) == 0) {
                snprintf(path, size, "%s", wt->nodes[i].path);
                return true;
            }
            p += strcspn(p, "\n");
            p += *p == '\n';
        }
    }
    return false;
}

void told_input(ArenaSession *s, App *app)
{
    chosen = (chosen + key_hit(KEY_DOWN) - key_hit(KEY_UP) + notice_count()) % notice_count();
    if (key_enter()) {
        const char *name = bot_callback_name(notice_at(chosen));
        char path[WT_PATH_BYTES];
        int line;
        if (defined_at(s, name, path, sizeof path, &line)) {
            monitor_show_line(s, app, path, line);
        } else {
            session_say(s, tr(S_MO_TOLD_NO_CODE), name);
            beeper_play(&app->beeper, BEEP_FAULT);
        }
    }
}

static void draw_bar(Grid *g, int y, Told t, int most)
{
    const int wide = g->cols - BAR_X - 4;
    const int heard = t.heard * wide / most;
    const int all = (t.heard + t.missed) * wide / most;
    const int least = t.heard + t.missed > 0;
    for (int i = 0; i < (all > least ? all : least); i++) {
        const bool ok = i < heard || t.missed == 0;
        grid_put(g, BAR_X + i, y, ok ? 0x2588 : 0x2591, arena_ink(ok ? PAL_PHOSPHOR : PAL_FAULT));
    }
}

void told_draw(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const int now = s->match.arena.turn; /* in a replay, up to the turn shown */
    char line[300];
    int most = 1;
    for (int i = 0; i < notice_count(); i++) {
        const Told t = reactions_sum(&s->told, notice_at(i), 1, now);
        most = t.heard + t.missed > most ? t.heard + t.missed : most;
    }
    grid_print(g, X, TOP - 1, tr(S_MO_TOLD_HEAD), st[ST_DIM]);
    grid_print(g, HEARD_X, TOP - 1, tr(S_MO_TOLD_HEARD), st[ST_DIM]);
    grid_print(g, MISSED_X, TOP - 1, tr(S_MO_TOLD_MISSED), st[ST_DIM]);
    for (int i = 0; i < notice_count(); i++) {
        const Callback cb = notice_at(i);
        const Told t = reactions_sum(&s->told, cb, 1, now);
        grid_print(g, X, TOP + i, bot_callback_name(cb), st[i == chosen ? ST_SEL : t.missed > 0 ? ST_FAULT : t.heard > 0 ? ST_TEXT : ST_DIM]);
        snprintf(line, sizeof line, "%7d", t.heard);
        grid_print(g, HEARD_X, TOP + i, line, st[t.heard > 0 ? ST_TEXT : ST_DIM]);
        snprintf(line, sizeof line, "%10d", t.missed);
        grid_print(g, MISSED_X, TOP + i, line, st[t.missed > 0 ? ST_FAULT : ST_DIM]);
        draw_bar(g, TOP + i, t, most);
    }
    const int y = TOP + notice_count() + 1;
    if (word_help(&s->match.arena, bot_callback_name(notice_at(chosen)), line, sizeof line)) {
        grid_print_wrapped(g, X, y, g->cols - 4, 3, line, st[ST_WARM]);
    }
    grid_print_wrapped(g, X, y + 4, g->cols - 4, 2, tr(S_MO_TOLD_NOTE), st[ST_DIM]);
}
