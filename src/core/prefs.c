#include "core/prefs.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#  include <direct.h>
#  define MKDIR(p) _mkdir(p)
#else
#  define MKDIR(p) mkdir((p), 0700)
#endif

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
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        return false;
    }
    fprintf(f, "# RatOS preferences\n");
    fprintf(f, "lang=%s\n", prefs->lang == LANG_EN ? "en" : "pt");
    fprintf(f, "crt=%d\n", prefs->settings.crt ? 1 : 0);
    fprintf(f, "reduce_motion=%d\n", prefs->settings.reduce_motion ? 1 : 0);
    fprintf(f, "high_contrast=%d\n", prefs->settings.high_contrast ? 1 : 0);
    fprintf(f, "audio=%d\n", prefs->settings.audio ? 1 : 0);
    return fclose(f) == 0;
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
        }
    }
    fclose(f);
    return true;
}

static bool make_dir(const char *dir)
{
    return MKDIR(dir) == 0 || errno == EEXIST;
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
    if (!make_dir(dir)) {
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
    if (!make_dir(dir)) {
        return false;
    }
    snprintf(buf, size, "%s/%s", dir, name);
#endif
    return true;
}
