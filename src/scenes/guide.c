#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/catalog.h"
#include "core/difficulty.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "core/progress.h"
#include "core/saves.h"
#include "core/story.h"
#include "core/trail.h"
#include "scenes/editor_view.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "term/utf8.h"
#include "vm/vm.h"

/* R-07's Interactive Academy: familiarity check-in, tailored module hub,
 * illustrated interactive lessons with mini-challenges, a hands-on Text Editor
 * Sandbox (real EditorView + RatVM), and 1-key launchers for live tours. */

typedef enum { GD_CHECKIN, GD_HUB, GD_CARD, GD_SANDBOX } GuideView;

#define SANDBOX_STEPS 5

typedef struct {
    EditorView ed;
    bool done[SANDBOX_STEPS];
    int start_lines;
    bool ran;
    bool run_ok;
    bool saw_error;
    char feedback[256];
    char output[256];
} EditorSandbox;

typedef struct {
    GuideView view;
    SceneId return_scene;
    int checkin_step;      /* 0: terminal, 1: editor, 2: programming, 3: tailored result */
    int checkin_choice;    /* 0..2 */
    int mod;               /* selected module 0..GUIDE_MODULES-1 */
    int mod_top;           /* first visible module in left list */
    int card;              /* active card within module */
    int diag_frame;        /* current animation frame of Rat Whiteboard */
    double diag_timer;     /* auto-advance timer (paused in reduce_motion) */
    int quiz_pick;         /* -1 if unanswered, else 0..2 */
    bool quiz_solved;
    unsigned visited_mask; /* modules opened this session */
} GuideState;

static GuideState gs = {.return_scene = SCENE_DESK, .quiz_pick = -1};
static EditorSandbox sb;
static SplitDrag guide_split;
static SplitDrag sandbox_split;

static const char *const sandbox_starter[LANG_COUNT] = {
    "// 1. Escreva seu nome aqui: \n"
    "// 2. Apague a palavra BUG desta linha!\n"
    "#include <stdio.h>\n"
    "\n"
    "int main(void) {\n"
    "    int ratos = 4\n"
    "    printf(\"Editor dominado! Ratos: %d\\n\", ratos);\n"
    "    return 0;\n"
    "}\n",
    "// 1. Write your name here: \n"
    "// 2. Delete the word BUG from this line!\n"
    "#include <stdio.h>\n"
    "\n"
    "int main(void) {\n"
    "    int rats = 4\n"
    "    printf(\"Editor mastered! Rats: %d\\n\", rats);\n"
    "    return 0;\n"
    "}\n",
};

static void sandbox_reset(void)
{
    Lang lang = i18n_lang();
    if (!sb.ed.ready) {
        editor_view_init(&sb.ed, NULL, 0);
    }
    buffer_set_text(&sb.ed.buf, sandbox_starter[lang]);
    buffer_move_to(&sb.ed.buf, (TextPos){0, buffer_line_length(&sb.ed.buf, 0)}, false);
    sb.ed.top = 0;
    sb.ed.error = 0;
    sb.ed.mark = 0;
    sb.start_lines = buffer_line_count(&sb.ed.buf);
    memset(sb.done, 0, sizeof sb.done);
    sb.ran = false;
    sb.run_ok = false;
    sb.saw_error = false;
    snprintf(sb.feedback, sizeof sb.feedback, "%s",
             lang == LANG_EN
                 ? "Relax! Nothing here breaks your save. Start typing on line 1 or try erasing BUG on line 2!"
                 : "Relaxe! Nada aqui estraga seu save. Comece digitando na linha 1 ou apagando BUG na linha 2!");
    sb.output[0] = 0;
}

static int sandbox_done_count(void)
{
    int n = 0;
    for (int i = 0; i < SANDBOX_STEPS; i++) n += sb.done[i];
    return n;
}

static int guide_left_w(const Grid *g)
{
    int def_w = g->cols >= 100 ? 48 : g->cols / 2;
    int max_w = g->cols - 34;
    if (max_w < 30) max_w = 30;
    return split_resolve(&guide_split, def_w, 30, max_w);
}

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

static void draw_r07(Grid *g, int x, int y, const App *app, bool excited)
{
    Style fur = ink(PAL_PHOSPHOR);
    bool still = app->settings.reduce_motion;
    bool blink = !still && (int)(app->time * 4.0) % 14 == 0;
    bool cheer = excited && !still && (int)(app->time * 6.0) % 2 == 0;
    grid_print(g, x, y, "(\\_/)", fur);
    grid_print(g, x, y + 1, blink ? "(-.-)" : cheer ? "(^o^)" : "(o.o)", ink(excited ? PAL_SIGNAL : PAL_PHOSPHOR));
    grid_print(g, x, y + 2, " >v<~", fur);
}

void guide_open(App *app, int module_index, bool force_checkin)
{
    if (app->scene != SCENE_GUIDE) {
        gs.return_scene = app->scene;
    }
    gs.quiz_pick = -1;
    gs.quiz_solved = false;
    if (force_checkin || (module_index < 0 && !app->settings.onboarded)) {
        gs.view = GD_CHECKIN;
        gs.checkin_step = 0;
        gs.checkin_choice = app->settings.term_level;
    } else if (module_index >= 0 && module_index < guide_module_count()) {
        gs.view = GD_CARD;
        gs.mod = module_index;
        gs.card = 0;
        gs.visited_mask |= (1u << module_index);
    } else {
        GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
        gs.view = GD_HUB;
        gs.mod = rec.start_module;
        gs.mod_top = 0;
        gs.card = 0;
    }
    app->next_scene = SCENE_GUIDE;
}

void guide_enter(App *app)
{
    if (gs.return_scene == SCENE_GUIDE || gs.return_scene == SCENE_BOOT) {
        gs.return_scene = saves_current() >= 0 ? SCENE_DESK : SCENE_TITLE;
    }
    if (gs.view == GD_CHECKIN && gs.checkin_step == 0) {
        gs.checkin_choice = app->settings.term_level;
    }
}

/* --- input ---------------------------------------------------------------------- */

static void checkin_commit(App *app, int choice)
{
    beeper_play(&app->beeper, BEEP_TICK);
    if (gs.checkin_step == 0) {
        app->settings.term_level = choice;
        gs.checkin_step = 1;
        gs.checkin_choice = app->settings.editor_level;
    } else if (gs.checkin_step == 1) {
        app->settings.editor_level = choice;
        gs.checkin_step = 2;
        gs.checkin_choice = app->settings.code_level;
    } else if (gs.checkin_step == 2) {
        app->settings.code_level = choice;
        app->settings.onboarded = true;
        gs.checkin_step = 3;
    } else {
        GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
        gs.mod = rec.start_module;
        gs.mod_top = 0;
        gs.view = GD_HUB;
    }
}

static void checkin_input(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        app->settings.onboarded = true;
        GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
        gs.mod = rec.start_module;
        gs.mod_top = 0;
        gs.view = GD_HUB;
        beeper_play(&app->beeper, BEEP_KEY);
        key_discard_text();
        return;
    }
    if (gs.checkin_step < GUIDE_CHECKIN_QUESTIONS) {
        if (key_hit(KEY_UP)) {
            gs.checkin_choice = (gs.checkin_choice + 2) % 3;
            beeper_play(&app->beeper, BEEP_KEY);
        } else if (key_hit(KEY_DOWN)) {
            gs.checkin_choice = (gs.checkin_choice + 1) % 3;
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
            checkin_commit(app, gs.checkin_choice);
        }
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        checkin_commit(app, 0);
    }
    key_discard_text();
}

static GuideStartPlan current_plan(const App *app)
{
    return guide_start_plan(app->settings.term_level, app->settings.editor_level, app->settings.code_level,
                            level_now(), trail_done_count(progress()), story_progress()->cleared,
                            catalog_solved_count(catalog_progress(), -1));
}

static void launch_plan(App *app)
{
    GuideStartPlan p = current_plan(app);
    beeper_play(&app->beeper, BEEP_TICK);
    switch (p.route) {
    case GUIDE_ROUTE_TUTORIAL:
        gs.mod = p.tutorial_module;
        gs.view = GD_CARD;
        gs.card = 0;
        gs.diag_frame = 0;
        gs.diag_timer = 0.0;
        gs.quiz_pick = -1;
        gs.quiz_solved = false;
        gs.visited_mask |= (1u << gs.mod);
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

static void hub_input(App *app)
{
    int count = guide_module_count();
    if (IsKeyPressed(KEY_ESCAPE)) {
        beeper_play(&app->beeper, BEEP_KEY);
        app->next_scene = gs.return_scene;
        key_discard_text();
        return;
    }
    if (key_hit(KEY_UP)) {
        gs.mod = (gs.mod + count - 1) % count;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (key_hit(KEY_DOWN)) {
        gs.mod = (gs.mod + 1) % count;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (IsKeyPressed(KEY_S) && !key_ctrl()) {
        launch_plan(app);
    } else if (IsKeyPressed(KEY_P) && !key_ctrl()) {
        gs.view = GD_CHECKIN;
        gs.checkin_step = 0;
        gs.checkin_choice = app->settings.term_level;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        gs.view = GD_CARD;
        gs.card = 0;
        gs.diag_frame = 0;
        gs.diag_timer = 0.0;
        gs.quiz_pick = -1;
        gs.quiz_solved = false;
        gs.visited_mask |= (1u << gs.mod);
        beeper_play(&app->beeper, BEEP_TICK);
    }
    key_discard_text();
}

static void card_go(App *app, int next_card)
{
    const GuideModule *m = guide_module(gs.mod);
    if (m == NULL) return;
    if (next_card < 0) next_card = 0;
    if (next_card >= m->card_count) next_card = m->card_count - 1;
    if (next_card != gs.card) {
        gs.card = next_card;
        gs.diag_frame = 0;
        gs.diag_timer = 0.0;
        gs.quiz_pick = -1;
        gs.quiz_solved = false;
        beeper_play(&app->beeper, BEEP_KEY);
    }
}

static void card_input(App *app)
{
    const GuideModule *m = guide_module(gs.mod);
    if (m == NULL) {
        gs.view = GD_HUB;
        return;
    }
    const GuideCard *c = &m->cards[gs.card];

    if (IsKeyPressed(KEY_ESCAPE)) {
        gs.view = GD_HUB;
        beeper_play(&app->beeper, BEEP_KEY);
        key_discard_text();
        return;
    }
    if (key_hit(KEY_LEFT) || key_hit(KEY_PAGE_UP)) {
        card_go(app, gs.card - 1);
    } else if (key_hit(KEY_RIGHT) || key_hit(KEY_PAGE_DOWN)) {
        card_go(app, gs.card + 1);
    }

    if (c->has_whiteboard && (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_TAB))) {
        int fc = diagram_frame_count(c->whiteboard);
        if (fc > 0) {
            gs.diag_frame = (gs.diag_frame + 1) % fc;
            gs.diag_timer = 0.0;
            beeper_play(&app->beeper, BEEP_KEY);
        }
    }

    if (c->quiz.has_quiz) {
        int ch;
        while ((ch = key_char()) != 0) {
            if (ch >= '1' && ch <= '3') {
                gs.quiz_pick = ch - '1';
                gs.quiz_solved = (gs.quiz_pick == c->quiz.correct);
                beeper_play(&app->beeper, gs.quiz_solved ? BEEP_TICK : BEEP_KEY);
            }
        }
    }

    if (key_enter()) {
        if (c->launches_sandbox) {
            beeper_play(&app->beeper, BEEP_TICK);
            sandbox_reset();
            gs.view = GD_SANDBOX;
        } else if (c->launches_tour) {
            beeper_play(&app->beeper, BEEP_TICK);
            if (c->tour == TRACK_CLASSIC) {
                tour_begin(app, 0);
            } else {
                tour_begin_track(app, c->tour);
            }
        } else if (gs.card + 1 < m->card_count) {
            card_go(app, gs.card + 1);
        } else {
            gs.view = GD_HUB;
            beeper_play(&app->beeper, BEEP_TICK);
        }
    }
    key_discard_text();
}

static int sandbox_left_w(const Grid *g)
{
    int def_w = g->cols >= 100 ? (g->cols * 54) / 100 : g->cols / 2;
    int max_w = g->cols - 34;
    if (max_w < 34) max_w = 34;
    return split_resolve(&sandbox_split, def_w, 34, max_w);
}

static void sandbox_run(App *app)
{
    Lang lang = i18n_lang();
    char src[8192];
    buffer_get_text(&sb.ed.buf, src, sizeof src);
    VmResult res;
    vm_run(src, &res);
    sb.ran = true;
    sb.run_ok = res.ok;
    if (!res.ok) {
        sb.ed.error = res.diag.line;
        sb.saw_error = true;
        vm_format_diag(&res.diag, lang == LANG_EN ? "practice.c" : "treino.c", sb.output, sizeof sb.output);
        snprintf(sb.feedback, sizeof sb.feedback, "%s",
                 lang == LANG_EN
                     ? "Awesome! You just met a real syntax error safely! Look at the ✗ line — add ';' after 4 and press F5 again!"
                     : "Oba! Você acabou de ver um erro de sintaxe sem susto! Veja a linha com ✗ — coloque ';' após o 4 e aperte F5!");
        beeper_play(&app->beeper, BEEP_KEY);
    } else {
        sb.ed.error = 0;
        sb.done[4] = true;
        snprintf(sb.output, sizeof sb.output, "%.255s",
                 res.output[0] != 0 ? res.output : (lang == LANG_EN ? "(ran cleanly!)" : "(rodou limpinho!)"));
        snprintf(sb.feedback, sizeof sb.feedback, "%s",
                 lang == LANG_EN
                     ? "SQUEAK! Compiled and ran cleanly! The editor is officially your friend — keep tinkering or Esc when ready!"
                     : "SQUEAK! Compilou e rodou perfeitamente! O editor já é seu amigo — continue brincando ou aperte Esc quando quiser!");
        beeper_play(&app->beeper, BEEP_SEAL);
    }
}

static void sandbox_input(App *app)
{
    Lang lang = i18n_lang();
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (!editor_view_escape(&sb.ed)) {
            gs.view = GD_CARD;
            beeper_play(&app->beeper, BEEP_KEY);
        }
        key_discard_text();
        return;
    }
    if (key_run()) {
        sandbox_run(app);
        key_discard_text();
        return;
    }
    if (key_ctrl() && IsKeyPressed(KEY_R)) {
        sandbox_reset();
        beeper_play(&app->beeper, BEEP_KEY);
        key_discard_text();
        return;
    }

    int redo_before = sb.ed.buf.redo.count;
    int lines_before = buffer_line_count(&sb.ed.buf);
    bool formatted = key_alt() && key_shift() && IsKeyPressed(KEY_F);
    bool commented = key_ctrl() && IsKeyPressed(KEY_SLASH);
    int did = editor_view_input(&sb.ed, app);

    if (did != 0) {
        sb.ed.error = 0;
        char src[8192];
        buffer_get_text(&sb.ed.buf, src, sizeof src);
        if (!sb.done[0]) {
            sb.done[0] = true;
            snprintf(sb.feedback, sizeof sb.feedback, "%s",
                     lang == LANG_EN
                         ? "Nice! Typing feels easy, right? Now move down to line 2 and erase the word BUG!"
                         : "Boa! Digitar é super leve, né? Agora desça para a linha 2 e apague a palavra BUG!");
            beeper_play(&app->beeper, BEEP_TICK);
        }
        if (!sb.done[1] && strstr(src, "BUG") == NULL) {
            sb.done[1] = true;
            snprintf(sb.feedback, sizeof sb.feedback, "%s",
                     lang == LANG_EN
                         ? "BUG squashed! Now test your safety net: press Ctrl+Z to watch something you erased magically come back!"
                         : "BUG eliminado! Agora teste sua rede de segurança: aperte Ctrl+Z e veja o texto voltar como mágica!");
            beeper_play(&app->beeper, BEEP_TICK);
        }
        if (!sb.done[2] && sb.ed.buf.redo.count > redo_before) {
            sb.done[2] = true;
            snprintf(sb.feedback, sizeof sb.feedback, "%s",
                     lang == LANG_EN
                         ? "Ctrl+Z worked! You can NEVER ruin a file here. Try Enter for a new line or Alt+Shift+F to tidy spacing!"
                         : "Ctrl+Z funcionou! Você NUNCA estraga um arquivo aqui. Teste Enter (nova linha) ou Alt+Shift+F (organizar)!");
            beeper_play(&app->beeper, BEEP_TICK);
        }
        if (!sb.done[3] && (buffer_line_count(&sb.ed.buf) > lines_before || buffer_line_count(&sb.ed.buf) > sb.start_lines || formatted || commented)) {
            sb.done[3] = true;
            snprintf(sb.feedback, sizeof sb.feedback, "%s",
                     lang == LANG_EN
                         ? "Look how smoothly the editor helps! Last step: press F5 (break it on purpose first, then add ';' after 4)!"
                         : "Viu como o editor ajuda? Último passo: aperte F5 (veja o erro de perto primeiro, depois coloque ';' após o 4)!");
            beeper_play(&app->beeper, BEEP_TICK);
        }
    }
    int lw = sandbox_left_w(&app->grid);
    int ed_rows = app->grid.rows - 4;
    int ed_cols = lw - EDITOR_GUTTER - 3;
    if (ed_rows > 1 && ed_cols > 8) {
        editor_view_follow(&sb.ed, ed_rows, ed_cols);
    }
}

void guide_update(App *app, double dt)
{
    if (gs.view == GD_CHECKIN) {
        checkin_input(app);
    } else if (gs.view == GD_HUB) {
        const Grid *g = &app->grid;
        int lw = guide_left_w(g);
        int max_w = g->cols - 34;
        if (split_v_update(&guide_split, &app->pointer, g->cols, lw,
                           1, g->rows - 2, 30, max_w < 30 ? 30 : max_w, false)) {
            return;
        }
        hub_input(app);
    } else if (gs.view == GD_SANDBOX) {
        const Grid *g = &app->grid;
        int lw = sandbox_left_w(g);
        int max_w = g->cols - 34;
        if (split_v_update(&sandbox_split, &app->pointer, g->cols, lw,
                           1, g->rows - 2, 34, max_w < 34 ? 34 : max_w, false)) {
            return;
        }
        sandbox_input(app);
    } else {
        const GuideModule *m = guide_module(gs.mod);
        if (m != NULL && gs.card >= 0 && gs.card < m->card_count &&
            m->cards[gs.card].has_whiteboard && !app->settings.reduce_motion) {
            gs.diag_timer += dt;
            if (gs.diag_timer >= 3.5) {
                gs.diag_timer = 0.0;
                int fc = diagram_frame_count(m->cards[gs.card].whiteboard);
                if (fc > 0) gs.diag_frame = (gs.diag_frame + 1) % fc;
            }
        }
        card_input(app);
    }
}

/* --- drawing -------------------------------------------------------------------- */

static void draw_top_bar(App *app, const char *title)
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

static void draw_bottom_bar(Grid *g, const char *help)
{
    Style bar = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar);
    grid_print_n(g, 1, g->rows - 1, help, g->cols - 2, bar);
}

static void draw_checkin(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    draw_top_bar(app, tr(S_GD_CHECKIN_TITLE));

    int box_w = g->cols >= 100 ? 86 : g->cols - 4;
    int box_h = g->rows - 5;
    int bx = (g->cols - box_w) / 2;
    int by = 2;
    grid_window(g, bx, by, box_w, box_h, tr(S_GD_CHECKIN_TITLE), BOX_DOUBLE, ink(PAL_AMBER));

    draw_r07(g, bx + 3, by + 2, app, gs.checkin_step == GUIDE_CHECKIN_QUESTIONS);
    int tx = bx + 11;
    int tw = box_w - 14;

    if (gs.checkin_step < GUIDE_CHECKIN_QUESTIONS) {
        int y = by + 2;
        y += grid_print_wrapped(g, tx, y, tw, 3, tr(S_GD_CHECKIN_INTRO), ink(PAL_SIGNAL)) + 2;
        grid_hline(g, bx + 2, y++, box_w - 4, 0x2500, ink(PAL_DIM));
        y++;
        const char *q = guide_checkin_question(gs.checkin_step, lang);
        y += grid_print_wrapped(g, bx + 4, y, box_w - 8, 2, q, ink(PAL_AMBER)) + 2;

        for (int i = 0; i < 3; i++) {
            bool sel = (i == gs.checkin_choice);
            Style st = sel ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : ink(PAL_PHOSPHOR);
            grid_hline(g, bx + 4, y, box_w - 8, ' ', st);
            char row[160];
            snprintf(row, sizeof row, " %s [%d] %s",
                     sel ? "\xe2\x96\xb8" : " ", i + 1,
                     guide_checkin_choice(gs.checkin_step, i, lang));
            grid_print_n(g, bx + 4, y, row, box_w - 8, st);
            y += 2;
        }
    } else {
        GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
        int y = by + 2;
        grid_print(g, tx, y++, tr(S_GD_RESULT_TITLE), ink(PAL_AMBER));
        char prof[160];
        snprintf(prof, sizeof prof, tr(S_GD_PROFILE_FMT), rec.badge[lang],
                 guide_level_short(0, app->settings.term_level, lang),
                 guide_level_short(1, app->settings.editor_level, lang),
                 guide_level_short(2, app->settings.code_level, lang));
        grid_print_n(g, tx, y++, prof, tw, ink(PAL_SIGNAL));
        y += 2;
        grid_hline(g, bx + 2, y++, box_w - 4, 0x2500, ink(PAL_DIM));
        y++;
        y += grid_print_wrapped(g, bx + 4, y, box_w - 8, 5, rec.welcome[lang], ink(PAL_PHOSPHOR)) + 2;

        char diff[96];
        snprintf(diff, sizeof diff, tr(S_GD_SUGGEST_DIFF), level_name(rec.suggested_level));
        grid_print_n(g, bx + 4, y, diff, box_w - 8, ink(PAL_NOTE));
        y += 2;

        Style cta = style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
        grid_hline(g, bx + 4, y, box_w - 8, ' ', cta);
        char btn[140];
        snprintf(btn, sizeof btn, " \xe2\x96\xb8 %s", tr(S_GD_RESULT_CTA));
        grid_print_n(g, bx + 4, y, btn, box_w - 8, cta);
    }

    draw_bottom_bar(g, tr(S_GD_CHECKIN_HELP));
}

static void draw_hub(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    GuideRecommendation rec = guide_recommend(app->settings.term_level, app->settings.editor_level, app->settings.code_level);
    draw_top_bar(app, tr(S_GD_TITLE));

    int left_w = guide_left_w(g);
    int right_x = left_w + 1;
    int right_w = g->cols - right_x;
    int win_h = g->rows - 2;

    /* Left pane: scrollable module list */
    grid_window(g, 0, 1, left_w, win_h, tr(S_GD_HUB_LIST), BOX_SINGLE, ink(PAL_PHOSPHOR));
    int count = guide_module_count();
    int visible = (win_h - 3) / 3;
    if (visible < 1) visible = 1;
    if (gs.mod < gs.mod_top) gs.mod_top = gs.mod;
    if (gs.mod >= gs.mod_top + visible) gs.mod_top = gs.mod - visible + 1;
    if (gs.mod_top > count - visible) gs.mod_top = count - visible;
    if (gs.mod_top < 0) gs.mod_top = 0;

    int y = 3;
    for (int i = gs.mod_top; i < count && y + 2 <= win_h; i++) {
        const GuideModule *m = guide_module(i);
        bool sel = (i == gs.mod);
        bool is_rec = (rec.recommended & (1u << i)) != 0;
        bool seen = (gs.visited_mask & (1u << i)) != 0;
        const char *mark = is_rec ? "\xe2\x99\xa6" /* ♦ */
                         : seen   ? "\xe2\x97\x8f" /* ● */
                                  : "\xc2\xb7";    /* · */
        Style st = sel ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE)
                 : is_rec ? ink(PAL_AMBER)
                          : ink(PAL_PHOSPHOR);
        Style sub_st = sel ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : ink(PAL_DIM);
        grid_hline(g, 2, y, left_w - 4, ' ', st);
        char line[128];
        snprintf(line, sizeof line, " %s %d. %s", mark, i + 1, m->title[lang]);
        grid_print_n(g, 2, y, line, left_w - 4, st);
        grid_hline(g, 2, y + 1, left_w - 4, ' ', sub_st);
        char sub[128];
        snprintf(sub, sizeof sub, "     %s", m->subtitle[lang]);
        grid_print_n(g, 2, y + 1, sub, left_w - 4, sub_st);
        y += 3;
    }
    if (gs.mod_top > 0) {
        grid_print(g, left_w - 4, 2, "\xe2\x86\x91", ink(PAL_AMBER));
    }
    if (gs.mod_top + visible < count) {
        grid_print(g, left_w - 4, win_h - 1, "\xe2\x86\x93", ink(PAL_AMBER));
    }

    /* Right pane: profile header + selected module preview */
    const GuideModule *sel = guide_module(gs.mod);
    grid_window(g, right_x, 1, right_w, win_h, tr(S_GD_HUB_PREVIEW), BOX_SINGLE, ink(PAL_PHOSPHOR));
    int rx = right_x + 2;
    int rw = right_w - 4;
    int ry = 3;

    draw_r07(g, rx, ry, app, false);
    char prof[96];
    snprintf(prof, sizeof prof, "%s: %s", lang == LANG_EN ? "Profile" : "Perfil", rec.badge[lang]);
    grid_print_n(g, rx + 8, ry, prof, rw - 8, ink(PAL_AMBER));
    int wrows = grid_print_wrapped(g, rx + 8, ry + 1, rw - 8, 6, rec.welcome[lang], ink(PAL_DIM));
    ry += (wrows + 1 > 4 ? wrows + 2 : 5);

    grid_hline(g, rx, ry++, rw, 0x2500, ink(PAL_DIM));
    ry++;

    if (sel != NULL) {
        grid_print_n(g, rx, ry++, sel->title[lang], rw, ink(PAL_SIGNAL));
        if ((rec.recommended & (1u << gs.mod)) != 0) {
            grid_print_n(g, rx, ry++, tr(S_GD_RECOMMENDED), rw, ink(PAL_AMBER));
        }
        ry++;
        ry += grid_print_wrapped(g, rx, ry, rw, 6, sel->summary[lang], ink(PAL_PHOSPHOR)) + 2;

        char meta[96];
        snprintf(meta, sizeof meta, tr(S_GD_CARDS_COUNT), sel->card_count);
        grid_print_n(g, rx, ry++, meta, rw, ink(PAL_NOTE));

        bool has_tour = false;
        bool has_sb = false;
        bool has_wb = false;
        for (int k = 0; k < sel->card_count; k++) {
            if (sel->cards[k].launches_tour) has_tour = true;
            if (sel->cards[k].launches_sandbox) has_sb = true;
            if (sel->cards[k].has_whiteboard) has_wb = true;
        }
        if (has_sb) {
            grid_print_n(g, rx, ry++, tr(S_GD_HAS_SANDBOX), rw, ink(PAL_AMBER));
        } else if (has_tour) {
            grid_print_n(g, rx, ry++, tr(S_GD_HAS_LIVE), rw, ink(PAL_AMBER));
        } else if (has_wb) {
            grid_print_n(g, rx, ry++, tr(S_GD_HAS_WHITEBOARD), rw, ink(PAL_SIGNAL));
        }

        GuideStartPlan plan = current_plan(app);
        char phead[140];
        snprintf(phead, sizeof phead,
                 lang == LANG_EN ? "[S] Suggested start: %s" : "[S] Por onde começar: %s",
                 plan.where[lang]);
        int plan_y = g->rows - 6;
        if (plan_y > ry + 1) {
            grid_hline(g, rx, plan_y++, rw, 0x2500, ink(PAL_DIM));
            grid_print_n(g, rx, plan_y++, phead, rw, ink(PAL_SIGNAL));
            grid_print_wrapped(g, rx, plan_y, rw, 2, plan.rationale[lang], ink(PAL_DIM));
        } else if (g->rows - 4 >= ry) {
            /* a newcomer's longer welcome leaves no room for the reason,
             * but where S leads has to be on the screen */
            grid_print_n(g, rx, g->rows - 4, phead, rw, ink(PAL_SIGNAL));
        }
    }

    split_v_draw(&guide_split, g, left_w, 1, g->rows - 2);
    draw_bottom_bar(g, tr(S_GD_HUB_HELP));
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

static void draw_card(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    const GuideModule *m = guide_module(gs.mod);
    if (m == NULL) return;
    const GuideCard *c = &m->cards[gs.card];

    draw_top_bar(app, m->title[lang]);
    int win_h = g->rows - 2;
    grid_window(g, 0, 1, g->cols, win_h, m->title[lang], BOX_DOUBLE, ink(PAL_PHOSPHOR));

    int x = 3;
    int w = g->cols - 6;
    int y = 3;

    /* R-07 + Heading + Progress dots */
    draw_r07(g, x, y, app, gs.quiz_solved);
    grid_print_n(g, x + 8, y, c->heading[lang], w - 26, ink(PAL_SIGNAL));

    /* Progress dots on right */
    char prog[48];
    snprintf(prog, sizeof prog, tr(S_GD_CARD_PROGRESS), gs.card + 1, m->card_count);
    int pw = (int)utf8_length(prog);
    grid_print(g, g->cols - pw - 3, y, prog, ink(PAL_AMBER));
    int dot_x = g->cols - pw - 3 - m->card_count * 2 - 1;
    for (int i = 0; i < m->card_count; i++) {
        grid_put(g, dot_x + i * 2, y, i == gs.card ? 0x25CF /* ● */ : 0x25CB /* ○ */,
                 ink(i == gs.card ? PAL_SIGNAL : PAL_DIM));
    }

    grid_hline(g, x + 8, y + 1, w - 8, 0x2500, ink(PAL_DIM));
    y += 4;

    /* Live Rat Whiteboard OR static diagram block */
    if (c->has_whiteboard) {
        int wb_h = c->quiz.has_quiz ? 9 : 10;
        if (y + wb_h >= g->rows - 6) wb_h = 8;
        diagram_draw_full(g, x, y, w, wb_h, c->whiteboard, gs.diag_frame, lang);
        y += wb_h + 1;
    } else if (c->diagram[lang] != NULL && c->diagram[lang][0] != 0) {
        y += draw_multiline_block(g, x, y, w, c->diagram[lang], ink(PAL_AMBER)) + 1;
    }

    /* Main narrative body */
    y += grid_print_wrapped(g, x, y, w, 7, c->body[lang], ink(PAL_PHOSPHOR)) + 1;

    /* Optional interactive mini-quiz */
    if (c->quiz.has_quiz && y + 4 < win_h) {
        grid_print_n(g, x, y++, tr(S_GD_QUIZ_HDR), w, ink(PAL_NOTE));
        grid_print_n(g, x, y++, c->quiz.question[lang], w, ink(PAL_SIGNAL));
        int col = x;
        for (int i = 0; i < GUIDE_QUIZ_CHOICES; i++) {
            bool picked = (gs.quiz_pick == i);
            bool right = (i == c->quiz.correct);
            Style cst = picked ? style_of(PAL_BG, right ? PAL_SIGNAL : PAL_AMBER, ATTR_NONE)
                               : ink(PAL_PHOSPHOR);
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
        if (gs.quiz_pick >= 0 && y < win_h - 1) {
            const char *reply = gs.quiz_solved ? c->quiz.ok_reply[lang] : c->quiz.wrong_reply[lang];
            grid_print_wrapped(g, x, y, w, 2, reply, ink(gs.quiz_solved ? PAL_SIGNAL : PAL_AMBER));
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
        const char *next = gs.card + 1 < m->card_count ? tr(S_GD_NEXT_CARD) : tr(S_GD_DONE_MOD);
        grid_print(g, x, cta_y, "\xe2\x96\xb8 ", ink(PAL_AMBER));
        grid_print_n(g, x + 2, cta_y, next, w - 2, ink(PAL_AMBER));
    }

    draw_bottom_bar(g, tr(S_GD_CARD_HELP));
}

static void draw_sandbox(App *app)
{
    static const char *const task_labels[SANDBOX_STEPS][LANG_COUNT] = {
        {"1. Digite algo na linha 1 (use setas ou mouse)",
         "1. Type anything on line 1 (arrows or mouse)"},
        {"2. Apague a palavra BUG da linha 2 (Backspace/Del)",
         "2. Erase the word BUG on line 2 (Backspace/Del)"},
        {"3. Teste sua rede de segurança: aperte Ctrl+Z!",
         "3. Test your safety net: press Ctrl+Z (Undo)!"},
        {"4. Aperte Enter (nova linha) ou Alt+Shift+F",
         "4. Press Enter (new line) or Alt+Shift+F"},
        {"5. Aperte F5, veja o erro ✗, ponha ';' e rode!",
         "5. Press F5, meet the ✗ error, add ';' & run!"},
    };

    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    int done_n = sandbox_done_count();

    char hdr[128];
    snprintf(hdr, sizeof hdr, "%s (%d/%d)", tr(S_GD_SB_TITLE), done_n, SANDBOX_STEPS);
    draw_top_bar(app, hdr);

    int lw = sandbox_left_w(g);
    int rx = lw + 1;
    int rw = g->cols - rx;
    int win_h = g->rows - 2;

    editor_view_draw(&sb.ed, g, 0, 1, lw, win_h, tr(S_GD_SB_EDITOR), true);
    grid_window(g, rx, 1, rw, win_h, tr(S_GD_SB_PANEL), BOX_SINGLE, ink(PAL_PHOSPHOR));

    int x = rx + 2;
    int w = rw - 4;
    int y = 3;

    draw_r07(g, x, y, app, done_n == SANDBOX_STEPS || sb.run_ok);
    char prog[64];
    snprintf(prog, sizeof prog, lang == LANG_EN ? "Progress: %d / %d" : "Progresso: %d / %d",
             done_n, SANDBOX_STEPS);
    grid_print_n(g, x + 8, y, prog, w - 8, ink(PAL_AMBER));
    int frows = grid_print_wrapped(g, x + 8, y + 1, w - 8, 5, sb.feedback, ink(PAL_SIGNAL));
    y += (frows + 1 > 4 ? frows + 2 : 5);

    grid_hline(g, x, y++, w, 0x2500, ink(PAL_DIM));
    for (int i = 0; i < SANDBOX_STEPS && y < g->rows - 6; i++) {
        const char *mark = sb.done[i] ? "\xe2\x97\x8f" /* ● */ : "\xe2\x97\x8b" /* ○ */;
        Style st = ink(sb.done[i] ? PAL_SIGNAL : PAL_PHOSPHOR);
        char line[128];
        snprintf(line, sizeof line, "%s %s", mark, task_labels[i][lang]);
        y += grid_print_wrapped(g, x, y, w, 2, line, st);
    }

    int out_y = g->rows - 6;
    if (out_y > y) {
        grid_hline(g, x, out_y++, w, 0x2500, ink(PAL_DIM));
        const char *olbl = sb.ran
            ? (sb.run_ok ? (lang == LANG_EN ? "Program output (F5):" : "Saída do programa (F5):")
                         : (lang == LANG_EN ? "Compiler clue (F5):" : "Pista do compilador (F5):"))
            : (lang == LANG_EN ? "Tip: press F5 anytime to test!" : "Dica: aperte F5 quando quiser testar!");
        grid_print_n(g, x, out_y++, olbl, w, ink(sb.ran && !sb.run_ok ? PAL_AMBER : PAL_NOTE));
        if (sb.output[0] != 0) {
            grid_print_wrapped(g, x, out_y, w, 3, sb.output,
                               ink(sb.run_ok ? PAL_SIGNAL : PAL_AMBER));
        }
    }

    split_v_draw(&sandbox_split, g, lw, 1, g->rows - 2);
    draw_bottom_bar(g, tr(S_GD_SB_HELP));
}

void guide_draw(App *app)
{
    grid_clear(&app->grid, ink(PAL_PHOSPHOR));
    if (gs.view == GD_CHECKIN) {
        draw_checkin(app);
    } else if (gs.view == GD_HUB) {
        draw_hub(app);
    } else if (gs.view == GD_SANDBOX) {
        draw_sandbox(app);
    } else {
        draw_card(app);
    }
}
