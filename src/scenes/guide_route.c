/* The route: the order suggested across the modules, and where the player is. */
#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "guide/route.h"
#include "scenes/guide_parts.h"
#include "scenes/scenes.h"
#include "scenes/next_step.h"
#include "term/split.h"

enum { TOP = 1, FIRST_ROW = TOP + 1, MODULE_W = 15 };

static int chosen;
static bool from_hub;

static SplitRow columns_of(const Grid *g)
{
    static Split split;
    return split_columns(&split, 0, g->cols, 1, 2, (SplitPane[]){{g->cols * 3 / 5, 34}, {0, 30}});
}

/* Each stretch has a heading. */
static int row_of(int step)
{
    return step + route_at(step).stretch + 1;
}

static int list_rows(const Grid *g)
{
    return g->rows - 4;
}

static int first_row(const Grid *g)
{
    const int most = route_count() + route_stretch_count() - list_rows(g);
    int first = row_of(chosen) - list_rows(g) / 2;
    first = first > most ? most : first;
    return first < 0 ? 0 : first;
}

void guide_route_begin(App *app, bool hub)
{
    const NextStep s = next_step_now(app);
    from_hub = hub;
    chosen = s.step >= 0 ? s.step : route_count() - 1;
    guide_state.view = GD_ROUTE;
}

/* --- input ------------------------------------------------------------------------ */

static void choose(App *app, int step)
{
    if (step >= 0 && step < route_count() && step != chosen) {
        chosen = step;
        beeper_play(&app->beeper, BEEP_KEY);
    }
}

static void leave(App *app)
{
    beeper_play(&app->beeper, BEEP_KEY);
    if (from_hub) {
        guide_state.view = GD_HUB;
    } else {
        app->next_scene = guide_state.return_scene;
    }
}

static void pointer_input(App *app)
{
    const Grid *g = &app->grid;
    const GridPointer *p = &app->pointer;
    const SplitRow columns = columns_of(g);
    const int row = p->y - FIRST_ROW;
    if (p->x < 1 || p->x >= columns.size[0] - 1 || row < 0 || row >= list_rows(g)) {
        return;
    }
    if (p->wheel != 0) {
        choose(app, chosen + (p->wheel > 0 ? -1 : 1));
        return;
    }
    if (p->pressed) {
        for (int i = 0; i < route_count(); i++) {
            if (row_of(i) == first_row(g) + row) {
                choose(app, i);
                return;
            }
        }
    }
}

void guide_route_input(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        leave(app);
    } else if (key_hit(KEY_UP)) {
        choose(app, chosen - 1);
    } else if (key_hit(KEY_DOWN)) {
        choose(app, chosen + 1);
    } else if (IsKeyPressed(KEY_S) && !key_ctrl()) {
        beeper_play(&app->beeper, BEEP_TICK);
        next_step_open(app, next_step_now(app));
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        beeper_play(&app->beeper, BEEP_TICK);
        next_step_open_at(app, chosen);
    } else {
        pointer_input(app);
    }
    key_discard_text();
}

/* --- drawing ---------------------------------------------------------------------- */

static bool optional(const App *app, int step)
{
    return route_at(step).c_basics && app->settings.code_level >= FAMILIARITY_LEVELS - 1;
}

static void draw_step(const App *app, Grid *g, int step, int now, int y, int w)
{
    const bool over = route_finished(step);
    const Style st = step == chosen ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE)
                     : step == now  ? guide_ink(PAL_AMBER)
                     : over         ? guide_ink(PAL_SIGNAL)
                     : guide_ink(optional(app, step) ? PAL_DIM : PAL_PHOSPHOR);
    char count[24];
    snprintf(count, sizeof count, "%d/%d", route_done(step), route_size(step));
    const int count_x = 1 + w - 3 - (int)strlen(count);
    grid_hline(g, 2, y, w - 4, ' ', st);
    grid_print(g, 3, y, over ? "♦" : step == now ? "▸" : "·", st);
    grid_print_n(g, 5, y, route_module_name(route_at(step).module), MODULE_W - 1, st);
    grid_print_n(g, 5 + MODULE_W, y, route_title(step), count_x - 6 - MODULE_W, st);
    grid_print(g, count_x, y, count, st);
}

static void draw_list(const App *app, Grid *g, int now, int w)
{
    grid_window(g, 0, TOP, w, g->rows - 2, tr(S_RT_LIST), BOX_SINGLE, guide_ink(PAL_PHOSPHOR));
    const int first = first_row(g), last = first + list_rows(g) - 1;
    int stretch = -1;
    for (int i = 0; i < route_count(); i++) {
        const int row = row_of(i);
        if (route_at(i).stretch != stretch) {
            stretch = route_at(i).stretch;
            if (row - 1 >= first && row - 1 <= last) {
                grid_print_n(g, 2, FIRST_ROW + row - 1 - first, route_stretch_name(stretch), w - 4, guide_ink(PAL_NOTE));
            }
        }
        if (row >= first && row <= last) {
            draw_step(app, g, i, now, FIRST_ROW + row - first, w);
        }
    }
    if (first > 0) {
        grid_print(g, w - 2, FIRST_ROW, "↑", guide_ink(PAL_AMBER));
    }
    if (last < route_count() + route_stretch_count() - 1) {
        grid_print(g, w - 2, FIRST_ROW + last - first, "↓", guide_ink(PAL_AMBER));
    }
}

/* Where S leads, which may be a reading before the first step. */
static void draw_foot(Grid *g, NextStep next, int x, int w)
{
    char name[120];
    char line[160];
    const int y = g->rows - 9;
    next_step_name(next, name, sizeof name);
    snprintf(line, sizeof line, "S: %s", name);
    grid_hline(g, x, y, w, 0x2500, guide_ink(PAL_DIM));
    const int rows = grid_print_wrapped(g, x, y + 1, w, 2, line, guide_ink(PAL_AMBER));
    grid_print_wrapped(g, x, y + 1 + rows, w, 4, tr(S_RT_FREE), guide_ink(PAL_DIM));
}

static void draw_about(const App *app, Grid *g, NextStep next, int x, int w)
{
    const int now = next.step;
    grid_window(g, x, TOP, w, g->rows - 2, tr(S_RT_ABOUT), BOX_SINGLE, guide_ink(PAL_PHOSPHOR));
    const int tx = x + 2, tw = w - 4;
    int y = TOP + 2;
    grid_print_n(g, tx, y++, route_module_name(route_at(chosen).module), tw, guide_ink(PAL_NOTE));
    y += grid_print_wrapped(g, tx, y, tw, 2, route_title(chosen), guide_ink(PAL_SIGNAL)) + 1;
    y += grid_print_wrapped(g, tx, y, tw, 7, route_why(chosen), guide_ink(PAL_PHOSPHOR)) + 1;

    char line[160];
    const bool over = route_finished(chosen);
    snprintf(line, sizeof line, tr(S_RT_COUNT), route_done(chosen), route_size(chosen));
    grid_print_n(g, tx, y++, line, tw, guide_ink(PAL_DIM));
    if (!over) {
        snprintf(line, sizeof line, tr(S_RT_ACTIVITY), route_activity_title(chosen, route_activity(chosen)));
        y += grid_print_wrapped(g, tx, y, tw, 2, line, guide_ink(PAL_DIM));
    }
    y++;
    const StrId state = over ? S_RT_FINISHED : chosen == now ? S_RT_NOW : optional(app, chosen) ? S_RT_OPTIONAL : S_RT_LATER;
    grid_print_wrapped(g, tx, y, tw, 3, tr(state), guide_ink(chosen == now ? PAL_AMBER : PAL_SIGNAL));

    draw_foot(g, next, tx, tw);
}

void guide_route_draw(App *app)
{
    Grid *g = &app->grid;
    const NextStep next = next_step_now(app);
    const SplitRow columns = columns_of(g);
    guide_draw_top_bar(app, tr(S_RT_TITLE));
    draw_list(app, g, next.step, columns.size[0]);
    draw_about(app, g, next, columns.at[1], columns.size[1]);
    split_show(g, &columns, TOP, g->rows - 2);
    guide_draw_bottom_bar(g, tr(S_RT_HELP));
}
