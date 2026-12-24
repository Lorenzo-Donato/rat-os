/* The Academy: the check-in, the plan and the list of guides. */
#include <stdio.h>

#include "app/keys.h"
#include "core/catalog.h"
#include "core/difficulty.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "core/progress.h"
#include "core/story.h"
#include "core/trail.h"
#include "scenes/guide_parts.h"
#include "scenes/scenes.h"
#include "term/split.h"

/* --- input ---------------------------------------------------------------------- */

static void checkin_commit(App *app, int choice)
{
    beeper_play(&app->beeper, BEEP_TICK);
    if (guide_state.checkin_step == 0) {
        app->settings.term_level = choice;
        guide_state.checkin_step = 1;
        guide_state.checkin_choice = app->settings.editor_level;
    } else if (guide_state.checkin_step == 1) {
        app->settings.editor_level = choice;
        guide_state.checkin_step = 2;
        guide_state.checkin_choice = app->settings.code_level;
    } else if (guide_state.checkin_step == 2) {
        app->settings.code_level = choice;
        if (!app->settings.onboarded) {
            app->settings.handbook_full = choice == FAMILIARITY_LEVELS - 1; /* Tab in the Handbook changes it */
        }
        app->settings.onboarded = true;
        guide_state.checkin_step = 3;
    } else {
        GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
        guide_state.mod = rec.start_module;
        guide_state.mod_top = 0;
        guide_state.view = GD_HUB;
    }
}

void guide_checkin_input(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        app->settings.onboarded = true;
        GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
        guide_state.mod = rec.start_module;
        guide_state.mod_top = 0;
        guide_state.view = GD_HUB;
        beeper_play(&app->beeper, BEEP_KEY);
        key_discard_text();
        return;
    }
    if (guide_state.checkin_step < GUIDE_CHECKIN_QUESTIONS) {
        if (key_hit(KEY_UP)) {
            guide_state.checkin_choice = (guide_state.checkin_choice + 2) % 3;
            beeper_play(&app->beeper, BEEP_KEY);
        } else if (key_hit(KEY_DOWN)) {
            guide_state.checkin_choice = (guide_state.checkin_choice + 1) % 3;
            beeper_play(&app->beeper, BEEP_KEY);
        }
        int ch;
        while ((ch = key_char()) != 0) {
            if (ch >= '1' && ch <= '3') {
                checkin_commit(app, ch - '1');
                key_discard_text();
                return;
            }
        }
        if (key_enter() || IsKeyPressed(KEY_SPACE)) {
            checkin_commit(app, guide_state.checkin_choice);
        }
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        checkin_commit(app, 0);
    }
    key_discard_text();
}

static GuideStartPlan guide_current_plan(const App *app)
{
    return guide_start_plan(app->settings.term_level, app->settings.editor_level, app->settings.code_level,
                            level_now(), trail_done_count(progress()), story_progress()->cleared,
                            catalog_solved_count(catalog_progress(), -1));
}

static void launch_plan(App *app)
{
    GuideStartPlan p = guide_current_plan(app);
    beeper_play(&app->beeper, BEEP_TICK);
    switch (p.route) {
    case GUIDE_ROUTE_TUTORIAL:
        guide_state.mod = p.tutorial_module;
        guide_state.view = GD_CARD;
        guide_state.card = 0;
        guide_state.diag_frame = 0;
        guide_state.diag_timer = 0.0;
        guide_state.quiz_pick = -1;
        guide_state.quiz_solved = false;
        guide_state.visited_mask |= (1u << guide_state.mod);
        break;
    case GUIDE_ROUTE_STUDIO:
        catalog_set_active(-1);
        app->next_scene = SCENE_STUDIO;
        break;
    case GUIDE_ROUTE_STORY:
        app->next_scene = SCENE_STORY;
        break;
    case GUIDE_ROUTE_ARENA:
        arena_open_practice(app);
        break;
    case GUIDE_ROUTE_CATALOG:
        app->next_scene = SCENE_CATALOG;
        break;
    }
}

void guide_hub_input(App *app)
{
    int count = guide_module_count();
    if (IsKeyPressed(KEY_ESCAPE)) {
        beeper_play(&app->beeper, BEEP_KEY);
        app->next_scene = guide_state.return_scene;
        key_discard_text();
        return;
    }
    if (key_hit(KEY_UP)) {
        guide_state.mod = (guide_state.mod + count - 1) % count;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (key_hit(KEY_DOWN)) {
        guide_state.mod = (guide_state.mod + 1) % count;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (IsKeyPressed(KEY_S) && !key_ctrl()) {
        launch_plan(app);
    } else if (IsKeyPressed(KEY_P) && !key_ctrl()) {
        guide_state.view = GD_CHECKIN;
        guide_state.checkin_step = 0;
        guide_state.checkin_choice = app->settings.term_level;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        guide_state.view = GD_CARD;
        guide_state.card = 0;
        guide_state.diag_frame = 0;
        guide_state.diag_timer = 0.0;
        guide_state.quiz_pick = -1;
        guide_state.quiz_solved = false;
        guide_state.visited_mask |= (1u << guide_state.mod);
        beeper_play(&app->beeper, BEEP_TICK);
    }
    key_discard_text();
}

void guide_checkin_draw(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    guide_draw_top_bar(app, tr(S_GD_CHECKIN_TITLE));

    int box_w = g->cols >= 100 ? 86 : g->cols - 4;
    int box_h = g->rows - 5;
    int bx = (g->cols - box_w) / 2;
    int by = 2;
    grid_window(g, bx, by, box_w, box_h, tr(S_GD_CHECKIN_TITLE), BOX_DOUBLE, guide_ink(PAL_AMBER));

    guide_draw_r07(g, bx + 3, by + 2, app, guide_state.checkin_step == GUIDE_CHECKIN_QUESTIONS);
    int tx = bx + 11;
    int tw = box_w - 14;

    if (guide_state.checkin_step < GUIDE_CHECKIN_QUESTIONS) {
        int y = by + 2;
        y += grid_print_wrapped(g, tx, y, tw, 3, tr(S_GD_CHECKIN_INTRO), guide_ink(PAL_SIGNAL)) + 2;
        grid_hline(g, bx + 2, y++, box_w - 4, 0x2500, guide_ink(PAL_DIM));
        y++;
        const char *q = guide_checkin_question(guide_state.checkin_step, lang);
        y += grid_print_wrapped(g, bx + 4, y, box_w - 8, 2, q, guide_ink(PAL_AMBER)) + 2;

        for (int i = 0; i < 3; i++) {
            bool sel = (i == guide_state.checkin_choice);
            Style st = sel ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : guide_ink(PAL_PHOSPHOR);
            grid_hline(g, bx + 4, y, box_w - 8, ' ', st);
            char row[160];
            snprintf(row, sizeof row, " %s [%d] %s",
                     sel ? "\xe2\x96\xb8" : " ", i + 1,
                     guide_checkin_choice(guide_state.checkin_step, i, lang));
            grid_print_n(g, bx + 4, y, row, box_w - 8, st);
            y += 2;
        }
    } else {
        GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
        int y = by + 2;
        grid_print(g, tx, y++, tr(S_GD_RESULT_TITLE), guide_ink(PAL_AMBER));
        char prof[160];
        snprintf(prof, sizeof prof, tr(S_GD_PROFILE_FMT), rec.badge[lang],
                 guide_level_short(0, app->settings.term_level, lang),
                 guide_level_short(1, app->settings.editor_level, lang),
                 guide_level_short(2, app->settings.code_level, lang));
        grid_print_n(g, tx, y++, prof, tw, guide_ink(PAL_SIGNAL));
        y += 2;
        grid_hline(g, bx + 2, y++, box_w - 4, 0x2500, guide_ink(PAL_DIM));
        y++;
        y += grid_print_wrapped(g, bx + 4, y, box_w - 8, 5, rec.welcome[lang], guide_ink(PAL_PHOSPHOR)) + 2;

        char diff[96];
        snprintf(diff, sizeof diff, tr(S_GD_SUGGEST_DIFF), level_name(rec.suggested_level));
        grid_print_n(g, bx + 4, y, diff, box_w - 8, guide_ink(PAL_NOTE));
        y += 2;

        Style cta = style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
        grid_hline(g, bx + 4, y, box_w - 8, ' ', cta);
        char btn[140];
        snprintf(btn, sizeof btn, " \xe2\x96\xb8 %s", tr(S_GD_RESULT_CTA));
        grid_print_n(g, bx + 4, y, btn, box_w - 8, cta);
    }

    guide_draw_bottom_bar(g, tr(S_GD_CHECKIN_HELP));
}

/* A module in the list: two rows, its title and what it is about. */
static void draw_module(Grid *g, const GuideRecommendation *rec, int i, int y, int left_w, Lang lang)
{
    const GuideModule *m = guide_module(i);
    bool sel = (i == guide_state.mod);
    bool is_rec = (rec->recommended & (1u << i)) != 0;
    bool seen = (guide_state.visited_mask & (1u << i)) != 0;
    const char *mark = is_rec ? "\xe2\x99\xa6" /* ♦ */
                     : seen   ? "\xe2\x97\x8f" /* ● */
                              : "\xc2\xb7";    /* · */
    Style st = sel ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE)
             : is_rec ? guide_ink(PAL_AMBER)
                      : guide_ink(PAL_PHOSPHOR);
    Style sub_st = sel ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : guide_ink(PAL_DIM);
    grid_hline(g, 2, y, left_w - 4, ' ', st);
    char line[128];
    snprintf(line, sizeof line, " %s %d. %s", mark, i + 1, m->title[lang]);
    grid_print_n(g, 2, y, line, left_w - 4, st);
    grid_hline(g, 2, y + 1, left_w - 4, ' ', sub_st);
    char sub[128];
    snprintf(sub, sizeof sub, "     %s", m->subtitle[lang]);
    grid_print_n(g, 2, y + 1, sub, left_w - 4, sub_st);
}

static void draw_module_list(Grid *g, const GuideRecommendation *rec, int left_w, int win_h, Lang lang)
{
    grid_window(g, 0, 1, left_w, win_h, tr(S_GD_HUB_LIST), BOX_SINGLE, guide_ink(PAL_PHOSPHOR));
    int count = guide_module_count();
    int visible = (win_h - 3) / 3;
    if (visible < 1) visible = 1;
    if (guide_state.mod < guide_state.mod_top) guide_state.mod_top = guide_state.mod;
    if (guide_state.mod >= guide_state.mod_top + visible) guide_state.mod_top = guide_state.mod - visible + 1;
    if (guide_state.mod_top > count - visible) guide_state.mod_top = count - visible;
    if (guide_state.mod_top < 0) guide_state.mod_top = 0;

    int y = 3;
    for (int i = guide_state.mod_top; i < count && y + 2 <= win_h; i++) {
        draw_module(g, rec, i, y, left_w, lang);
        y += 3;
    }
    if (guide_state.mod_top > 0) {
        grid_print(g, left_w - 4, 2, "\xe2\x86\x91", guide_ink(PAL_AMBER));
    }
    if (guide_state.mod_top + visible < count) {
        grid_print(g, left_w - 4, win_h - 1, "\xe2\x86\x93", guide_ink(PAL_AMBER));
    }
}

/* Who the player is to R-07. Returns the row after it. */
static int draw_profile(App *app, const GuideRecommendation *rec, int rx, int ry, int rw)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    guide_draw_r07(g, rx, ry, app, false);
    char prof[96];
    snprintf(prof, sizeof prof, "%s: %s", lang == LANG_EN ? "Profile" : "Perfil", rec->badge[lang]);
    grid_print_n(g, rx + 8, ry, prof, rw - 8, guide_ink(PAL_AMBER));
    int wrows = grid_print_wrapped(g, rx + 8, ry + 1, rw - 8, 6, rec->welcome[lang], guide_ink(PAL_DIM));
    ry += (wrows + 1 > 4 ? wrows + 2 : 5);

    grid_hline(g, rx, ry++, rw, 0x2500, guide_ink(PAL_DIM));
    ry++;
    return ry;
}

/* What the chosen module teaches and what it opens. Returns the row after it. */
static int draw_module_preview(Grid *g, const GuideModule *sel, bool recommended, int rx, int ry, int rw, Lang lang)
{
    grid_print_n(g, rx, ry++, sel->title[lang], rw, guide_ink(PAL_SIGNAL));
    if (recommended) {
        grid_print_n(g, rx, ry++, tr(S_GD_RECOMMENDED), rw, guide_ink(PAL_AMBER));
    }
    ry++;
    ry += grid_print_wrapped(g, rx, ry, rw, 6, sel->summary[lang], guide_ink(PAL_PHOSPHOR)) + 2;

    char meta[96];
    snprintf(meta, sizeof meta, tr(S_GD_CARDS_COUNT), sel->card_count);
    grid_print_n(g, rx, ry++, meta, rw, guide_ink(PAL_NOTE));

    bool has_tour = false;
    bool has_sb = false;
    bool has_wb = false;
    for (int k = 0; k < sel->card_count; k++) {
        if (sel->cards[k].launches_tour) has_tour = true;
        if (sel->cards[k].launches_sandbox) has_sb = true;
        if (sel->cards[k].has_whiteboard) has_wb = true;
    }
    if (has_sb) {
        grid_print_n(g, rx, ry++, tr(S_GD_HAS_SANDBOX), rw, guide_ink(PAL_AMBER));
    } else if (has_tour) {
        grid_print_n(g, rx, ry++, tr(S_GD_HAS_LIVE), rw, guide_ink(PAL_AMBER));
    } else if (has_wb) {
        grid_print_n(g, rx, ry++, tr(S_GD_HAS_WHITEBOARD), rw, guide_ink(PAL_SIGNAL));
    }
    return ry;
}

/* Where S leads, at the bottom of the preview. */
static void draw_plan(App *app, int rx, int ry, int rw)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    GuideStartPlan plan = guide_current_plan(app);
    char phead[140];
    snprintf(phead, sizeof phead,
             lang == LANG_EN ? "[S] Suggested start: %s" : "[S] Por onde começar: %s",
             plan.where[lang]);
    int plan_y = g->rows - 6;
    if (plan_y > ry + 1) {
        grid_hline(g, rx, plan_y++, rw, 0x2500, guide_ink(PAL_DIM));
        grid_print_n(g, rx, plan_y++, phead, rw, guide_ink(PAL_SIGNAL));
        grid_print_wrapped(g, rx, plan_y, rw, 2, plan.rationale[lang], guide_ink(PAL_DIM));
    } else if (g->rows - 4 >= ry) {
        /* a newcomer's longer welcome leaves no room for the reason,
         * but where S leads has to be on the screen */
        grid_print_n(g, rx, g->rows - 4, phead, rw, guide_ink(PAL_SIGNAL));
    }
}

void guide_hub_draw(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
    guide_draw_top_bar(app, tr(S_GD_TITLE));

    const SplitRow columns = guide_columns(g);
    const int left_w = columns.size[0], right_x = columns.at[1], right_w = columns.size[1];
    int win_h = g->rows - 2;

    draw_module_list(g, &rec, left_w, win_h, lang);

    /* Right pane: profile header + selected module preview */
    const GuideModule *sel = guide_module(guide_state.mod);
    grid_window(g, right_x, 1, right_w, win_h, tr(S_GD_HUB_PREVIEW), BOX_SINGLE, guide_ink(PAL_PHOSPHOR));
    int rx = right_x + 2;
    int rw = right_w - 4;
    int ry = 3;

    ry = draw_profile(app, &rec, rx, ry, rw);
    if (sel != NULL) {
        const bool recommended = (rec.recommended & (1u << guide_state.mod)) != 0;
        ry = draw_module_preview(g, sel, recommended, rx, ry, rw, lang);
        draw_plan(app, rx, ry, rw);
    }

    split_show(g, &columns, 1, g->rows - 2);
    guide_draw_bottom_bar(g, tr(S_GD_HUB_HELP));
}
