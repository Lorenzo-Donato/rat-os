#include <stdio.h>

#include "core/guide.h"
#include "core/i18n.h"
#include "core/saves.h"
#include "scenes/editor_view.h"
#include "scenes/game.h"
#include "scenes/guide_parts.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "term/utf8.h"

GuideState guide_state = {.return_scene = SCENE_DESK, .quiz_pick = -1};

int guide_left_w(const Grid *g)
{
    int def_w = g->cols >= 100 ? 48 : g->cols / 2;
    int max_w = g->cols - 34;
    if (max_w < 30) max_w = 30;
    return split_resolve(&guide_split, def_w, 30, max_w);
}

Style guide_ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

void guide_draw_r07(Grid *g, int x, int y, const App *app, bool excited)
{
    Style fur = guide_ink(PAL_PHOSPHOR);
    bool still = app->settings.reduce_motion;
    bool blink = !still && (int)(app->time * 4.0) % 14 == 0;
    bool cheer = excited && !still && (int)(app->time * 6.0) % 2 == 0;
    grid_print(g, x, y, "(\\_/)", fur);
    grid_print(g, x, y + 1, blink ? "(-.-)" : cheer ? "(^o^)" : "(o.o)", guide_ink(excited ? PAL_SIGNAL : PAL_PHOSPHOR));
    grid_print(g, x, y + 2, " >v<~", fur);
}

void guide_open(App *app, int module_index, bool force_checkin)
{
    if (app->scene != SCENE_GUIDE) {
        guide_state.return_scene = app->scene;
    }
    guide_state.quiz_pick = -1;
    guide_state.quiz_solved = false;
    if (force_checkin || (module_index < 0 && !app->settings.onboarded)) {
        guide_state.view = GD_CHECKIN;
        guide_state.checkin_step = 0;
        guide_state.checkin_choice = app->settings.term_level;
    } else if (module_index >= 0 && module_index < guide_module_count()) {
        guide_state.view = GD_CARD;
        guide_state.mod = module_index;
        guide_state.card = 0;
        guide_state.visited_mask |= (1u << module_index);
    } else {
        GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
        guide_state.view = GD_HUB;
        guide_state.mod = rec.start_module;
        guide_state.mod_top = 0;
        guide_state.card = 0;
    }
    app->next_scene = SCENE_GUIDE;
}

void guide_enter(App *app)
{
    if (guide_state.return_scene == SCENE_GUIDE || guide_state.return_scene == SCENE_BOOT) {
        guide_state.return_scene = saves_current() >= 0 ? SCENE_DESK : SCENE_TITLE;
    }
    if (guide_state.view == GD_CHECKIN && guide_state.checkin_step == 0) {
        guide_state.checkin_choice = app->settings.term_level;
    }
}

void guide_update(App *app, double dt)
{
    if (guide_state.view == GD_CHECKIN) {
        guide_checkin_input(app);
    } else if (guide_state.view == GD_HUB) {
        const Grid *g = &app->grid;
        int lw = guide_left_w(g);
        int max_w = g->cols - 34;
        if (split_v_update(&guide_split, &app->pointer, g->cols, lw,
                           1, g->rows - 2, 30, max_w < 30 ? 30 : max_w, false)) {
            return;
        }
        guide_hub_input(app);
    } else if (guide_state.view == GD_SANDBOX) {
        const Grid *g = &app->grid;
        int lw = guide_sandbox_left_w(g);
        int max_w = g->cols - 34;
        if (split_v_update(&guide_sandbox_split, &app->pointer, g->cols, lw,
                           1, g->rows - 2, 34, max_w < 34 ? 34 : max_w, false)) {
            return;
        }
        guide_sandbox_input(app);
    } else {
        const GuideModule *m = guide_module(guide_state.mod);
        if (m != NULL && guide_state.card >= 0 && guide_state.card < m->card_count &&
            m->cards[guide_state.card].has_whiteboard && !app->settings.reduce_motion) {
            guide_state.diag_timer += dt;
            if (guide_state.diag_timer >= 3.5) {
                guide_state.diag_timer = 0.0;
                int fc = diagram_frame_count(m->cards[guide_state.card].whiteboard);
                if (fc > 0) guide_state.diag_frame = (guide_state.diag_frame + 1) % fc;
            }
        }
        guide_card_input(app);
    }
}

/* --- drawing -------------------------------------------------------------------- */

void guide_draw_top_bar(App *app, const char *title)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    grid_print_n(g, 1, 0, title, g->cols - 42, bar);
    if (app->settings.onboarded) {
        char tag[80];
        snprintf(tag, sizeof tag, "Term:%s | Ed:%s | C:%s ",
                 guide_level_short(0, app->settings.term_level, lang),
                 guide_level_short(1, app->settings.editor_level, lang),
                 guide_level_short(2, app->settings.code_level, lang));
        int w = (int)utf8_length(tag);
        if (g->cols - w - 1 > 2) {
            grid_print(g, g->cols - w - 1, 0, tag, dim);
        }
    }
}

void guide_draw_bottom_bar(Grid *g, const char *help)
{
    Style bar = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar);
    grid_print_n(g, 1, g->rows - 1, help, g->cols - 2, bar);
}

void guide_draw(App *app)
{
    grid_clear(&app->grid, guide_ink(PAL_PHOSPHOR));
    if (guide_state.view == GD_CHECKIN) {
        guide_checkin_draw(app);
    } else if (guide_state.view == GD_HUB) {
        guide_hub_draw(app);
    } else if (guide_state.view == GD_SANDBOX) {
        guide_sandbox_draw(app);
    } else {
        guide_card_draw(app);
    }
}
