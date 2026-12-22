#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "core/story.h"
#include "scenes/scenes.h"

/* Story Mode Hub ("Crônicas do Setor 7"): linear, pedagogically balanced
 * battle campaign progressing from basic commands up to full BFS and
 * complete colony strategy. */

static char story_notice[160];

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

void story_enter(App *app)
{
    (void)app;
    story_notice[0] = 0;
    StoryProgress *p = story_progress();
    if (p->selected < 0 || p->selected >= story_count()) {
        p->selected = p->unlocked;
    }
}

void story_update(App *app, double dt)
{
    (void)dt;
    StoryProgress *p = story_progress();
    int count = story_count();
    if (IsKeyPressed(KEY_ESCAPE)) {
        app->next_scene = SCENE_DESK;
        return;
    }
    if (key_hit(KEY_UP) && p->selected > 0) {
        p->selected--;
        story_notice[0] = 0;
        beeper_play(&app->beeper, BEEP_KEY);
        tutorial_event(&app->tutorial, TE_STORY_SELECT);
    } else if (key_hit(KEY_DOWN) && p->selected + 1 < count) {
        p->selected++;
        story_notice[0] = 0;
        beeper_play(&app->beeper, BEEP_KEY);
        tutorial_event(&app->tutorial, TE_STORY_SELECT);
    } else if (IsKeyPressed(KEY_G) && !key_ctrl()) {
        beeper_play(&app->beeper, BEEP_TICK);
        guide_open(app, GUIDE_MOD_STORY, false);
    } else if (IsKeyPressed(KEY_U) && !key_ctrl()) {
        p->unlocked = count - 1;
        story_save();
        snprintf(story_notice, sizeof story_notice, "%s", tr(S_ST_UNLOCKED_ALL));
        beeper_play(&app->beeper, BEEP_TICK);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        if (!story_is_unlocked(p, p->selected)) {
            snprintf(story_notice, sizeof story_notice, "%s", tr(S_ST_LOCKED));
            beeper_play(&app->beeper, BEEP_FAULT);
        } else {
            story_save();
            beeper_play(&app->beeper, BEEP_TICK);
            arena_open_story(app, p->selected);
        }
    }
    key_discard_text();
}

void story_draw(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    const StoryProgress *p = story_progress();
    int count = story_count();
    grid_clear(g, ink(PAL_PHOSPHOR));

    /* Top bar */
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    grid_print(g, 1, 0, tr(S_ST_TITLE), bar);
    char prog[64];
    snprintf(prog, sizeof prog, tr(S_ST_PROGRESS), p->cleared, count);
    grid_print(g, g->cols - (int)strlen(prog) - 2, 0, prog, bar_dim);

    int left_w = g->cols >= 100 ? 48 : g->cols / 2;
    int right_x = left_w + 1;
    int right_w = g->cols - right_x;
    int win_h = g->rows - 3;

    /* Left: linear chapter list */
    grid_window(g, 0, 1, left_w, win_h, tr(S_ST_TITLE), BOX_SINGLE, ink(PAL_PHOSPHOR));
    int act = 0;
    int y = 3;
    for (int i = 0; i < count && y < win_h; i++) {
        const StoryChapter *c = story_at(i);
        if (c->act != act) {
            act = c->act;
            char act_hdr[48];
            snprintf(act_hdr, sizeof act_hdr, lang == LANG_EN ? "-- ACT %d --" : "-- ATO %d --", act);
            grid_print(g, 2, y++, act_hdr, ink(PAL_DIM));
        }
        bool done = story_is_cleared(p, i);
        bool open = story_is_unlocked(p, i);
        bool sel = (i == p->selected);
        const char *mark = done ? "\xe2\x99\xa6" /* ♦ */
                         : open ? "\xe2\x96\xb8" /* ▸ */
                                : "\xc2\xb7";    /* · */
        Style st = sel ? style_of(PAL_BG, open ? PAL_SIGNAL : PAL_AMBER, ATTR_NONE)
                 : done ? ink(PAL_SIGNAL)
                 : open ? ink(PAL_PHOSPHOR)
                        : ink(PAL_DIM);
        grid_hline(g, 2, y, left_w - 4, ' ', st);
        char line[128];
        snprintf(line, sizeof line, " %s %s", mark, c->title[lang]);
        grid_print_n(g, 2, y, line, left_w - 20, st);
        grid_print_n(g, left_w - 17, y, c->concept[lang], 15, sel ? st : ink(open ? PAL_AMBER : PAL_DIM));
        y++;
    }

    /* Right: selected chapter briefing, objective, commands & record */
    const StoryChapter *sel = story_at(p->selected);
    grid_window(g, right_x, 1, right_w, win_h, sel->title[lang], BOX_SINGLE, ink(PAL_PHOSPHOR));
    int rx = right_x + 2;
    int rw = right_w - 4;
    int ry = 3;

    grid_print(g, rx, ry++, tr(S_ST_BRIEFING), ink(PAL_AMBER));
    ry += grid_print_wrapped(g, rx, ry, rw, 5, sel->briefing[lang], ink(PAL_SIGNAL)) + 1;

    grid_print(g, rx, ry++, tr(S_ST_OBJECTIVE), ink(PAL_AMBER));
    ry += grid_print_wrapped(g, rx, ry, rw, 3, sel->objective[lang], ink(PAL_PHOSPHOR)) + 1;

    grid_print(g, rx, ry++, tr(S_ST_COMMANDS), ink(PAL_AMBER));
    ry += grid_print_wrapped(g, rx, ry, rw, 3, sel->commands[lang], ink(PAL_NOTE)) + 1;

    if (story_is_cleared(p, p->selected)) {
        const StoryRecord *rec = &p->rec[p->selected];
        char rbuf[128];
        if (sel->is_battle) {
            snprintf(rbuf, sizeof rbuf, tr(S_ST_RECORD_BATTLE), rec->wins, rec->best_lead);
        } else {
            snprintf(rbuf, sizeof rbuf, tr(S_ST_RECORD), rec->wins, rec->best_turns);
        }
        ry += grid_print_wrapped(g, rx, ry, rw, 2, rbuf, ink(PAL_SIGNAL)) + 1;
    }

    if (ry + 3 < win_h) {
        grid_print(g, rx, ry++, tr(S_ST_HINT), ink(PAL_DIM));
        grid_print_wrapped(g, rx, ry, rw, 4, sel->hint[lang], ink(PAL_DIM));
    }

    /* Status & help bar */
    if (story_notice[0] != 0) {
        grid_print_n(g, 1, g->rows - 2, story_notice, g->cols - 2, ink(PAL_AMBER));
    }
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar_dim);
    grid_print_n(g, 1, g->rows - 1, tr(S_ST_HELP), g->cols - 2, bar_dim);
}
