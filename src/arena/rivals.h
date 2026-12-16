#ifndef RATOS_RIVALS_H
#define RATOS_RIVALS_H

#include "core/i18n.h"
#include "core/worktree.h"

/* The colonies the game plays against the player, easiest first. Their
 * code is C for the RatVM, under the rules and limits of anyone. */

typedef struct {
    const char *name[LANG_COUNT];
    const char *style[LANG_COUNT];  /* one line about how it plays */
    const char *plan;               /* what it has of its own */
    const char *contracts;          /* and the problems it can solve */
} Rival;

int rival_count(void);
const Rival *rival_at(int i);

/* Fills an empty worktree with a rival's project, or with the one a
 * player starts a battle from: it gathers, and little else. */
void rival_project(int i, Worktree *wt);
void battle_starter_project(Worktree *wt);

/* Leaves a beaten rival's plan and body at rivais/<name>.txt, to be read.
 * True if it was not there yet. */
bool rival_notes(int i, Worktree *wt);

#endif
