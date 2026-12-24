#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app/keys.h"
#include "core/saves.h"
#include "scenes/game.h"
#include "scenes/handbook_view.h"
#include "scenes/scenes.h"
#include "scenes/title/title.h"
#include "term/utf8.h"

/* The first screen after the boot: continue, new game, load, handbook,
 * settings and quit. */

typedef enum { DO_CONTINUE, DO_NEW, DO_TUTORIAL, DO_LOAD, DO_HANDBOOK, DO_OPTIONS, DO_QUIT, DO_COUNT } Action;

typedef struct {
    TitlePage page;
    int chosen;          /* an index in the actions offered */
    char status[200];
} Title;

static Title title;

void title_go(TitlePage page)
{
    title.page = page;
    title.status[0] = 0;
}

void title_say(const char *text)
{
    snprintf(title.status, sizeof title.status, "%s", text);
}

int title_move(App *app, int chosen, int count)
{
    int dir = (key_hit(KEY_DOWN) ? 1 : 0) - (key_hit(KEY_UP) ? 1 : 0);
    if (dir != 0) {
        beeper_play(&app->beeper, BEEP_KEY);
    }
    return (chosen + dir + count) % count;
}

Style title_row_style(bool chosen)
{
    return chosen ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
}

/* --- menu ------------------------------------------------------------------------ */

/* Continue needs a save, and loading needs a place for saves. */
static int offered(Action out[DO_COUNT])
{
    int n = 0;
    for (int a = 0; a < DO_COUNT; a++) {
        bool possible = a == DO_CONTINUE ? saves_latest() >= 0 : a == DO_LOAD ? saves_enabled() : true;
        if (possible) {
            out[n++] = (Action)a;
        }
    }
    return n;
}

static void act(App *app, Action action)
{
    beeper_play(&app->beeper, BEEP_TICK);
    switch (action) {
    case DO_CONTINUE:
        if (saves_latest() == saves_current()) {
            app->next_scene = SCENE_DESK; /* still loaded: the Arena's match goes on */
        } else if (saves_open(saves_latest(), (long long)time(NULL))) {
            game_begin(app);
        } else {
            title_say(tr(S_SV_FAILED));
        }
        break;
    case DO_NEW: new_game_open(-1); break;
    case DO_TUTORIAL: tour_begin(app, 0); break;
    case DO_LOAD:
        saves_view_open();
        title_go(PAGE_LOAD);
        break;
    case DO_HANDBOOK: handbook_open(app, "travou", NULL); break;
    case DO_OPTIONS: title_go(PAGE_OPTIONS); break;
    default: app->quit = true; break;
    }
}

static void menu_input(App *app)
{
    Action actions[DO_COUNT];
    int count = offered(actions);
    title.chosen = title_move(app, title.chosen < count ? title.chosen : 0, count);
    if (IsKeyPressed(KEY_ESCAPE)) {
        title.chosen = count - 1; /* to Quit, which still asks for Enter */
    }
    if (IsKeyPressed(KEY_G) && !key_ctrl()) {
        beeper_play(&app->beeper, BEEP_TICK);
        guide_open(app, -1, false);
        key_discard_text();
        return;
    }
    if (key_enter()) {
        act(app, actions[title.chosen]);
    }
    key_discard_text();
}

static void action_label(Action action, char *out, size_t size)
{
    static const StrId labels[DO_COUNT] = {S_TT_CONTINUE, S_TT_NEW,     S_TT_TUTORIAL, S_TT_LOAD,
                                              S_TT_HANDBOOK, S_TT_OPTIONS, S_TT_QUIT};
    if (action == DO_CONTINUE) {
        snprintf(out, size, tr(S_TT_CONTINUE), saves_slot(saves_latest())->name);
    } else {
        snprintf(out, size, "%s", tr(labels[action]));
    }
}

static void print_centered(Grid *g, int y, const char *text, Style st)
{
    grid_print(g, (g->cols - (int)utf8_length(text)) / 2, y, text, st);
}

/* The logo sits where the boot sequence left it. */
static void menu_draw(App *app)
{
    Grid *g = &app->grid;
    Style dim = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    int logo_x = (g->cols - art_logo_width()) / 2;
    const int top = (g->rows - SCREEN_ROWS) / 2;
    const int menu_x = (g->cols - 32) / 2;
    art_logo(g, logo_x, top + 6, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    grid_hline(g, logo_x, top + 11, art_logo_width(), 0x2500, dim);
    print_centered(g, top + 13, tr(S_TAGLINE), dim);

    Action actions[DO_COUNT];
    int count = offered(actions);
    for (int i = 0; i < count; i++) {
        char label[120];
        Style st = title_row_style(i == title.chosen);
        action_label(actions[i], label, sizeof label);
        grid_hline(g, menu_x, top + 16 + i, 32, ' ', st);
        grid_print_n(g, menu_x + 2, top + 16 + i, label, 28, st);
    }
    int span = g->cols - art_rat_walk_width();
    int step = app->settings.reduce_motion ? 8 : (int)(app->time * 8.0) % (span * 2);
    bool left = step >= span;
    art_rat_walk(g, left ? span * 2 - step - 1 : step, g->rows - 6, app->settings.reduce_motion ? 0 : step, left,
                 style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE), style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    grid_hline(g, 0, g->rows - 4, g->cols, 0x2500, dim);
    if (!saves_enabled()) {
        print_centered(g, g->rows - 3, tr(S_TT_NO_SAVE), dim);
    }
}

/* --- scene ----------------------------------------------------------------------- */

typedef struct {
    void (*input)(App *app);
    void (*draw)(App *app);
    StrId help;
} Page;

static const Page pages[] = {
    [PAGE_MENU] = {menu_input, menu_draw, S_TT_HELP},
    [PAGE_NEW] = {new_game_input, new_game_draw, S_NEW_HELP},
    [PAGE_LOAD] = {saves_view_input, saves_view_draw, S_SV_HELP},
    [PAGE_OPTIONS] = {options_input, options_draw, S_TT_OPTIONS_HELP},
};

void title_enter(App *app)
{
    const char *view = app->start.title_view;
    app->start.title_view = NULL;
    title.chosen = 0;
    title_go(PAGE_MENU);
    if (saves_latest() < 0) {
        title_say(tr(S_TT_FIRST)); /* nobody played here yet */
    }
    if (view != NULL) {
        act(app, strcmp(view, "new") == 0 ? DO_NEW : strcmp(view, "load") == 0 ? DO_LOAD : DO_OPTIONS);
    }
}

void title_update(App *app, double dt)
{
    (void)dt;
    pages[title.page].input(app);
}

void title_draw(App *app)
{
    Grid *g = &app->grid;
    Style bar = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_clear(g, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    pages[title.page].draw(app);
    print_centered(g, g->rows - 3 + (title.page == PAGE_MENU ? 1 : 0), title.status, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar);
    grid_print(g, 1, g->rows - 1, tr(pages[title.page].help), bar);
    grid_print(g, g->cols - 22, g->rows - 1, tr(S_KEY_HANDBOOK), bar);
    grid_print(g, g->cols - 7, g->rows - 1, "v" RATOS_VERSION, bar);
}
