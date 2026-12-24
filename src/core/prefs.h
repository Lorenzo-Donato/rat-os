#ifndef RATOS_PREFS_H
#define RATOS_PREFS_H

#include <stdbool.h>
#include <stddef.h>

#include "core/i18n.h"

#define CRT_LEVELS 3 /* soft, normal, strong */
#define WINDOW_SCALES 4
#define VOLUME_STEPS 10
#define MUSIC_MODES 4     /* adaptive, focus, ambient, jungle */
#define MUSIC_INTENSITIES 3 /* soft, normal, vivid */
#define FAMILIARITY_LEVELS 3 /* 0: newcomer, 1: basic, 2: experienced */

typedef struct {
    bool crt;            /* CRT post-processing (decoration only) */
    bool crt_rest;       /* soften it where there is code to read */
    bool reduce_motion;  /* no blinking, trembling or flicker */
    bool high_contrast;  /* high-contrast palette */
    bool audio;          /* everything that sounds */
    bool music;          /* the soundtrack, when sound is on */
    bool ctrl_keys;      /* show Ctrl+5 instead of F5; both always work */
    bool onboarded;      /* completed the R-07 familiarity check-in */
    int crt_level;       /* 1 to CRT_LEVELS */
    int window_scale;    /* 1 to WINDOW_SCALES; 0: whatever fits the monitor */
    int volume;          /* 0 to VOLUME_STEPS, for everything */
    int music_volume;    /* 0 to VOLUME_STEPS, the soundtrack's share */
    int sfx_volume;      /* 0 to VOLUME_STEPS, the beeps' share */
    int music_mode;      /* 0..MUSIC_MODES-1 (RadioMode) */
    int music_intensity; /* 0..MUSIC_INTENSITIES-1 */
    int term_level;      /* 0..FAMILIARITY_LEVELS-1 (terminal experience) */
    int editor_level;    /* 0..FAMILIARITY_LEVELS-1 (text/code editor experience) */
    int code_level;      /* 0..FAMILIARITY_LEVELS-1 (programming experience) */
    bool handbook_full;  /* the Handbook shows every page, not only what was met so far */
} Settings;

/* Saved preferences. The file is plain "key=value" lines; unknown keys
 * are ignored and bad values keep their default, so an old or damaged
 * file never stops the game from starting. */
typedef struct {
    Settings settings;
    Lang lang;
} Preferences;

/* The text prefs_save writes. Two preferences with the same text are the same. */
#define PREFS_TEXT_BYTES 640
void prefs_format(const Preferences *prefs, char out[PREFS_TEXT_BYTES]);

/* Writes the preferences to path. Returns false on I/O failure. */
bool prefs_save(const char *path, const Preferences *prefs);

/* Reads path into prefs, starting from the values already there. Returns
 * false if the file cannot be opened; the caller then keeps the defaults. */
bool prefs_load(const char *path, Preferences *prefs);

/* Writes the per-user path of a data file into buf, creating the RatOS
 * folder if needed: %APPDATA%\RatOS\name on Windows, or
 * $XDG_CONFIG_HOME/ratos/name (or ~/.config/ratos/name) elsewhere.
 * Returns false if no location is available. */
bool data_file_path(const char *name, char *buf, size_t size);

/* The preferences file: data_file_path("settings.ini"). */
bool prefs_default_path(char *buf, size_t size);

#endif
