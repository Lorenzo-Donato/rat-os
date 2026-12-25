#ifndef RATOS_CALL_SITE_H
#define RATOS_CALL_SITE_H

#include "core/worktree.h"

/* Who asked for what a ready-made file did: a refusal inside walk_to()
 * is mended where bot.c calls it, and not in lib.c. */
#define CALL_SITES 4

typedef struct {
    char function[48];      /* the one bot.c calls */
    int lines[CALL_SITES];  /* where, in bot.c */
    int count;
} CallSite;

/* False if nothing in bot.c leads to that line, or if it is in bot.c. */
bool call_site_of(const Worktree *files, const char *path, int line, CallSite *out);

#endif
