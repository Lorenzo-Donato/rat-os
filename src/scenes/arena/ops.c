#include "scenes/arena/ops.h"

#include <stdlib.h>

#include "arena/fields.h"
#include "arena/match_save.h"
#include "core/difficulty.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "core/story.h"
#include "scenes/arena/bench_view.h"
#include "scenes/arena/board.h"
#include "scenes/arena/code.h"
#include "scenes/arena/director.h"
#include "scenes/arena/ops_parts.h"
#include "scenes/arena/replay.h"
#include "scenes/arena/report.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/setup.h"
#include "scenes/arena/side_panels.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "scenes/split.h"

OpsView ops_view = {.look.cursor = true};

int ops_side_w(const Grid *g)
{
    int def_w = SCREEN_COLS - BOARD_W;
    int max_w = g->cols - 34;
    if (max_w < 32) max_w = 32;
    return split_resolve(&ops_view.side_split, def_w, 32, max_w);
}

void ops_draw(ArenaSession *s, Grid *g)
{
    const Match *m = &s->match;
    bool finished = session_battle(s) && !s->replaying && m->arena.outcome != OUTCOME_RUNNING;
    if (finished && !ops_view.finished) ops_view.wide = false; /* show the result once, then allow zoom again */
    ops_view.finished = finished;
    if (!ops_view.placed || ops_view.field != s->field) {
        ops_view.log_scroll = 0;
        ops_view.placed = true;
        ops_view.field = s->field;
        ops_view.look.cur_x = m->arena.colony[SIDE_COLONY].nest_x;
        ops_view.look.cur_y = m->arena.colony[SIDE_COLONY].nest_y;
    }
    if (ops_view.log_turn > m->arena.turn || m->event_count < ops_view.log_count) {
        ops_view.log_scroll = 0;
    } else if (ops_view.log_scroll > 0) {
        ops_view.log_scroll += m->event_count - ops_view.log_count;
    }
    ops_view.log_count = m->event_count;
    ops_view.log_turn = m->arena.turn;
    ops_view.look.cursor = !s->by_hand;
    if (ops_view.picker) {
        ops_picker_draw(g);
    } else if (setup_is_open()) {
        setup_draw(s, g);
    } else if (ops_view.wide) {
        ops_draw_wide(s, g);
    } else {
        ops_draw_panels(s, g);
    }
}

bool ops_escape(ArenaSession *s)
{
    if (ops_view.picker) {
        ops_view.picker = false;
    } else if (setup_is_open() && setup_escape()) {
        s->status[0] = 0;
    } else if (setup_is_open()) {
        setup_close(s);
    } else if (s->desk.trying > 0 || s->desk.tried) {
        desk_rehearsal_end(s);
    } else if (s->replaying) {
        session_replay(s, false);
    } else if (ops_view.wide) {
        ops_view.wide = false;
    } else {
        return false;
    }
    return true;
}

StrId ops_help(const ArenaSession *s)
{
    if (ops_view.picker) {
        return S_PR_HELP;
    }
    if (setup_is_open()) {
        return bench_view_open() ? S_BN_HELP : battles()->free ? S_BT_HELP : S_BT_HELP_RUN;
    }
    if (desk_run(s) && !s->replaying && session_battle(s)) {
        return S_RN_HELP_OPS;
    }
    return s->replaying ? (session_battle(s) ? S_RW_HELP : S_RW_HELP_FIELD) : session_battle(s) ? S_BT_HELP_OPS : s->by_hand ? S_AR_HELP_HAND : S_AR_HELP_OPS;
}
