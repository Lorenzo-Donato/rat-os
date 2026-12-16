#ifndef RATOS_ARENA_CODE_H
#define RATOS_ARENA_CODE_H

#include "core/i18n.h"
#include "scenes/arena/session.h"

/* F2 Worktree: the file tree, the tabs, the editor and the prompts. */

void code_open(ArenaSession *s, const char *path);

void code_input(ArenaSession *s, App *app);
void code_draw(ArenaSession *s, Grid *g);
StrId code_help(ArenaSession *s);
void code_check(ArenaSession *s, double dt);
bool code_escape(ArenaSession *s);   /* ESC closed something of the editor */

/* While a prompt is open it takes every key. */
bool code_prompt_open(void);
void code_prompt_input(ArenaSession *s);
void code_prompt_draw(const ArenaSession *s, Grid *g);

#endif
