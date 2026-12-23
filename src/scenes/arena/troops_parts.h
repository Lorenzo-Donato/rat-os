#ifndef RATOS_TROOPS_PARTS_H
#define RATOS_TROOPS_PARTS_H

#include <stdbool.h>
#include <stddef.h>

#include "arena/bot.h"
#include "scenes/arena/run_desk.h"
#include "term/grid.h"

/* What the files of the troops view share: the chosen tab, page and cell. */

/* Tab 1: the rats, where the chosen one is, and how it decided. */

enum { DETAIL, VECTOR, STACK, QUEUE, RECENT, HISTORY, VIEWS, PAGE_SIZE = 16 };

/* The step shown of the chosen rat's turn, and whose it is. */
typedef struct {
    int step;
    int turn;
    int rat;
    char watch[16]; /* the variable being watched, or empty */
} TroopsWalk;

enum { STEP_H = 4, HALF = 50 };

/* The panes, as the player left them. */
typedef struct {
    int list_w, list_h;
    int text_x, text_w; /* inside the detail */
} TroopsPanes;

extern int troops_tab, troops_page;
extern TroopsWalk troops_walk;
extern TroopsPanes troops_panes;
bool troops_var_value(const char *vars, const char *name, char *out, size_t size);
const MemoryEvent *troops_selected_access(const ArenaSession *s);
void troops_note_memory(const Arena *a, int rat, bool replaying);
void troops_draw_detail(const ArenaSession *s, Grid *g);

#endif
