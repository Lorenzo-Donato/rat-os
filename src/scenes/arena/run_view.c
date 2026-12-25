#include "scenes/arena/run_view.h"

#include <stdio.h>

#include "battle/difficulty.h"
#include "core/i18n.h"
#include "scenes/arena/ui.h"

const char *run_answer(Module m)
{
    static const StrId answers[MOD_COUNT] = {
        [MOD_NONE] = S_RA_BYTES,       [MOD_SPELLS] = S_RA_SPELLS,   [MOD_MONUMENT] = S_RA_MONUMENT, [MOD_WALLS] = S_RA_WALLS,
        [MOD_BARRACKS] = S_RA_BARRACKS, [MOD_WORKSHOP] = S_RA_WORKSHOP, [MOD_INNS] = S_RA_INNS,         [MOD_LIBRARY] = S_RA_LIBRARY,
        [MOD_SCHOOL] = S_RA_SCHOOL,    [MOD_TUNNELS] = S_RA_TUNNELS, [MOD_ATLAS] = S_RA_ATLAS,
    };
    return tr(answers[m >= MOD_NONE && m < MOD_COUNT ? m : MOD_NONE]);
}

/* "2/3", "3/6 telhas", "feita" */
static void progress_text(const Arena *a, Side side, char *out, size_t size)
{
    const RunSide *r = &a->colony[side].run;
    int of;
    const int done = task_progress(a, side, &of);
    if (r->solved > 0) {
        snprintf(out, size, "%s", tr(S_RN_DONE));
    } else if (a->task.kind == TASK_RAIN) {
        snprintf(out, size, tr(S_RN_TILES), r->slips, RAIN_SPARES);
    } else {
        snprintf(out, size, "%d/%d", done, of);
    }
}

void run_line(const ArenaSession *s, char *out, size_t size)
{
    const Arena *a = &s->match.arena;
    char mine[40];
    char theirs[40];
    progress_text(a, SIDE_COLONY, mine, sizeof mine);
    progress_text(a, SIDE_RIVAL, theirs, sizeof theirs);
    snprintf(out, size, tr(S_RN_LINE), a->round + 1, RUN_ROUNDS, task_name(a->task.kind), mine, theirs, arena_round_left(a));
}

/* What the files still ask for, or that there is nothing: the first in
 * full, and one row at least for each of the others. */
static int draw_files(const ArenaSession *s, Grid *g, int x, int y, int w, int rows)
{
    const Style *st = arena_styles();
    DeskTodo files[DESK_FILES];
    char line[400];
    const int n = desk_pending(s, files);
    if (n == 0 && rows > 0) {
        grid_print_n(g, x, y, tr(S_RN_NOTHING_LEFT), w, st[ST_DIM]);
        return 1;
    }
    int used = 0;
    for (int i = 0; i < n && used < rows; i++) {
        const Todo *t = &files[i].todo;
        const int left = rows - used - (n - 1 - i);
        snprintf(line, sizeof line, tr(S_RN_FILE_OPEN), files[i].path, t->line, t->text[0] != 0 ? ": " : "", t->text);
        if (left > 1) {
            used += grid_print_wrapped(g, x, y + used, w, left, line, st[ST_FAULT]);
        } else {
            grid_print_n(g, x, y + used++, line, w, st[ST_FAULT]);
        }
    }
    return used;
}

static void title_text(const Arena *a, char *out, size_t size)
{
    snprintf(out, size, tr(S_RN_PANEL), a->round + 1, RUN_ROUNDS, task_name(a->task.kind));
}

void run_small_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const bool done = a->colony[SIDE_COLONY].run.solved > 0;
    char text[400];
    char mine[40];
    snprintf(text, sizeof text, "%d/%d · %s", a->round + 1, RUN_ROUNDS, task_name(a->task.kind)); /* the long title is cut here */
    grid_pane(g, x, y, w, h, text, BOX_SINGLE, st[done ? ST_FRAME : ST_WARM]);
    const int bottom = y + h - 1;
    int row = y + 1;
    task_rule(a, text, sizeof text);
    row += grid_print_wrapped(g, x + 2, row, w - 3, h - 6, text, st[done ? ST_DIM : ST_WARM]);
    progress_text(a, SIDE_COLONY, mine, sizeof mine);
    snprintf(text, sizeof text, tr(S_RN_SMALL_1), mine, arena_round_left(a));
    grid_print_n(g, x + 2, row++, text, w - 3, st[ST_TEXT]);
    snprintf(text, sizeof text, tr(a->colony[SIDE_RIVAL].run.solved > 0 ? S_RN_SMALL_RIVAL_DID : S_RN_SMALL_RIVAL_NOT), desk_rehearsals_left(s));
    grid_print_n(g, x + 2, row++, text, w - 3, st[a->colony[SIDE_RIVAL].run.solved > 0 ? ST_FAULT : ST_DIM]);
    draw_files(s, g, x + 2, row, w - 3, bottom - row);
}

void run_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const int bottom = y + h - 1;
    char text[400];
    title_text(a, text, sizeof text);
    grid_pane(g, x, y, w, h, text, BOX_SINGLE, st[ST_WARM]);
    int row = y + 1;
    task_rule(a, text, sizeof text);
    row += grid_print_wrapped(g, x + 2, row, w - 4, 3, text, st[ST_WARM]);
    grid_print_n(g, x + 2, row++, task_risk(a->task.kind), w - 4, st[ST_FAULT]);
    run_line(s, text, sizeof text);
    grid_print_n(g, x + 2, row++, text, w - 4, st[ST_TEXT]);
    row += draw_files(s, g, x + 2, row, w - 4, bottom - 1 - row);
    if (row < bottom) {
        snprintf(text, sizeof text, tr(S_RN_WHAT_NOW), desk_rehearsal_turns(s), desk_rehearsals_left(s));
        grid_print_n(g, x + 2, bottom - 1, text, w - 4, st[ST_DIM]);
    }
}

int run_words_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int rows)
{
    const TaskKind k = s->match.arena.task.kind;
    if (!level_rules(level_now())->advice) {
        return 0;
    }
    return grid_print_wrapped(g, x, y, w, rows, task_words(k), arena_styles()[ST_DIM]);
}

/* --- the end ------------------------------------------------------------------------- */

static void side_line(const Arena *a, Side side, const char *name, char *out, size_t size)
{
    const RunSide *r = &a->colony[side].run;
    int n = snprintf(out, size, tr(S_RN_REPORT), name, r->seals, RUN_ROUNDS);
    for (int k = 1; k <= RUN_OFFERS && n > 0 && n < (int)size; k++) {
        n += snprintf(out + n, size - (size_t)n, "%s%s", k > 1 ? ", " : "", module_name((Module)r->took[k]));
    }
}

int run_report_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int rows)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    char line[200];
    if (!a->run || rows < 2) {
        return 0;
    }
    side_line(a, SIDE_COLONY, tr(S_RP_YOU), line, sizeof line);
    grid_print_n(g, x, y, line, w, st[ST_WARM]);
    side_line(a, SIDE_RIVAL, s->foe_name, line, sizeof line);
    grid_print_n(g, x, y + 1, line, w, st[ST_FAULT]);
    return 2;
}
