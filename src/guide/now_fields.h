#ifndef RATOS_NOW_FIELDS_H
#define RATOS_NOW_FIELDS_H

#include "core/i18n.h"
#include "guide/live_code.h"

/* For each field and chapter: why what is missing matters, and what shows
 * on the map once it is written. It says what to look at, never the code. */
typedef struct {
    const char *id;
    const char *why[LANG_COUNT];
    const char *check[LANG_COUNT];
    SignGoal goals[TODO_GOALS]; /* the same for the game to check: one for each TODO */
} FieldNote;

const FieldNote *field_note(const char *id); /* or NULL */

#endif
