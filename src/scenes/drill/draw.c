/* The screen of the API training: the list or the editor, and the bars. */
#include <stdio.h>

#include "arena/word_help.h"
#include "core/i18n.h"
#include "scenes/arena/ui.h"
#include "scenes/drill/state.h"
#include "scenes/todo_notes.h"
#include "scenes/scenes.h"
#include "term/utf8.h"

SplitRow desk_columns(const Grid *g)
{
    static Split split;
    const int right = g->cols >= 120 ? 58 : 46;
    return split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{0, 34}, {right, 34}});
}

/* --- the list -------------------------------------------------------------------- */

static bool heads_group(int drill)
{
    return drill == 0 || drill_at(drill - 1)->group != drill_at(drill)->group;
}

int desk_row_of(int drill)
{
    int row = drill;
    for (int i = 0; i <= drill && i < drill_count(); i++) {
        row += heads_group(i) ? 1 : 0;
    }
    return row;
}

int desk_list_rows(void)
{
    return desk_row_of(drill_count() - 1) + 1;
}

int desk_drill_of_row(int row)
{
    for (int i = 0; i < drill_count(); i++) {
        if (desk_row_of(i) == row) {
            return i;
        }
    }
    return -1;
}

static int list_h(const Grid *g)
{
    return g->rows - DESK_Y - DESK_FOOT - 2;
}

int desk_list_first(const Grid *g)
{
    int first = desk_row_of(drill_desk.at) - list_h(g) / 2;
    const int last = desk_list_rows() - list_h(g);
    first = first > last ? last : first;
    return first < 0 ? 0 : first;
}

static void draw_heading(Grid *g, DrillGroup group, int y, int w)
{
    int done = 0;
    int all = 0;
    char line[96];
    for (int i = 0; i < drill_count(); i++) {
        if (drill_at(i)->group == group) {
            all++;
            done += drill_solved(i) ? 1 : 0;
        }
    }
    grid_print_n(g, 2, y, drill_group_name(group), w - 10, arena_ink(PAL_AMBER));
    snprintf(line, sizeof line, "%d/%d", done, all);
    grid_print(g, w - 2 - (int)utf8_length(line), y, line, arena_ink(done == all ? PAL_SIGNAL : PAL_DIM));
}

static void draw_drill(Grid *g, int drill, int y, int w)
{
    const bool chosen = drill == drill_desk.at;
    const bool solved = drill_solved(drill);
    const Style st = chosen ? arena_stamp(PAL_SIGNAL) : arena_ink(solved ? PAL_SIGNAL : PAL_PHOSPHOR);
    grid_hline(g, 2, y, w - 4, ' ', st);
    grid_print(g, 3, y, solved ? "●" : "·", st);
    grid_print_n(g, 5, y, drill_at(drill)->words, w - 8, st);
}

static void draw_list(Grid *g, int w, int h)
{
    grid_pane(g, 0, DESK_Y, w, h, tr(S_DR_LIST), BOX_SINGLE, arena_ink(PAL_PHOSPHOR));
    const int first = desk_list_first(g);
    for (int i = 0; i < drill_count(); i++) {
        const int y = DESK_Y + 1 + desk_row_of(i) - first;
        if (heads_group(i) && y - 1 > DESK_Y && y - 1 < DESK_Y + h - 1) {
            draw_heading(g, drill_at(i)->group, y - 1, w);
        }
        if (y > DESK_Y && y < DESK_Y + h - 1) {
            draw_drill(g, i, y, w);
        }
    }
    grid_unclip(g);
}

/* --- the bars ---------------------------------------------------------------------- */

static void draw_title(Grid *g)
{
    const Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    const Style dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    char line[80];
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    grid_print(g, 1, 0, tr(S_DR_TITLE), bar);
    snprintf(line, sizeof line, tr(S_DR_COUNT), drill_solved_count(), drill_count());
    grid_print(g, 18, 0, line, dim);
    if (drill_desk.unsaved) {
        grid_print(g, g->cols - 34, 0, tr(S_UNSAVED), style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
    }
    grid_print(g, g->cols - 20, 0, tr(S_MN_KEY), dim);
}

/* The answer of F5, or the mistake under the typing. */
static void draw_message(Grid *g)
{
    const EditorView *ed = &drill_desk.ed;
    char line[sizeof drill_desk.status];
    PaletteIndex tone = drill_desk.tone;
    snprintf(line, sizeof line, "%s", drill_desk.status);
    if (ed->error > 0 && tone != PAL_FAULT) {
        snprintf(line, sizeof line, tr(S_STUDIO_LINT), drill_desk.mistake.line, drill_desk.mistake.msg);
        tone = PAL_FAULT;
    }
    grid_print_wrapped(g, 1, g->rows - DESK_FOOT, g->cols - 2, DESK_FOOT - 1, line, arena_ink(tone));
}

static void draw_help(Grid *g)
{
    const Style bar = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    const StrId help = !drill_desk.practicing ? S_DR_LIST_HELP : S_DR_HELP;
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar);
    grid_print_n(g, 1, g->rows - 1, tr(help), g->cols - 2, bar);
}

void drill_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, arena_ink(PAL_PHOSPHOR));
    if (!drill_desk.ready) {
        return;
    }
    const SplitRow columns = desk_columns(g);
    const int h = g->rows - DESK_Y - DESK_FOOT;
    if (drill_desk.practicing) {
        char name[64];
        drill_file_name(drill_desk.at, name, sizeof name);
        static char text[DRILL_CODE_BYTES];
        LiveCode live;
        desk_live(&live, text, sizeof text);
        todo_notes(&drill_desk.ed, &live);
        editor_view_draw(&drill_desk.ed, g, 0, DESK_Y, columns.size[0], h, name, true);
        draw_message(g);
    } else {
        draw_list(g, columns.size[0], h);
    }
    desk_panel_draw(g, columns.at[1], DESK_Y, columns.size[1], h);
    split_show(g, &columns, DESK_Y, DESK_Y + h - 1);
    draw_title(g);
    draw_help(g);
}
