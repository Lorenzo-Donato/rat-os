#include <stdio.h>
#include <time.h>

#include "app/keys.h"
#include "app/window.h"
#include "battle/difficulty.h"
#include "core/radio.h"
#include "core/saves.h"
#include "scenes/title/title.h"

typedef enum {
    OPT_LANG, OPT_LEVEL, OPT_KEYS,
    OPT_CRT, OPT_REST, OPT_MOTION, OPT_CONTRAST,
    OPT_AUDIO, OPT_MUSIC, OPT_MUSIC_MODE, OPT_MUSIC_INTENSITY,
    OPT_VOLUME, OPT_MUSIC_VOLUME, OPT_SFX_VOLUME,
    OPT_SIZE, OPT_FULLSCREEN,
    OPT_COUNT
} Option;

static int chosen;

/* Off, soft, normal, strong and around again. */
static void turn_crt(Settings *s, int step)
{
    int level = (s->crt ? s->crt_level : 0) + step;
    level = level < 0 ? CRT_LEVELS : level > CRT_LEVELS ? 0 : level;
    s->crt = level > 0;
    s->crt_level = level > 0 ? level : s->crt_level;
}

/* Automatic, then each size that fits the monitor. */
static void turn_size(Settings *s, int step)
{
    int max = window_max_scale();
    int scale = s->window_scale + step;
    s->window_scale = scale < 0 ? max : scale > max ? 0 : scale;
    window_set_scale(s->window_scale);
}

/* 0 to VOLUME_STEPS and around again. */
static int turned(int level, int step)
{
    int next = level + step;
    return next < 0 ? VOLUME_STEPS : next > VOLUME_STEPS ? 0 : next;
}

/* The level belongs to a save: without one open there is nothing to set. */
static bool has_level(void)
{
    return saves_current() >= 0 || !saves_enabled();
}

static void turn_level(int step)
{
    if (has_level()) {
        level_set((Level)(((int)level_now() + step + LEVEL_COUNT) % LEVEL_COUNT));
        saves_write((long long)time(NULL));
    }
}

static void change(App *app, Option option, int step)
{
    Settings *s = &app->settings;
    switch (option) {
    case OPT_LANG: i18n_set_lang(i18n_lang() == LANG_PT ? LANG_EN : LANG_PT); break;
    case OPT_LEVEL: turn_level(step); break;
    case OPT_KEYS: s->ctrl_keys = !s->ctrl_keys; break;
    case OPT_CRT: turn_crt(s, step); break;
    case OPT_REST: s->crt_rest = !s->crt_rest; break;
    case OPT_MOTION: s->reduce_motion = !s->reduce_motion; break;
    case OPT_CONTRAST: s->high_contrast = !s->high_contrast; break;
    case OPT_AUDIO: s->audio = !s->audio; break;
    case OPT_MUSIC: s->music = !s->music; break;
    case OPT_MUSIC_MODE: s->music_mode = (s->music_mode + step + MUSIC_MODES) % MUSIC_MODES; break;
    case OPT_MUSIC_INTENSITY: s->music_intensity = (s->music_intensity + step + MUSIC_INTENSITIES) % MUSIC_INTENSITIES; break;
    case OPT_VOLUME: s->volume = turned(s->volume, step); break;
    case OPT_MUSIC_VOLUME: s->music_volume = turned(s->music_volume, step); break;
    case OPT_SFX_VOLUME: s->sfx_volume = turned(s->sfx_volume, step); break;
    case OPT_SIZE: turn_size(s, step); break;
    default: ToggleBorderlessWindowed(); break;
    }
}

static const char *value_of(const App *app, Option option)
{
    static const StrId levels[CRT_LEVELS] = {S_OPT_CRT_SOFT, S_OPT_CRT_NORMAL, S_OPT_CRT_STRONG};
    static const StrId intensities[MUSIC_INTENSITIES] = {S_OPT_INT_LOW, S_OPT_INT_NORM, S_OPT_INT_HIGH};
    static const char *const sizes[WINDOW_SCALES] = {"1x", "2x", "3x", "4x"};
    const Settings *s = &app->settings;
    switch (option) {
    case OPT_LANG: return tr(S_OPT_LANG_NAME);
    case OPT_LEVEL: return has_level() ? level_name(level_now()) : tr(S_LV_NO_SAVE);
    case OPT_KEYS: return s->ctrl_keys ? "Ctrl+1 .. Ctrl+9" : "F1 .. F9";
    case OPT_CRT: return tr(s->crt ? levels[s->crt_level - 1] : S_OFF);
    case OPT_REST: return tr(s->crt_rest ? S_ON : S_OFF);
    case OPT_MOTION: return tr(s->reduce_motion ? S_ON : S_OFF);
    case OPT_CONTRAST: return tr(s->high_contrast ? S_ON : S_OFF);
    case OPT_AUDIO: return tr(s->audio ? S_ON : S_OFF);
    case OPT_MUSIC: return tr(s->music ? S_ON : S_OFF);
    case OPT_MUSIC_MODE: return radio_mode_name((RadioMode)s->music_mode, i18n_lang());
    case OPT_MUSIC_INTENSITY: return tr(intensities[s->music_intensity % MUSIC_INTENSITIES]);
    case OPT_VOLUME:
    case OPT_MUSIC_VOLUME:
    case OPT_SFX_VOLUME: {
        static char text[8];
        int level = option == OPT_VOLUME ? s->volume : option == OPT_MUSIC_VOLUME ? s->music_volume : s->sfx_volume;
        snprintf(text, sizeof text, "%d", level);
        return text;
    }
    case OPT_SIZE: return s->window_scale > 0 ? sizes[s->window_scale - 1] : tr(S_OPT_SIZE_AUTO);
    default: return tr(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) ? S_ON : S_OFF);
    }
}

void options_input(App *app)
{
    chosen = title_move(app, chosen, OPT_COUNT);
    if (IsKeyPressed(KEY_ESCAPE)) {
        title_go(PAGE_MENU);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) {
        change(app, (Option)chosen, IsKeyPressed(KEY_LEFT) ? -1 : 1);
        beeper_play(&app->beeper, BEEP_TICK);
    }
    key_discard_text();
}

void options_draw(App *app)
{
    static const StrId labels[OPT_COUNT] = {
        S_OPT_LANG, S_LV_LABEL, S_OPT_KEYS, S_OPT_CRT, S_OPT_REST, S_OPT_MOTION, S_OPT_CONTRAST, S_OPT_AUDIO,
        S_OPT_MUSIC, S_OPT_MUSIC_MODE, S_OPT_MUSIC_INTENSITY, S_OPT_VOLUME, S_OPT_MUSIC_VOLUME, S_OPT_SFX_VOLUME,
        S_OPT_SIZE, S_OPT_FULLSCREEN,
    };
    Grid *g = &app->grid;
    grid_window(g, page_left(g), page_top(g), PAGE_W, PAGE_H + 2, tr(S_TT_OPTIONS), BOX_SINGLE,
                style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    int y = page_top(g) + 1;
    for (int i = 0; i < OPT_COUNT; i++) {
        bool apart = i == OPT_CRT || i == OPT_AUDIO || i == OPT_SIZE; /* a new group */
        y += apart ? 2 : 1;
        Style st = title_row_style(i == chosen);
        grid_hline(g, page_left(g) + 2, y, PAGE_W - 4, ' ', st);
        grid_print(g, page_left(g) + 4, y, tr(labels[i]), st);
        grid_print(g, page_left(g) + 40, y, value_of(app, (Option)i), st);
    }
    grid_print_wrapped(g, page_left(g) + 4, y + 2, PAGE_W - 8, 2, chosen == OPT_LEVEL ? tr(S_LV_NOTE) : tr(S_OPT_KEYS_NOTE),
                       style_of(PAL_DIM, PAL_BG, ATTR_NONE));
}
