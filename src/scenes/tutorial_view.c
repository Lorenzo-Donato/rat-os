#include "scenes/tutorial_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "scenes/game.h"
#include "term/utf8.h"

#define LETTERS_PER_SECOND 60.0

static double talking; /* seconds since the text on screen began */

static bool still_talking(const App *app)
{
    const char *text = tutorial_text(&app->tutorial, i18n_lang());
    return !app->settings.reduce_motion && talking * LETTERS_PER_SECOND < (double)utf8_length(text);
}

/* ESC in a scene asks before leaving; the answer is one key. */
static void ask_input(App *app)
{
    if (key_enter()) {
        tour_end(app);
    } else if (IsKeyPressed(KEY_ESCAPE) || key_char() != 0) {
        app->tutorial.leaving = false;
    }
    key_discard_text();
}

/* ENTER on a step that only talks; the last one ends the tour. */
static void wait_input(App *app)
{
    if (key_enter() && still_talking(app)) {
        talking = 1000.0; /* for the player in a hurry: the whole text now */
    } else if (key_enter()) {
        tutorial_event(&app->tutorial, TE_CONTINUE);
        beeper_play(&app->beeper, BEEP_TICK);
        if (!app->tutorial.on) {
            tour_end(app);
        }
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        app->tutorial.leaving = true;
    }
    key_discard_text();
}

bool tutorial_input(App *app, double dt)
{
    static Tutorial shown = {.step = -1};
    Tutorial *t = &app->tutorial;
    if (!t->on) {
        shown.step = -1;
        return false;
    }
    if (shown.step != t->step || shown.reaction != t->reaction) {
        shown = *t;
        talking = 0.0;
    }
    talking += dt;
    if (key_ctrl() && IsKeyPressed(KEY_Q)) {
        tour_end(app);
    } else if (key_ctrl() && IsKeyPressed(KEY_H)) {
        t->folded = !t->folded;
    } else if (t->leaving) {
        ask_input(app);
    } else if (tutorial_waits(t)) {
        int delta = t->folded ? 0 : reading_delta(4);
        if (delta) {
            talking = 1000.0;
            t->scroll += delta;
        } else {
            wait_input(app);
        }
    } else {
        return false;
    }
    key_discard_text();
    return true;
}

/* --- drawing -------------------------------------------------------------------- */

static void draw_rat(Grid *g, int x, int y, const App *app, bool speaking)
{
    Style fur = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    bool still = app->settings.reduce_motion;
    bool blink = !still && (int)(app->time * 4.0) % 14 == 0;
    bool open = !still && speaking && (int)(app->time * 8.0) % 2 == 0;
    grid_print(g, x, y, "(\\_/)", fur);
    grid_print(g, x, y + 1, blink ? "(-.-)" : open ? "(oOo)" : "(o.o)", fur);
    grid_print(g, x, y + 2, " >v<~", fur);
}

typedef struct {
    const char *text;
    const char *ask;
} Speech;

static Speech speech(const App *app, const TutorialStep *s)
{
    Lang lang = i18n_lang();
    if (app->tutorial.leaving) {
        return (Speech){tr(S_TU_LEAVE), tr(S_TU_LEAVE_ASK)};
    }
    return (Speech){tutorial_text(&app->tutorial, lang), s->ask[lang]};
}

/* Folded: only what to do, in one line. */
static void draw_folded(Grid *g, TutorialBox b, const char *ask)
{
    Style bar = style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
    const char *open = tr(S_TU_UNFOLD);
    int w = (int)utf8_length(open);
    grid_hline(g, b.x, b.y, b.w, ' ', bar);
    grid_print_n(g, b.x + 1, b.y, ask, b.w - w - 4, bar);
    grid_print(g, b.x + b.w - 1 - w, b.y, open, bar);
}

/* The first letters of text, as many as were said so far. */
static void said_so_far(const App *app, const char *text, char *out, size_t size)
{
    int letters = app->settings.reduce_motion ? 100000 : (int)(talking * LETTERS_PER_SECOND);
    size_t n = 0;
    uint32_t cp;
    for (size_t used; letters > 0 && (used = utf8_decode(text + n, &cp)) > 0 && n + used < size; letters--) {
        n += used;
    }
    snprintf(out, size, "%.*s", (int)n, text);
}

void tutorial_draw(App *app)
{
    const TutorialStep *s = tutorial_step(&app->tutorial);
    if (s == NULL) {
        return;
    }
    Grid *g = &app->grid;
    Tutorial layout = app->tutorial;
    if (layout.leaving) layout.folded = false;
    TutorialPlace place = app->scene == SCENE_ARENA ? AT_ARENA
                        : app->scene == SCENE_DESK  ? AT_DESK
                        : app->scene == SCENE_STORY ? AT_STORY
                                                    : AT_STUDIO;
    TutorialBox b = tutorial_box(&layout, place, g->cols, g->rows);
    Style amber = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    Speech now = speech(app, s);
    if (app->tutorial.folded && !app->tutorial.leaving) {
        char line[200];
        i18n_key_names(now.ask, line, sizeof line);
        draw_folded(g, b, line);
        return;
    }
    char title[40];
    char text[600];
    char said[600];
    snprintf(title, sizeof title, tr(S_TU_TITLE), app->tutorial.step + 1, tutorial_track_count(app->tutorial.track));
    grid_window(g, b.x, b.y, b.w, b.h, title, BOX_DOUBLE, amber);
    const char *skip = tr(S_TU_SKIP);
    grid_print(g, b.x + b.w - 3 - (int)utf8_length(skip), b.y + b.h - 1, skip, style_of(PAL_DIM, PAL_BG, ATTR_NONE));

    i18n_key_names(now.text, text, sizeof text);
    said_so_far(app, text, said, sizeof said);
    draw_rat(g, b.x + 2, b.y + 1, app, strlen(said) < strlen(text));
    int rows = b.h - 3;
    int last = grid_print_wrapped(NULL, 0, 0, b.w - 11, (int)sizeof said, said, amber) - rows;
    if (last < 0) last = 0;
    int top = layout.leaving ? 0 : layout.scroll;
    top = top < 0 ? 0 : top > last ? last : top;
    if (!layout.leaving) app->tutorial.scroll = top;
    grid_print_slice(g, b.x + 9, b.y + 1, b.w - 11, top, rows, said, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    if (top > 0) grid_put(g, b.x + b.w - 2, b.y + 1, 0x2191, amber);
    if (top < last) grid_put(g, b.x + b.w - 2, b.y + rows, 0x2193, amber);
    if (last > 0) grid_print(g, b.x + 2, b.y + b.h - 1, "PgUp/PgDn", amber);
    i18n_key_names(now.ask, text, sizeof text);
    int x = b.x + 9;
    grid_put(g, x, b.y + b.h - 2, 0x25B8 /* ▸ */, amber);
    grid_print_n(g, x + 2, b.y + b.h - 2, text, b.w - 13, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
}
