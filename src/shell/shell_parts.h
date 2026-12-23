#ifndef RATOS_SHELL_PARTS_H
#define RATOS_SHELL_PARTS_H

#include <stdbool.h>

#include "core/i18n.h"
#include "core/worktree.h"
#include "shell/command.h"
#include "shell/shell.h"

/* What the files of the shell share. */

#define TEXT_BYTES 256
#define ARG_BYTES 256

WtError shell_locate(const Shell *sh, const char *arg, bool *home, char out[WT_PATH_BYTES]);
WtError shell_resolve(Call *c, const char *arg, char out[WT_PATH_BYTES]);
WtError shell_resolve_dir(Call *c, const char *arg, bool *home, char out[WT_PATH_BYTES]);
WtError cmd_pwd(Call *c);
WtError cmd_cd(Call *c);
WtError cmd_ls(Call *c);
WtError cmd_tree(Call *c);
WtError cmd_cat(Call *c);
WtError cmd_mkdir(Call *c);
WtError cmd_touch(Call *c);
WtError cmd_rm(Call *c);
WtError cmd_mv(Call *c);
WtError cmd_edit(Call *c);
const char *shell_command_name(const Shell *sh, int i);

#endif
