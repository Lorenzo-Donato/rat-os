#ifndef RATOS_SHELL_COMMAND_H
#define RATOS_SHELL_COMMAND_H

#include "shell/shell.h"

/* What the shell's own files share: one command being run. */

typedef struct {
    Shell *sh;
    Project *project;
    Worktree *wt;
    const char *args[2];      /* "" when missing */
    const char *rest;         /* everything after the command, as typed */
    const char *blame;        /* the argument an error is about */
} Call;

void shell_say(const Call *c, const char *text, ShellTone tone);

/* Formats, in the player's language or not, and says it. */
void shell_sayf(const Call *c, ShellTone tone, const char *fmt, ...);

/* versions.c: the project as a whole. */
bool shell_keep(Call *c, const char *note, bool quiet);
WtError cmd_commit(Call *c);
WtError cmd_log(Call *c);
WtError cmd_diff(Call *c);
WtError cmd_restore(Call *c);
WtError cmd_export(Call *c);
WtError cmd_import(Call *c);
WtError cmd_challenge(Call *c);
WtError cmd_test(Call *c);

#endif
