#ifndef RATOS_ARENA_CODE_H
#define RATOS_ARENA_CODE_H

#include "core/i18n.h"
#include "scenes/arena/session.h"

/* F2 Worktree: the file tree, the tabs, the editor and the prompts. */

void code_open(ArenaSession *s, const char *path);
void code_open_at(ArenaSession *s, const char *path, int line);

/* Opens a file where there is something to write: at its first TODO. */
void code_open_task(ArenaSession *s, const char *path);

/* The files a run's round brought, the task's in front. */
void code_open_round(ArenaSession *s);

/* To the mistake, if the build has one; otherwise, to the first line the
 * round put out of order. */
void code_go_to_error(ArenaSession *s);

void code_input(ArenaSession *s, App *app);
void code_draw(ArenaSession *s, Grid *g);
bool code_alone(ArenaSession *s);    /* the editor has the whole screen */
void code_show_board(void);          /* gives the map its place back */
StrId code_help(ArenaSession *s);
void code_check(ArenaSession *s, double dt);
bool code_escape(ArenaSession *s);   /* ESC closed something of the editor */

/* While a prompt is open it takes every key. */
bool code_prompt_open(void);
void code_prompt_input(ArenaSession *s);
void code_prompt_draw(const ArenaSession *s, Grid *g);

#endif
