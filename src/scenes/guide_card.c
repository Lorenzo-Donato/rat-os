/* The Academy: one guide, card by card. */
#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "scenes/editor_view.h"
#include "scenes/game.h"
#include "scenes/guide_parts.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "term/utf8.h"

SplitDrag guide_split;

static void card_go(App *app, int next_card)
{
    const GuideModule *m = guide_module(guide_state.mod);
    if (m == NULL) return;
    if (next_card < 0) next_card = 0;
    if (next_card >= m->card_count) next_card = m->card_count - 1;
    if (next_card != guide_state.card) {
        guide_state.card = next_card;
        guide_state.diag_frame = 0;
        guide_state.diag_timer = 0.0;
        guide_state.quiz_pick = -1;
        guide_state.quiz_solved = false;
        beeper_play(&app->beeper, BEEP_KEY);
    }
}

void guide_card_input(App *app)
{
    const GuideModule *m = guide_module(guide_state.mod);
    if (m == NULL) {
        guide_state.view = GD_HUB;
        return;
    }
    const GuideCard *c = &m->cards[guide_state.card];

    if (IsKeyPressed(KEY_ESCAPE)) {
        guide_state.view = GD_HUB;
        beeper_play(&app->beeper, BEEP_KEY);
        key_discard_text();
        return;
    }
    if (key_hit(KEY_LEFT) || key_hit(KEY_PAGE_UP)) {
        card_go(app, guide_state.card - 1);
    } else if (key_hit(KEY_RIGHT) || key_hit(KEY_PAGE_DOWN)) {
        card_go(app, guide_state.card + 1);
    }

    if (c->has_whiteboard && (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_TAB))) {
        int fc = diagram_frame_count(c->whiteboard);
        if (fc > 0) {
            guide_state.diag_frame = (guide_state.diag_frame + 1) % fc;
            guide_state.diag_timer = 0.0;
            beeper_play(&app->beeper, BEEP_KEY);
        }
    }

    if (c->quiz.has_quiz) {
        int ch;
        while ((ch = key_char()) != 0) {
            if (ch >= '1' && ch <= '3') {
                guide_state.quiz_pick = ch - '1';
                guide_state.quiz_solved = (guide_state.quiz_pick == c->quiz.correct);
                beeper_play(&app->beeper, guide_state.quiz_solved ? BEEP_TICK : BEEP_KEY);
            }
        }
    }

    if (key_enter()) {
        if (c->launches_sandbox) {
            beeper_play(&app->beeper, BEEP_TICK);
            guide_sandbox_reset();
            guide_state.view = GD_SANDBOX;
        } else if (c->launches_tour) {
            beeper_play(&app->beeper, BEEP_TICK);
            if (c->tour == TRACK_CLASSIC) {
                tour_begin(app, 0);
            } else {
                tour_begin_track(app, c->tour);
            }
        } else if (guide_state.card + 1 < m->card_count) {
            card_go(app, guide_state.card + 1);
        } else {
            guide_state.view = GD_HUB;
            beeper_play(&app->beeper, BEEP_TICK);
        }
    }
    key_discard_text();
}

static int draw_multiline_block(Grid *g, int x, int y, int max_w, const char *text, Style st)
{
    int lines = 0;
    for (const char *p = text; *p != 0;) {
        size_t len = strcspn(p, "\n");
        char row[256];
        snprintf(row, sizeof row, "%.*s", (int)len, p);
        grid_print_n(g, x, y + lines, row, max_w, st);
        lines++;
        p += len + (p[len] == '\n');
    }
    return lines;
}

void guide_card_draw(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    const GuideModule *m = guide_module(guide_state.mod);
    if (m == NULL) return;
    const GuideCard *c = &m->cards[guide_state.card];

    guide_draw_top_bar(app, m->title[lang]);
    int win_h = g->rows - 2;
    grid_window(g, 0, 1, g->cols, win_h, m->title[lang], BOX_DOUBLE, guide_ink(PAL_PHOSPHOR));

    int x = 3;
    int w = g->cols - 6;
    int y = 3;

    /* R-07 + Heading + Progress dots */
    guide_draw_r07(g, x, y, app, guide_state.quiz_solved);
    grid_print_n(g, x + 8, y, c->heading[lang], w - 26, guide_ink(PAL_SIGNAL));

    /* Progress dots on right */
    char prog[48];
    snprintf(prog, sizeof prog, tr(S_GD_CARD_PROGRESS), guide_state.card + 1, m->card_count);
    int pw = (int)utf8_length(prog);
    grid_print(g, g->cols - pw - 3, y, prog, guide_ink(PAL_AMBER));
    int dot_x = g->cols - pw - 3 - m->card_count * 2 - 1;
    for (int i = 0; i < m->card_count; i++) {
        grid_put(g, dot_x + i * 2, y, i == guide_state.card ? 0x25CF /* ● */ : 0x25CB /* ○ */,
                 guide_ink(i == guide_state.card ? PAL_SIGNAL : PAL_DIM));
    }

    grid_hline(g, x + 8, y + 1, w - 8, 0x2500, guide_ink(PAL_DIM));
    y += 4;

    /* Live Rat Whiteboard OR static diagram block */
    if (c->has_whiteboard) {
        int wb_h = c->quiz.has_quiz ? 9 : 10;
        if (y + wb_h >= g->rows - 6) wb_h = 8;
        diagram_draw_full(g, x, y, w, wb_h, c->whiteboard, guide_state.diag_frame, lang);
        y += wb_h + 1;
    } else if (c->diagram[lang] != NULL && c->diagram[lang][0] != 0) {
        y += draw_multiline_block(g, x, y, w, c->diagram[lang], guide_ink(PAL_AMBER)) + 1;
    }

    /* Main narrative body */
    y += grid_print_wrapped(g, x, y, w, 7, c->body[lang], guide_ink(PAL_PHOSPHOR)) + 1;

    /* Optional interactive mini-quiz */
    if (c->quiz.has_quiz && y + 4 < win_h) {
        grid_print_n(g, x, y++, tr(S_GD_QUIZ_HDR), w, guide_ink(PAL_NOTE));
        grid_print_n(g, x, y++, c->quiz.question[lang], w, guide_ink(PAL_SIGNAL));
        int col = x;
        for (int i = 0; i < GUIDE_QUIZ_CHOICES; i++) {
            bool picked = (guide_state.quiz_pick == i);
            bool right = (i == c->quiz.correct);
            Style cst = picked ? style_of(PAL_BG, right ? PAL_SIGNAL : PAL_AMBER, ATTR_NONE)
                               : guide_ink(PAL_PHOSPHOR);
            char chip[80];
            snprintf(chip, sizeof chip, " %s ", c->quiz.choices[i][lang]);
            int cw = (int)utf8_length(chip);
            if (col + cw > g->cols - 3) {
                col = x;
                y++;
            }
            grid_print_n(g, col, y, chip, g->cols - 3 - col, cst);
            col += cw + 2;
        }
        y += 2;
        if (guide_state.quiz_pick >= 0 && y < win_h - 1) {
            const char *reply = guide_state.quiz_solved ? c->quiz.ok_reply[lang] : c->quiz.wrong_reply[lang];
            grid_print_wrapped(g, x, y, w, 2, reply, guide_ink(guide_state.quiz_solved ? PAL_SIGNAL : PAL_AMBER));
        }
    }

    /* Bottom CTA row inside card window */
    int cta_y = g->rows - 3;
    if (c->launches_tour || c->launches_sandbox) {
        Style cta = style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
        grid_hline(g, x, cta_y, w, ' ', cta);
        char line[160];
        snprintf(line, sizeof line, " \xe2\x96\xb8 %s", c->tour_cta[lang]);
        grid_print_n(g, x, cta_y, line, w, cta);
    } else {
        const char *next = guide_state.card + 1 < m->card_count ? tr(S_GD_NEXT_CARD) : tr(S_GD_DONE_MOD);
        grid_print(g, x, cta_y, "\xe2\x96\xb8 ", guide_ink(PAL_AMBER));
        grid_print_n(g, x + 2, cta_y, next, w - 2, guide_ink(PAL_AMBER));
    }

    guide_draw_bottom_bar(g, tr(S_GD_CARD_HELP));
}
