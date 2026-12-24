#ifndef RATOS_FIELDS_H
#define RATOS_FIELDS_H

#include "arena/arena.h"
#include "core/i18n.h"
#include "core/worktree.h"

/* The fields of the Arena, in the order they are taught. Each one asks
 * for a single new operation, with the C the campaign has already shown,
 * and starts from a program that almost works. After the whole sector,
 * where C comes together, come the lessons for battles. */

typedef struct {
    const char *title[LANG_COUNT];
    const char *brief[LANG_COUNT];   /* what to do */
    const char *hint[LANG_COUNT];    /* after a defeat */
    const ArenaScenario *scenario;   /* its id names the save file */
    const char *const *starter;      /* bot.c; a pointer, to share the sector's */
    bool lesson;                     /* small: building starts the match again */
    const char *const *starter_en;   /* optional EN bot.c with translated comments & identifiers */
} ArenaField;

int field_count(void);               /* those of the trail */
int field_battle(void);              /* after them, the colony battles in free mode, */
int field_run(void);                 /* and the runs: each with a project of its own */
int field_total(void);               /* all of these */
const ArenaField *field_at(int i);
int field_find(const char *id);      /* index or -1 */

/* The first bot.c of a field, in the player's language. */
const char *field_starter(int field);

/* Fills an empty worktree with the field's bot.c. */
void field_starter_project(int field, Worktree *wt);

/* "arena-passo.wt"; the sector keeps its name from before the fields. */
void field_file_name(int field, char *out, size_t size);
void field_history_name(int field, char *out, size_t size);  /* "arena-passo.hist" */

#endif
