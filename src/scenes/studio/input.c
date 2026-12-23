/* RatStudio's keys. */
#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "arena/breaks.h"
#include "arena/word_help.h"
#include "core/catalog.h"
#include "core/difficulty.h"
#include "core/progress.h"
#include "core/trail.h"
#include "scenes/editor_view.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "scenes/studio/state.h"
#include "scenes/studio/views.h"

#define CHECK_AFTER 0.8   /* seconds without typing */

/* --- input -------------------------------------------------------------------- */

static void campaign_input(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE) || key_f(6)) {
        studio_state.view = VIEW_MISSION;
    } else if (key_enter()) {
        studio_state.view = VIEW_MISSION;
        if (tour_holds(app)) {
            snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_TU_HOLDS));
        } else {
            studio_open_stage(app, studio_state.selected);
        }
    } else if (key_hit(KEY_UP) && studio_state.selected > 0) {
        studio_state.selected--;
    } else if (key_hit(KEY_DOWN) && studio_state.selected < trail_count() - 1) {
        studio_state.selected++;
    }
    key_discard_text();
}

static void step_input(App *app)
{
    if (studio_state.edited) return;
    int last = memory_steps(studio_state.has_report ? &studio_state.report : NULL) - 1;
    int step = studio_state.step + key_page();
    if (step != studio_state.step && step >= 0 && step <= last) {
        studio_state.step = step;
        if (studio_state.view == VIEW_MEMORY && !studio_state.edited) {
            memory_line(&studio_state.report, step, studio_state.status, sizeof studio_state.status);
        }
        tutorial_event(&app->tutorial, TE_STEP);
    }
}

static void show_trail(void)
{
    studio_state.selected = trail_of(STAGE_MISSION, studio_state.mission);
    studio_state.view = VIEW_CAMPAIGN;
}

/* What shows beside the editor brings the panel back. */
static void show(View view)
{
    studio_state.view = view;
    studio_state.focus = false;
}

/* The keys that are not the editor's. Returns false if the scene or the
 * view changed and the frame is over. */
static bool command_input(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE) && !editor_view_escape(&studio_state.ed)) {
        if (studio_state.focus) {
            studio_state.focus = false;
            return true;
        }
        app->next_scene = studio_state.catalog_idx >= 0 ? SCENE_CATALOG : SCENE_DESK;
        return false;
    }
    if (key_focus()) {
        studio_state.focus = !studio_state.focus;
    }
    if (key_run()) {
        studio_state.focus = false; /* the answer is beside the code */
        studio_run_mission(app);
    }
    if (key_f(6)) {
        show_trail();
        return false;
    }
    if (key_f(7)) {
        show(studio_state.view == VIEW_MEMORY && !studio_state.focus ? VIEW_MISSION : VIEW_MEMORY);
        tutorial_event(&app->tutorial, TE_MEMORY);
    }
    if (key_f(8)) {
        studio_state.focus = false;
        studio_next_stage(app);
        return false;
    }
    if (key_ctrl() && IsKeyPressed(KEY_E)) {
        show(studio_state.view == VIEW_LESSON && !studio_state.focus ? VIEW_MISSION : VIEW_LESSON);
        tutorial_event(&app->tutorial, TE_EXPLAIN);
    }
    if (key_ctrl() && IsKeyPressed(KEY_S)) {
        studio_save_source(false);
    }
    if (key_ctrl() && IsKeyPressed(KEY_B)) {
        studio_toggle_point();
        tutorial_event(&app->tutorial, TE_BREAKPOINT);
    }
    if (key_ctrl() && IsKeyPressed(KEY_J)) studio_jump_point(studio_state.step, key_shift());
    if (key_ctrl() && IsKeyPressed(KEY_R)) {
        studio_start_over();
    }
    return true;
}

EditorBox studio_editor_box(const App *app)
{
    int y = studio_state.focus ? 0 : STUDIO_Y;
    const Grid *g = &app->grid;
    int bottom = g->rows - (studio_state.focus ? 2 : 3);
    return (EditorBox){y, studio_state.focus ? g->cols : panel_x(g), tutorial_floor(&app->tutorial, AT_STUDIO, bottom) - y};
}

static void editor_input(App *app, double dt)
{
    int before = buffer_line_count(&studio_state.ed.buf);
    int row = studio_state.ed.buf.row;
    int did = editor_view_input(&studio_state.ed, app);
    if (did != 0) {
        int top = studio_state.ed.buf.row < row ? studio_state.ed.buf.row : row;
        breaks_shift(&studio_state.points, "", top + 1, buffer_line_count(&studio_state.ed.buf) - before);
        studio_state.ed.break_count = breaks_in(&studio_state.points, "", studio_state.lines);
        if (studio_state.has_report && !studio_state.edited) {
            snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_STUDIO_CHANGED));
        }
        studio_state.edited = studio_state.unchecked = true;
        studio_state.ed.error = 0;
        studio_state.idle = 0.0;
    }
    if ((did & EDIT_COMPLETED) != 0) {
        tutorial_event(&app->tutorial, TE_COMPLETE);
    }
    studio_state.idle += dt;
    if (studio_state.unchecked && studio_state.idle > CHECK_AFTER) {
        studio_check_source();
    }
}

/* Marks the line of the step shown, when it is in the player's file and
 * the code is still the one that ran. */
static void mark_step(void)
{
    const VmSnapshot *snap = memory_snapshot(studio_state.has_report ? &studio_state.report : NULL, studio_state.step);
    studio_state.ed.mark = snap != NULL && snap->file == 0 && !studio_state.edited ? snap->line : 0;
}

void studio_update(App *app, double dt)
{
    if (!studio_state.ready) {
        app->next_scene = SCENE_DESK;
        return;
    }
    if (studio_lang != i18n_lang()) {
        Lang prev = studio_lang;
        studio_lang = i18n_lang();
        if (studio_take_source() && strcmp(studio_source, studio_starter_for(prev)) == 0) {
            buffer_set_text(&studio_state.ed.buf, studio_starter_for(studio_lang));
            studio_state.unchecked = true;
        }
    }
    if (!studio_state.focus) {
        const Grid *g = &app->grid;
        int max_w = g->cols - 36;
        if (split_v_update(&studio_split, &app->pointer, g->cols, panel_x(g),
                           STUDIO_Y, STUDIO_Y + studio_height(g) - 1,
                           28, max_w < 28 ? 28 : max_w, true)) {
            return;
        }
    }
    if (studio_state.view == VIEW_CAMPAIGN) {
        campaign_input(app);
        return;
    }
    if (!command_input(app)) {
        return;
    }
    step_input(app);
    editor_input(app, dt);
    mark_step();
    EditorBox box = studio_editor_box(app);
    editor_view_follow(&studio_state.ed, box.h - 2, box.w - 2 - EDITOR_GUTTER);
}
