#ifndef RATOS_ARENA_DRAFT_ART_H
#define RATOS_ARENA_DRAFT_ART_H

#include "arena/run.h"

/* The drawings on the cards: ART_ROWS lines of ART_COLS characters, with
 * letters standing for colors where there are any. */

enum { ART_ROWS = 5, ART_COLS = 17 };

const char *const *module_art(Module m);   /* MOD_NONE: a bag of bytes */
const char *const *task_art(TaskKind k);

#endif
