#ifndef RATOS_HISTORY_H
#define RATOS_HISTORY_H

#include "core/worktree.h"

/* Versions of one project, kept on purpose by the player (commit), by the
 * game before something replaces the whole project, or by the game after a
 * battle. They live in one file beside the project's. When there is no
 * more room the oldest goes, those of battles first. */

#define HISTORY_MAX 20
#define HISTORY_NOTE_BYTES 64
#define HISTORY_BATTLES 10    /* of them, at most, kept after battles */

typedef struct {
    int number;               /* from 1, never reused */
    long long when;           /* unix seconds */
    char note[HISTORY_NOTE_BYTES];
    bool battle;              /* kept by the game, after one */
    char *data;               /* as wt_serialize writes it */
} Version;

typedef struct {
    Version at[HISTORY_MAX];  /* oldest first */
    int count;
    int last;                 /* the last number given */
} Versions;

void history_init(Versions *h);
void history_free(Versions *h);

/* False, and empty, if there is no file or it and its .bak are damaged. */
bool history_load(Versions *h, const char *path);
bool history_save(const Versions *h, const char *path);

/* Returns the new version's number; 0 if nothing changed since the last
 * one, -1 without memory. */
int history_add(Versions *h, const Worktree *wt, const char *note, long long when);

/* The same for the code that just fought. Nothing the player kept goes to
 * make room for it: then it is not kept, and returns 0. */
int history_add_battle(Versions *h, const Worktree *wt, const char *note, long long when);

/* True if the project is the version, byte for byte. */
bool history_same(const Version *v, const Worktree *wt);

/* NULL if it is not there. 0 means the newest. */
const Version *history_find(const Versions *h, int number);
bool history_read(const Version *v, Worktree *out);

#endif
