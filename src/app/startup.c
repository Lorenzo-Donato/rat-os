/* The command line, the player's folder and the preferences. */
#include <stdio.h>
#include <string.h>

#include "app/app.h"
#include "app/keys.h"
#include "app/record.h"
#include "app/script.h"
#include "app/startup.h"
#include "core/files.h"
#include "core/i18n.h"
#include "core/prefs.h"
#include "core/saves.h"
#include "raylib.h"
#include "progress/save_files.h"
#include "scenes/game.h"

/* The index of a flag, or 0. */
int startup_flag(int argc, char **argv, const char *flag)
{
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], flag) == 0) {
            return i;
        }
    }
    return 0;
}

/* The folder for preferences and saves. */
static bool data_dir(int argc, char **argv, char *out, size_t size)
{
    int i = startup_flag(argc, argv, "--data");
    if (startup_flag(argc, argv, "--no-save")) {
        return false;
    }
    if (i > 0 && i + 1 < argc) {
        snprintf(out, size, "%s", argv[i + 1]);
        return true;
    }
    /* Portable mode: a portable.txt beside the executable keeps everything
     * in a data folder beside it too. Never present in installed builds. */
    const char *here = GetApplicationDirectory();
    char marker[512];
    snprintf(marker, sizeof marker, "%sportable.txt", here);
    if (FileExists(marker)) {
        snprintf(out, size, "%sdata", here);
        return file_make_dir(out);
    }
    if (!data_file_path("", out, size)) {
        return false;
    }
    out[strlen(out) - 1] = 0; /* the separator */
    return true;
}

/* Saved preferences first, so command-line flags can still override them. */
bool startup_configure(App *app, SavedPrefs *saved, int argc, char **argv)
{
    app->settings = settings_default();
    /* On a Mac's keyboard the F keys need Fn. The scripts read "F5" on the screen. */
    app->settings.ctrl_keys = KEYS_MAC && !startup_flag(argc, argv, "--script");
    app->start.studio_step = -1;
    app->start.tutorial = -1;
    saved->prefs = (Preferences){app->settings, LANG_PT};
    saved->path[0] = 0;
    char dir[480];
    if (data_dir(argc, argv, dir, sizeof dir)) {
        snprintf(saved->path, sizeof saved->path, "%s/settings.ini", dir);
        prefs_load(saved->path, &saved->prefs);
        app->settings = saved->prefs.settings;
        i18n_set_lang(saved->prefs.lang);
        saves_init(dir, tr(S_SV_LEGACY), save_file_name);
    }
    if (!settings_parse_args(argc, argv, &app->settings, &app->start)) {
        return false;
    }
    if (app->start.script != NULL && !script_load(app->start.script)) {
        fprintf(stderr, "RatOS: could not read %s\n", app->start.script);
        return false;
    }
    if (app->start.record != NULL && (app->start.script == NULL || !record_open(app->start.record))) {
        fprintf(stderr, "RatOS: could not record to %s (it needs --script too)\n", app->start.record);
        return false;
    }
    if (app->start.scene != SCENE_BOOT && app->start.scene != SCENE_TITLE) {
        game_begin_directly(app);
    }
    return true;
}

void startup_save(const App *app, SavedPrefs *saved)
{
    if (saved->path[0] != 0) {
        saved->prefs.settings = app->settings;
        saved->prefs.lang = i18n_lang();
        prefs_format(&saved->prefs, saved->written);
        prefs_save(saved->path, &saved->prefs);
    }
}

/* A crash or a power cut must not undo the settings or the Academy's
 * check-in: a change is written once it stands still for a moment, so
 * dragging a volume does not write a file per step. */
void startup_keep(const App *app, SavedPrefs *saved, double dt)
{
    static const double settle_seconds = 0.5;
    char now[PREFS_TEXT_BYTES];
    prefs_format(&(Preferences){app->settings, i18n_lang()}, now);
    if (strcmp(now, saved->pending) != 0) {
        memcpy(saved->pending, now, sizeof now);
        saved->age = 0.0;
    }
    saved->age += dt;
    if (saved->age >= settle_seconds && strcmp(now, saved->written) != 0) {
        startup_save(app, saved);
    }
}
