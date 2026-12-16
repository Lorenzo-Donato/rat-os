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

bool prefs_save(const char *path, const Preferences *prefs)
{
    const Settings *s = &prefs->settings;
    char text[512];
    snprintf(text, sizeof text,
             "# RatOS preferences\nlang=%s\ncrt=%d\nreduce_motion=%d\nhigh_contrast=%d\naudio=%d\nctrl_keys=%d\n",
             prefs->lang == LANG_EN ? "en" : "pt", s->crt, s->reduce_motion, s->high_contrast, s->audio, s->ctrl_keys);
    return file_write(path, text);
}

bool prefs_load(const char *path, Preferences *prefs)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    char line[256];
    while (fgets(line, sizeof line, f) != NULL) {
        char *eq = strchr(line, '=');
        if (eq == NULL || line[0] == '#') {
            continue;
        }
        *eq = 0;
        char *value = eq + 1;
        char *nl = strpbrk(value, "\r\n");
        if (nl != NULL) {
            *nl = 0;
        }
        bool b;
        if (strcmp(line, "lang") == 0) {
            if (strcmp(value, "en") == 0) {
                prefs->lang = LANG_EN;
            } else if (strcmp(value, "pt") == 0) {
                prefs->lang = LANG_PT;
            }
        } else if (strcmp(line, "crt") == 0 && parse_bool(value, &b)) {
            prefs->settings.crt = b;
        } else if (strcmp(line, "reduce_motion") == 0 && parse_bool(value, &b)) {
            prefs->settings.reduce_motion = b;
        } else if (strcmp(line, "high_contrast") == 0 && parse_bool(value, &b)) {
            prefs->settings.high_contrast = b;
        } else if (strcmp(line, "audio") == 0 && parse_bool(value, &b)) {
            prefs->settings.audio = b;
        } else if (strcmp(line, "ctrl_keys") == 0 && parse_bool(value, &b)) {
            prefs->settings.ctrl_keys = b;
        }
    }
    fclose(f);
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
    char dir[600];
    snprintf(dir, sizeof dir, "%s/ratos", root);
    if (!file_make_dir(dir)) {
        return false;
    }
    snprintf(buf, size, "%s/%s", dir, name);
#endif
    return true;
}
