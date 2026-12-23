#ifndef RATOS_APP_STARTUP_H
#define RATOS_APP_STARTUP_H

#include <stdbool.h>

#include "app/app.h"
#include "core/prefs.h"

/* The command line and the preferences kept between runs. */

/* Where the player's preferences live; empty with --no-save. */
typedef struct {
    char path[512];
    Preferences prefs;
    char written[PREFS_TEXT_BYTES]; /* what the file holds */
    char pending[PREFS_TEXT_BYTES]; /* what changed, until it settles */
    double age;                     /* seconds since it last changed */
} SavedPrefs;

int startup_flag(int argc, char **argv, const char *flag);
bool startup_configure(App *app, SavedPrefs *saved, int argc, char **argv);
void startup_save(const App *app, SavedPrefs *saved);
void startup_keep(const App *app, SavedPrefs *saved, double dt);

#endif
