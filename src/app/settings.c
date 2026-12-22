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
            "  --scene boot|title|desk|studio|arena  first scene (default boot)\n"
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
    static const char *const names[] = {"boot", "title", "desk", "studio", "arena", "story", "guide", "catalog"}; /* like SceneId */
    for (int i = 0; i < (int)(sizeof names / sizeof names[0]); i++) {
        if (strcmp(names[i], name) == 0) {
            return (SceneId)i;
        }
    }
    return SCENE_BOOT;
}

bool settings_parse_args(int argc, char **argv, Settings *settings, StartOptions *start)
{
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        const char *next = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (strcmp(arg, "--lang") == 0 && next != NULL) {
            i18n_set_lang(strcmp(next, "en") == 0 ? LANG_EN : LANG_PT);
            i++;
        } else if (strcmp(arg, "--no-crt") == 0) {
            settings->crt = false;
        } else if (strcmp(arg, "--crt") == 0 && next != NULL) {
            int level = atoi(next);
            settings->crt = level > 0;
            settings->crt_level = level < 1 ? 1 : level > CRT_LEVELS ? CRT_LEVELS : level;
            i++;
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
        } else if (strcmp(arg, "--music-mode") == 0 && next != NULL) {
            settings->music_mode = strcmp(next, "focus") == 0 ? 1
                                 : strcmp(next, "ambient") == 0 ? 2
                                 : strcmp(next, "jungle") == 0 ? 3 : 0;
            i++;
        } else if (strcmp(arg, "--volume") == 0 && next != NULL) {
            int level = atoi(next);
            settings->volume = level < 0 ? 0 : level > VOLUME_STEPS ? VOLUME_STEPS : level;
            i++;
        } else if (strcmp(arg, "--scene") == 0 && next != NULL) {
            start->scene = scene_named(next);
            i++;
        } else if (strcmp(arg, "--boot-time") == 0 && next != NULL) {
            start->boot_time = atof(next);
            i++;
        } else if (strcmp(arg, "--workspace") == 0 && next != NULL) {
            start->arena_workspace = strcmp(next, "code") == 0 ? 1 : strcmp(next, "diag") == 0 ? 2
                                   : strcmp(next, "docs") == 0 ? 3 : 0;
            i++;
        } else if (strcmp(arg, "--turns") == 0 && next != NULL) {
            start->arena_turns = atoi(next);
            i++;
        } else if (strcmp(arg, "--mission") == 0 && next != NULL) {
            start->mission = next;
            i++;
        } else if (strcmp(arg, "--view") == 0 && next != NULL) {
            start->studio_view = strcmp(next, "memory") == 0 ? 1 : strcmp(next, "campaign") == 0 ? 2 : 0;
            i++;
        } else if (strcmp(arg, "--step") == 0 && next != NULL) {
            start->studio_step = atoi(next);
            i++;
        } else if (strcmp(arg, "--tutorial") == 0 && next != NULL) {
            start->tutorial = atoi(next);
            i++;
        } else if (strcmp(arg, "--field") == 0 && next != NULL) {
            start->field = next;
            i++;
        } else if (strcmp(arg, "--title") == 0 && next != NULL) {
            start->title_view = next;
            i++;
        } else if (strcmp(arg, "--soak") == 0) {
            start->soak = true;
        } else if (strcmp(arg, "--script") == 0 && next != NULL) {
            start->script = next;
            i++;
        } else if (strcmp(arg, "--record") == 0 && next != NULL) {
            start->record = next;
            i++;
        } else if (strcmp(arg, "--data") == 0 && next != NULL) {
            start->data = next;
            i++;
        } else if (strcmp(arg, "--grid") == 0 && next != NULL) {
            char extra;
            if (sscanf(next, "%3dx%2d%c", &start->grid_cols, &start->grid_rows, &extra) != 2 ||
                start->grid_cols < 80 || start->grid_cols > 144 ||
                start->grid_rows < 30 || start->grid_rows > 48) return false;
            i++;
        } else if (strcmp(arg, "--frames") == 0 && next != NULL) {
            start->frames = atoi(next);
            i++;
        } else if (strcmp(arg, "--screenshot") == 0 && next != NULL) {
            start->screenshot = next;
            i++;
        } else if (strcmp(arg, "--dump-grid") == 0 && next != NULL) {
            start->dump_grid = next;
            i++;
        } else {
            usage(argv[0]);
            return false;
        }
    }
    return true;
}

