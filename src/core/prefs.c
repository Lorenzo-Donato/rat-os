#include "core/prefs.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/files.h"

/* Leaves out alone when the value is neither. */
static void parse_bool(const char *v, bool *out)
{
    if (strcmp(v, "1") == 0 || strcmp(v, "true") == 0 || strcmp(v, "on") == 0) {
        *out = true;
    } else if (strcmp(v, "0") == 0 || strcmp(v, "false") == 0 || strcmp(v, "off") == 0) {
        *out = false;
    }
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

/* A line of the file that is on or off, or a number within limits. */
typedef struct {
    const char *key;
    size_t at;          /* in Settings: a bool, or an int when it has limits */
    int min, max;
} Option;

#define SWITCH(name) {#name, offsetof(Settings, name), 0, 0}
#define LEVEL(name, min, max) {#name, offsetof(Settings, name), min, max}

static const Option options[] = {
    SWITCH(crt),
    SWITCH(crt_rest),
    SWITCH(reduce_motion),
    SWITCH(high_contrast),
    SWITCH(audio),
    SWITCH(music),
    SWITCH(ctrl_keys),
    SWITCH(onboarded),
    SWITCH(handbook_full),
    LEVEL(volume, 0, VOLUME_STEPS),
    LEVEL(music_volume, 0, VOLUME_STEPS),
    LEVEL(sfx_volume, 0, VOLUME_STEPS),
    LEVEL(music_mode, 0, MUSIC_MODES - 1),
    LEVEL(music_intensity, 0, MUSIC_INTENSITIES - 1),
    LEVEL(crt_level, 1, CRT_LEVELS),
    LEVEL(window_scale, 0, WINDOW_SCALES),
    LEVEL(term_level, 0, FAMILIARITY_LEVELS - 1),
    LEVEL(editor_level, 0, FAMILIARITY_LEVELS - 1),
    LEVEL(code_level, 0, FAMILIARITY_LEVELS - 1),
};

static void read_setting(const char *key, const char *value, Settings *s)
{
    for (size_t i = 0; i < sizeof options / sizeof options[0]; i++) {
        const Option *o = &options[i];
        void *field = (char *)s + o->at;
        if (strcmp(key, o->key) != 0) {
            continue;
        }
        if (o->max > 0) {
            parse_level(value, o->min, o->max, field);
        } else {
            parse_bool(value, field);
        }
    }
    if (strcmp(key, "code_level") == 0) {
        /* files from before handbook_full; its own line comes after this one */
        s->handbook_full = s->code_level == FAMILIARITY_LEVELS - 1;
    }
}

static void read_language(const char *value, Lang *lang)
{
    if (strcmp(value, "en") == 0) {
        *lang = LANG_EN;
    } else if (strcmp(value, "pt") == 0) {
        *lang = LANG_PT;
    }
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
        if (strcmp(line, "lang") == 0) {
            read_language(eq + 1, &prefs->lang);
        } else {
            read_setting(line, eq + 1, &prefs->settings);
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
#elif defined(__APPLE__)
    const char *home = getenv("HOME");
    if (home == NULL || home[0] == 0) {
        return false;
    }
    /* ~/Library is always there; Application Support may not be yet. */
    char dir[512];
    snprintf(dir, sizeof dir, "%s/Library/Application Support", home);
    if (!file_make_dir(dir)) {
        return false;
    }
    snprintf(dir, sizeof dir, "%s/Library/Application Support/RatOS", home);
    if (!file_make_dir(dir)) {
        return false;
    }
    snprintf(buf, size, "%s/%s", dir, name);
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
