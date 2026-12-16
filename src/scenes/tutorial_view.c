#include "scenes/tutorial_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "term/utf8.h"

#define LETTERS_PER_SECOND 60.0

static double talking; /* seconds since the text on screen began */

static TutorialPlace place_of(SceneId scene)
{
    return scene == SCENE_DESK ? AT_DESK : scene == SCENE_STUDIO ? AT_STUDIO : scene == SCENE_ARENA ? AT_ARENA : AT_ANY;
}

/* True if this step happens where the player is. */
static bool here(const App *app, const TutorialStep *s)
{
    return s->place == AT_ANY || s->place == place_of(app->scene);
}

static bool in_game(const App *app)
{
    return app->scene == SCENE_DESK || app->scene == SCENE_STUDIO || app->scene == SCENE_ARENA;
}

static bool still_talking(const App *app, const TutorialStep *s)
{
    return !app->settings.reduce_motion && talking * LETTERS_PER_SECOND < (double)utf8_length(s->text[i18n_lang()]);
}

bool tutorial_input(App *app, double dt)
{
    static Tutorial shown = {-1, false};
    Tutorial *t = &app->tutorial;
    const TutorialStep *s = tutorial_step(t);
    if (s == NULL || !in_game(app)) {
        shown.step = -1;
        return false;
    }
    if (shown.step != t->step || shown.oops != t->oops) {
        shown = *t;
        talking = 0.0;
    }
    talking += dt;
    if (key_ctrl() && IsKeyPressed(KEY_Q)) {
        t->step = tutorial_count();
        key_discard_text();
        return true;
    }
    if (!tutorial_waits(t) || !here(app, s)) {
        return false;
    }
    if (key_enter() && still_talking(app, s)) {
        talking = 1000.0; /* for the player in a hurry: the whole text now */
    } else if (key_enter()) {
        tutorial_event(t, TE_CONTINUE);
        beeper_play(&app->beeper, BEEP_TICK);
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
    if (here(app, s)) {
        return (Speech){app->tutorial.oops ? s->oops_text[lang] : s->text[lang], s->ask[lang]};
    }
    if (app->scene != SCENE_DESK || s->place == AT_DESK) {
        bool studio = s->place == AT_STUDIO;
        StrId why = studio ? S_TU_BACK_STUDIO : s->place == AT_ARENA ? S_TU_BACK_ARENA : S_TU_BACK_DESK;
        return (Speech){tr(why), tr(S_TU_GO_DESK)};
    }
    bool studio = s->place == AT_STUDIO;
    return (Speech){tr(studio ? S_TU_BACK_STUDIO : S_TU_BACK_ARENA), tr(studio ? S_TU_GO_STUDIO : S_TU_GO_ARENA)};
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
    if (s == NULL || !in_game(app)) {
        return;
    }
    Grid *g = &app->grid;
    TutorialBox b = tutorial_box(place_of(app->scene));
    Style amber = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    Speech now = speech(app, s);
    char title[40];
    char text[600];
    char said[600];
    snprintf(title, sizeof title, tr(S_TU_TITLE), app->tutorial.step + 1, tutorial_count());
    grid_window(g, b.x, b.y, b.w, b.h, title, BOX_DOUBLE, amber);
    const char *skip = tr(S_TU_SKIP);
    grid_print(g, b.x + b.w - 3 - (int)utf8_length(skip), b.y + b.h - 1, skip, style_of(PAL_DIM, PAL_BG, ATTR_NONE));

    i18n_key_names(now.text, text, sizeof text);
    said_so_far(app, text, said, sizeof said);
    draw_rat(g, b.x + 2, b.y + 1, app, strlen(said) < strlen(text));
    grid_print_wrapped(g, b.x + 9, b.y + 1, b.w - 11, b.h - 3, said, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    i18n_key_names(now.ask, text, sizeof text);
    int x = b.x + 9;
    grid_put(g, x, b.y + b.h - 2, 0x25B8 /* ▸ */, amber);
    grid_print_n(g, x + 2, b.y + b.h - 2, text, b.w - 13, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
}
