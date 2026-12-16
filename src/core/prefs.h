#ifndef RATOS_PREFS_H
#define RATOS_PREFS_H

#include <stdbool.h>
#include <stddef.h>

#include "core/i18n.h"

typedef struct {
    bool crt;            /* CRT post-processing (decoration only) */
    bool reduce_motion;  /* no blinking, trembling or flicker */
    bool high_contrast;  /* high-contrast palette */
    bool audio;          /* synthesized beeps */
} Settings;

/* Saved preferences. The file is plain "key=value" lines; unknown keys
 * are ignored and bad values keep their default, so an old or damaged
 * file never stops the game from starting. */
typedef struct {
    Settings settings;
    Lang lang;
} Preferences;

/* Writes the preferences to path. Returns false on I/O failure. */
bool prefs_save(const char *path, const Preferences *prefs);

/* Reads path into prefs, starting from the values already there. Returns
 * false if the file cannot be opened; the caller then keeps the defaults. */
bool prefs_load(const char *path, Preferences *prefs);

/* Writes the default per-user location into buf: %APPDATA%\RatOS\settings.ini
 * on Windows, $XDG_CONFIG_HOME/ratos/settings.ini or ~/.config/ratos/settings.ini
 * elsewhere. Returns false if no location is available. */
bool prefs_default_path(char *buf, size_t size);

#endif
