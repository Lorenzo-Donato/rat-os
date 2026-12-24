#include "core/prefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/files.h"

static bool parse_bool(const char *v, bool *out)
{
    if (strcmp(v, "1") == 0 || strcmp(v, "true") == 0 || strcmp(v, "on") == 0) {
        *out = true;
        return true;
    }
    if (strcmp(v, "0") == 0 || strcmp(v, "false") == 0 || strcmp(v, "off") == 0) {
        *out = false;
        return true;
    }
    return false;
}

/* Takes the whole value or nothing. */
static void parse_level(const char *v, int min, int max, int *out)
{
    char *end;
    long n = strtol(v, &end, 10);
    if (end != v && *end == 0 && n >= min && n <= max) {
        *out = (int)n;
    }
}

void prefs_format(const Preferences *prefs, char out[PREFS_TEXT_BYTES])
{
    const Settings *s = &prefs->settings;
    snprintf(out, PREFS_TEXT_BYTES,
             "# RatOS preferences\nlang=%s\ncrt=%d\ncrt_rest=%d\nreduce_motion=%d\nhigh_contrast=%d\naudio=%d\nmusic=%d\n"
             "volume=%d\nmusic_volume=%d\nsfx_volume=%d\nmusic_mode=%d\nmusic_intensity=%d\nctrl_keys=%d\ncrt_level=%d\n"
             "window_scale=%d\nonboarded=%d\nterm_level=%d\neditor_level=%d\ncode_level=%d\n"
             "handbook_full=%d\n",
             prefs->lang == LANG_EN ? "en" : "pt", s->crt, s->crt_rest, s->reduce_motion, s->high_contrast, s->audio,
             s->music, s->volume, s->music_volume, s->sfx_volume, s->music_mode, s->music_intensity,
             s->ctrl_keys, s->crt_level, s->window_scale, s->onboarded, s->term_level, s->editor_level, s->code_level,
             s->handbook_full);
}

bool prefs_save(const char *path, const Preferences *prefs)
{
    char text[PREFS_TEXT_BYTES];
    prefs_format(prefs, text);
    return file_write(path, text);
}

bool prefs_load(const char *path, Preferences *prefs)
{
    char text[2048];
    if (!file_read_or_backup(path, text, sizeof text)) {
        return false;
    }
    for (char *line = strtok(text, "\r\n"); line != NULL; line = strtok(NULL, "\r\n")) {
        char *eq = strchr(line, '=');
        if (eq == NULL || line[0] == '#') {
            continue;
        }
        *eq = 0;
        char *value = eq + 1;
        bool b;
        if (strcmp(line, "lang") == 0) {
            if (strcmp(value, "en") == 0) {
                prefs->lang = LANG_EN;
            } else if (strcmp(value, "pt") == 0) {
                prefs->lang = LANG_PT;
            }
        } else if (strcmp(line, "crt") == 0 && parse_bool(value, &b)) {
            prefs->settings.crt = b;
        } else if (strcmp(line, "crt_rest") == 0 && parse_bool(value, &b)) {
            prefs->settings.crt_rest = b;
        } else if (strcmp(line, "reduce_motion") == 0 && parse_bool(value, &b)) {
            prefs->settings.reduce_motion = b;
        } else if (strcmp(line, "high_contrast") == 0 && parse_bool(value, &b)) {
            prefs->settings.high_contrast = b;
        } else if (strcmp(line, "audio") == 0 && parse_bool(value, &b)) {
            prefs->settings.audio = b;
        } else if (strcmp(line, "music") == 0 && parse_bool(value, &b)) {
            prefs->settings.music = b;
        } else if (strcmp(line, "volume") == 0) {
            parse_level(value, 0, VOLUME_STEPS, &prefs->settings.volume);
        } else if (strcmp(line, "music_volume") == 0) {
            parse_level(value, 0, VOLUME_STEPS, &prefs->settings.music_volume);
        } else if (strcmp(line, "sfx_volume") == 0) {
            parse_level(value, 0, VOLUME_STEPS, &prefs->settings.sfx_volume);
        } else if (strcmp(line, "music_mode") == 0) {
            parse_level(value, 0, MUSIC_MODES - 1, &prefs->settings.music_mode);
        } else if (strcmp(line, "music_intensity") == 0) {
            parse_level(value, 0, MUSIC_INTENSITIES - 1, &prefs->settings.music_intensity);
        } else if (strcmp(line, "ctrl_keys") == 0 && parse_bool(value, &b)) {
            prefs->settings.ctrl_keys = b;
        } else if (strcmp(line, "crt_level") == 0) {
            parse_level(value, 1, CRT_LEVELS, &prefs->settings.crt_level);
        } else if (strcmp(line, "window_scale") == 0) {
            parse_level(value, 0, WINDOW_SCALES, &prefs->settings.window_scale);
        } else if (strcmp(line, "onboarded") == 0 && parse_bool(value, &b)) {
            prefs->settings.onboarded = b;
        } else if (strcmp(line, "term_level") == 0) {
            parse_level(value, 0, FAMILIARITY_LEVELS - 1, &prefs->settings.term_level);
        } else if (strcmp(line, "editor_level") == 0) {
            parse_level(value, 0, FAMILIARITY_LEVELS - 1, &prefs->settings.editor_level);
        } else if (strcmp(line, "code_level") == 0) {
            parse_level(value, 0, FAMILIARITY_LEVELS - 1, &prefs->settings.code_level);
            /* files from before handbook_full; its own line comes after this one */
            prefs->settings.handbook_full = prefs->settings.code_level == FAMILIARITY_LEVELS - 1;
        } else if (strcmp(line, "handbook_full") == 0 && parse_bool(value, &b)) {
            prefs->settings.handbook_full = b;
        }
    }
    return true;
}

bool prefs_default_path(char *buf, size_t size)
{
    return data_file_path("settings.ini", buf, size);
}

bool data_file_path(const char *name, char *buf, size_t size)
{
#ifdef _WIN32
    const char *base = getenv("APPDATA");
    if (base == NULL || base[0] == 0) {
        return false;
    }
    char dir[512];
    snprintf(dir, sizeof dir, "%s\\RatOS", base);
    if (!file_make_dir(dir)) {
        return false;
    }
    snprintf(buf, size, "%s\\%s", dir, name);
#else
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    char root[512];
    if (xdg != NULL && xdg[0] != 0) {
        snprintf(root, sizeof root, "%s", xdg);
    } else if (home != NULL && home[0] != 0) {
        snprintf(root, sizeof root, "%s/.config", home);
    } else {
        return false;
    }
    /* A new user may not have ~/.config yet. */
    if (!file_make_dir(root)) {
        return false;
    }
    char dir[600];
    snprintf(dir, sizeof dir, "%s/ratos", root);
    if (!file_make_dir(dir)) {
        return false;
    }
    snprintf(buf, size, "%s/%s", dir, name);
#endif
    return true;
}
