#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/app.h"
#include "core/i18n.h"

Settings settings_default(void)
{
    Settings s;
    s.crt = true;
    s.crt_rest = true;
    s.reduce_motion = false;
    s.high_contrast = false;
    s.audio = true;
    s.music = true;
    s.ctrl_keys = false;
    s.onboarded = false;
    s.crt_level = 2;
    s.window_scale = 0;
    s.volume = 8;
    s.music_volume = 8;
    s.sfx_volume = 10;
    s.music_mode = 0;      /* RADIO_MODE_ADAPTIVE */
    s.music_intensity = 1; /* normal */
    s.term_level = 0;
    s.editor_level = 0;
    s.code_level = 0;
    s.handbook_full = false;
    return s;
}

static void usage(const char *exe)
{
    fprintf(stderr,
            "RatOS " RATOS_VERSION "\n"
            "usage: %s [options]\n"
            "  --version             print the version and exit\n"
            "  --lang pt|en          interface language (default pt)\n"
            "  --no-crt              start with the CRT effect off\n"
            "  --crt 1|2|3           CRT effect: soft, normal or strong\n"
            "  --crt-always          the same CRT effect over code\n"
            "  --reduce-motion       no blinking, trembling or flicker\n"
            "  --high-contrast       high-contrast palette\n"
            "  --no-audio            no sound\n"
            "  --no-music            no soundtrack (the beeps stay)\n"
            "  --volume 0-10         volume of everything\n"
            "  --no-save             do not read or write saved preferences\n"
            "  --scene boot|title|desk|studio|arena|memories  first scene (default boot)\n"
            "  --boot-time SECONDS   start the boot sequence this far in\n"
            "  --workspace ops|code|diag|docs  the Arena opens on this workspace\n"
            "  --field ID            the Arena opens this field (passo, curva ... migalhas)\n"
            "  --turns N             the Arena plays N turns when it opens\n"
            "  --mission ID          RatStudio opens this mission\n"
            "  --view mission|memory|campaign  what RatStudio shows beside the code\n"
            "  --step N              RatStudio runs the mission and shows step N\n"
            "  --title new|load|options  the title screen opens here\n"
            "  --tutorial N          starts the tutorial at step N\n"
            "  --data DIR            keeps preferences and saves in DIR\n"
            "  --soak                with --script: render every frame and report timings\n"
            "  --script FILE         plays the game from a file of keys and checks\n"
            "  --record FILE         with --script: frames to FILE (raw RGBA, 60 fps), sound to FILE.wav\n"
            "  --grid COLSxROWS      workspace grid (80-144 columns, 30-48 rows)\n"
            "  --frames N            quit after N frames (fixed 60 fps clock)\n"
            "  --screenshot FILE     save the last frame as PNG (with --frames)\n"
            "  --dump-grid FILE      write the last frame's cells as text, window hidden (with --frames)\n",
            exe);
}

static SceneId scene_named(const char *name)
{
    static const char *const names[] = {"boot", "title", "desk", "studio", "arena", "story", "guide", "catalog", "memories", "api"}; /* like SceneId */
    for (int i = 0; i < (int)(sizeof names / sizeof names[0]); i++) {
        if (strcmp(names[i], name) == 0) {
            return (SceneId)i;
        }
    }
    return SCENE_BOOT;
}

/* An option that stands alone. False if arg is none of them. */
static bool parse_flag(const char *arg, Settings *settings, StartOptions *start)
{
    if (strcmp(arg, "--no-crt") == 0) {
        settings->crt = false;
    } else if (strcmp(arg, "--crt-always") == 0) {
        settings->crt_rest = false;
    } else if (strcmp(arg, "--reduce-motion") == 0) {
        settings->reduce_motion = true;
    } else if (strcmp(arg, "--high-contrast") == 0) {
        settings->high_contrast = true;
    } else if (strcmp(arg, "--no-save") == 0) {
        start->no_save = true;
    } else if (strcmp(arg, "--no-audio") == 0) {
        settings->audio = false;
    } else if (strcmp(arg, "--no-music") == 0) {
        settings->music = false;
    } else if (strcmp(arg, "--soak") == 0) {
        start->soak = true;
    } else {
        return false;
    }
    return true;
}

/* An option of the player's settings, with its value. */
static bool parse_setting(const char *arg, const char *next, Settings *settings)
{
    if (strcmp(arg, "--lang") == 0) {
        i18n_set_lang(strcmp(next, "en") == 0 ? LANG_EN : LANG_PT);
    } else if (strcmp(arg, "--crt") == 0) {
        int level = atoi(next);
        settings->crt = level > 0;
        settings->crt_level = level < 1 ? 1 : level > CRT_LEVELS ? CRT_LEVELS : level;
    } else if (strcmp(arg, "--music-mode") == 0) {
        settings->music_mode = strcmp(next, "focus") == 0 ? 1
                             : strcmp(next, "ambient") == 0 ? 2
                             : strcmp(next, "jungle") == 0 ? 3 : 0;
    } else if (strcmp(arg, "--volume") == 0) {
        int level = atoi(next);
        settings->volume = level < 0 ? 0 : level > VOLUME_STEPS ? VOLUME_STEPS : level;
    } else {
        return false;
    }
    return true;
}

/* An option about where and how this run starts, with its value. */
static bool parse_start(const char *arg, const char *next, StartOptions *start)
{
    if (strcmp(arg, "--scene") == 0) {
        start->scene = scene_named(next);
    } else if (strcmp(arg, "--boot-time") == 0) {
        start->boot_time = atof(next);
    } else if (strcmp(arg, "--workspace") == 0) {
        start->arena_workspace = strcmp(next, "code") == 0 ? 1 : strcmp(next, "diag") == 0 ? 2
                               : strcmp(next, "docs") == 0 ? 3 : 0;
    } else if (strcmp(arg, "--turns") == 0) {
        start->arena_turns = atoi(next);
    } else if (strcmp(arg, "--mission") == 0) {
        start->mission = next;
    } else if (strcmp(arg, "--view") == 0) {
        start->studio_view = strcmp(next, "memory") == 0 ? 1 : strcmp(next, "campaign") == 0 ? 2 : 0;
    } else if (strcmp(arg, "--step") == 0) {
        start->studio_step = atoi(next);
    } else if (strcmp(arg, "--tutorial") == 0) {
        start->tutorial = atoi(next);
    } else if (strcmp(arg, "--field") == 0) {
        start->field = next;
    } else if (strcmp(arg, "--title") == 0) {
        start->title_view = next;
    } else if (strcmp(arg, "--script") == 0) {
        start->script = next;
    } else if (strcmp(arg, "--record") == 0) {
        start->record = next;
    } else if (strcmp(arg, "--data") == 0) {
        start->data = next;
    } else if (strcmp(arg, "--frames") == 0) {
        start->frames = atoi(next);
    } else if (strcmp(arg, "--screenshot") == 0) {
        start->screenshot = next;
    } else if (strcmp(arg, "--dump-grid") == 0) {
        start->dump_grid = next;
    } else {
        return false;
    }
    return true;
}

/* "WxH" in cells, within what the screens can draw. */
static bool parse_grid(const char *next, StartOptions *start)
{
    char extra;
    return sscanf(next, "%3dx%2d%c", &start->grid_cols, &start->grid_rows, &extra) == 2 &&
           start->grid_cols >= 80 && start->grid_cols <= 144 &&
           start->grid_rows >= 30 && start->grid_rows <= 48;
}

bool settings_parse_args(int argc, char **argv, Settings *settings, StartOptions *start)
{
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        const char *next = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (parse_flag(arg, settings, start)) {
            continue;
        }
        if (next != NULL && strcmp(arg, "--grid") == 0) {
            if (!parse_grid(next, start)) return false;
        } else if (next == NULL || !(parse_setting(arg, next, settings) || parse_start(arg, next, start))) {
            usage(argv[0]);
            return false;
        }
        i++; /* past the value */
    }
    return true;
}

