/* The question before ESC leaves a scene. */
#include "app/app.h"
#include "app/display.h"
#include "app/keys.h"
#include "app/script.h"
#include "app/startup.h"
#include "app/window.h"
#include "core/i18n.h"
#include "raylib.h"
#include "scenes/game.h"
#include "scenes/handbook_view.h"
#include "scenes/leave_box.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "scenes/tutorial_view.h"
#include "term/render.h"

static StrId confirm_message_for(SceneId target)
{
    switch (target) {
    case SCENE_TITLE: return S_CONF_TO_TITLE;
    case SCENE_DESK: return S_CONF_TO_DESK;
    case SCENE_STORY: return S_CONF_TO_STORY;
    case SCENE_CATALOG: return S_CONF_TO_CATALOG;
    default: return S_CONF_TO_BACK;
    }
}

static void leave_box_rect(const Grid *g, int *bx, int *by, int *bw, int *bh)
{
    int w = 54;
    if (w > g->cols - 6) w = g->cols - 6;
    int h = 9;
    *bw = w;
    *bh = h;
    *bx = (g->cols - w) / 2;
    *by = (g->rows - h) / 2;
}

void leave_box_input(App *app)
{
    int bx, by, bw, bh;
    leave_box_rect(&app->grid, &bx, &by, &bw, &bh);
    int btn_y = by + bh - 3;
    int yes_x = bx + 4;
    int yes_w = (bw - 10) / 2;
    int no_x = yes_x + yes_w + 2;
    int no_w = bw - 8 - yes_w - 2;

    if (app->pointer.y == btn_y) {
        if (app->pointer.x >= yes_x && app->pointer.x < yes_x + yes_w) {
            app->confirm_sel = 0;
            if (app->pointer.pressed) {
                app->confirm_exit = false;
                app->next_scene = app->confirm_target;
                beeper_play(&app->beeper, BEEP_TICK);
                return;
            }
        } else if (app->pointer.x >= no_x && app->pointer.x < no_x + no_w) {
            app->confirm_sel = 1;
            if (app->pointer.pressed) {
                app->confirm_exit = false;
                beeper_play(&app->beeper, BEEP_KEY);
                return;
            }
        }
    } else if (app->pointer.pressed &&
               (app->pointer.x < bx || app->pointer.x >= bx + bw ||
                app->pointer.y < by || app->pointer.y >= by + bh)) {
        app->confirm_exit = false;
        beeper_play(&app->beeper, BEEP_KEY);
        return;
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_TAB)) {
        app->confirm_sel = 1 - app->confirm_sel;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_N)) {
        app->confirm_exit = false;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_Y)) {
        app->confirm_exit = false;
        app->next_scene = app->confirm_target;
        beeper_play(&app->beeper, BEEP_TICK);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        app->confirm_exit = false;
        if (app->confirm_sel == 0) {
            app->next_scene = app->confirm_target;
            beeper_play(&app->beeper, BEEP_TICK);
        } else {
            beeper_play(&app->beeper, BEEP_KEY);
        }
    }
    key_discard_text();
}

void leave_box_draw(App *app)
{
    if (!app->confirm_exit) {
        return;
    }
    Grid *g = &app->grid;
    int bx, by, bw, bh;
    leave_box_rect(g, &bx, &by, &bw, &bh);
    Style frame = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    Style text = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    Style dim = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    grid_window(g, bx, by, bw, bh, tr(S_CONF_TITLE), BOX_DOUBLE, frame);
    grid_print_wrapped(g, bx + 3, by + 2, bw - 6, 3, tr(confirm_message_for(app->confirm_target)), text);

    int btn_y = by + bh - 3;
    int yes_x = bx + 4;
    int yes_w = (bw - 10) / 2;
    int no_x = yes_x + yes_w + 2;
    int no_w = bw - 8 - yes_w - 2;
    Style yes_st = app->confirm_sel == 0 ? style_of(PAL_BG, PAL_AMBER, ATTR_NONE)
                                         : style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    Style no_st = app->confirm_sel == 1 ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE)
                                        : style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, yes_x, btn_y, yes_w, ' ', yes_st);
    grid_print_n(g, yes_x + 2, btn_y, tr(S_CONF_YES), yes_w - 3, yes_st);
    grid_hline(g, no_x, btn_y, no_w, ' ', no_st);
    grid_print_n(g, no_x + 2, btn_y, tr(S_CONF_NO), no_w - 3, no_st);
    grid_print_n(g, bx + 3, by + bh - 2, tr(S_CONF_HELP), bw - 6, dim);
}
