#include "app/keys.h"
#include "scenes/title/title.h"

typedef enum { OPT_LANG, OPT_KEYS, OPT_CRT, OPT_MOTION, OPT_CONTRAST, OPT_AUDIO, OPT_FULLSCREEN, OPT_COUNT } Option;

static int chosen;

static void change(App *app, Option option)
{
    Settings *s = &app->settings;
    switch (option) {
    case OPT_LANG: i18n_set_lang(i18n_lang() == LANG_PT ? LANG_EN : LANG_PT); break;
    case OPT_KEYS: s->ctrl_keys = !s->ctrl_keys; break;
    case OPT_CRT: s->crt = !s->crt; break;
    case OPT_MOTION: s->reduce_motion = !s->reduce_motion; break;
    case OPT_CONTRAST: s->high_contrast = !s->high_contrast; break;
    case OPT_AUDIO: s->audio = !s->audio; break;
    default: ToggleBorderlessWindowed(); break;
    }
}

static const char *value_of(const App *app, Option option)
{
    const Settings *s = &app->settings;
    switch (option) {
    case OPT_LANG: return tr(S_OPT_LANG_NAME);
    case OPT_KEYS: return s->ctrl_keys ? "Ctrl+1 .. Ctrl+9" : "F1 .. F9";
    case OPT_CRT: return tr(s->crt ? S_ON : S_OFF);
    case OPT_MOTION: return tr(s->reduce_motion ? S_ON : S_OFF);
    case OPT_CONTRAST: return tr(s->high_contrast ? S_ON : S_OFF);
    case OPT_AUDIO: return tr(s->audio ? S_ON : S_OFF);
    default: return tr(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) ? S_ON : S_OFF);
    }
}

void options_input(App *app)
{
    chosen = title_move(app, chosen, OPT_COUNT);
    if (IsKeyPressed(KEY_ESCAPE)) {
        title_go(PAGE_MENU);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) {
        change(app, (Option)chosen);
        beeper_play(&app->beeper, BEEP_TICK);
    }
    key_discard_text();
}

void options_draw(App *app)
{
    static const StrId labels[OPT_COUNT] = {
        S_OPT_LANG, S_OPT_KEYS, S_OPT_CRT, S_OPT_MOTION, S_OPT_CONTRAST, S_OPT_AUDIO, S_OPT_FULLSCREEN,
    };
    Grid *g = &app->grid;
    grid_window(g, PAGE_X, PAGE_Y, PAGE_W, PAGE_H, tr(S_TT_OPTIONS), BOX_SINGLE,
                style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    for (int i = 0; i < OPT_COUNT; i++) {
        int y = PAGE_Y + 2 + i * 2;
        Style st = title_row_style(i == chosen);
        grid_hline(g, PAGE_X + 2, y, PAGE_W - 4, ' ', st);
        grid_print(g, PAGE_X + 4, y, tr(labels[i]), st);
        grid_print(g, PAGE_X + 40, y, value_of(app, (Option)i), st);
    }
    grid_print_wrapped(g, PAGE_X + 4, PAGE_Y + 17, PAGE_W - 8, 3, tr(S_OPT_KEYS_NOTE),
                       style_of(PAL_DIM, PAL_BG, ATTR_NONE));
}
