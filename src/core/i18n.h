#ifndef RATOS_I18N_H
#define RATOS_I18N_H

#include <stdbool.h>
#include <stddef.h>

#include "core/strings/studio.h"
#include "core/strings/events.h"
#include "core/strings/runs.h"
#include "core/strings/menus.h"
#include "core/strings/battles.h"
#include "core/strings/monitor.h"
#include "core/strings/places.h"
#include "core/strings/memories.h"
#include "core/strings/drills.h"
#include "core/strings/kernel.h"
#include "core/strings/route.h"
#include "core/strings/mentor.h"
#include "core/strings/now.h"

typedef enum {
    LANG_PT,
    LANG_EN,
    LANG_COUNT
} Lang;

/* Every player-facing string, with Portuguese and English side by side so
 * a missing translation is visible in review, a file for each part of the
 * game. X(id, pt, en) */
#define RATOS_STRINGS(X) \
    RATOS_STRINGS_STUDIO(X) \
    RATOS_STRINGS_EVENTS(X) \
    RATOS_STRINGS_RUNS(X) \
    RATOS_STRINGS_MENUS(X) \
    RATOS_STRINGS_BATTLES(X) \
    RATOS_STRINGS_MONITOR(X) \
    RATOS_STRINGS_PLACES(X) \
    RATOS_STRINGS_MEMORIES(X) \
    RATOS_STRINGS_DRILLS(X) \
    RATOS_STRINGS_KERNEL(X) \
    RATOS_STRINGS_ROUTE(X) \
    RATOS_STRINGS_MENTOR(X) \
    RATOS_STRINGS_NOW(X)

typedef enum {
#define RATOS_STRING_ID(id, pt, en) id,
    RATOS_STRINGS(RATOS_STRING_ID)
#undef RATOS_STRING_ID
    S_COUNT
} StrId;

void i18n_set_lang(Lang lang);
Lang i18n_lang(void);
const char *i18n_lang_code(Lang lang);

/* Shows "^5" where a text says "F5", for keyboards whose F keys do
 * something else. tr() follows it by itself; text that is not in the
 * table goes through i18n_key_names. */
void i18n_show_ctrl_keys(bool show);
void i18n_key_names(const char *text, char *out, size_t size);

/* The string for id in the current language. */
const char *tr(StrId id);

#endif
