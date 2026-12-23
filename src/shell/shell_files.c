/* The commands on files and folders. */
#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "core/i18n.h"
#include "shell/command.h"
#include "shell/shell_parts.h"

/* --- commands --------------------------------------------------------------- */

WtError cmd_pwd(Call *c)
{
    char line[WT_PATH_BYTES + 16];
    snprintf(line, sizeof line, c->sh->in_arena ? "~/arena%s%s" : "~", c->sh->cwd[0] ? "/" : "", c->sh->cwd);
    shell_say(c, line, TONE_PLAIN);
    return WT_OK;
}

WtError cmd_cd(Call *c)
{
    const char *arg = c->args[0][0] != 0 ? c->args[0] : "~";
    if (!c->sh->in_arena && strcmp(arg, "..") == 0) {
        return WT_OK; /* already at the top of what the operator can see */
    }
    bool home;
    char path[WT_PATH_BYTES];
    WtError e = shell_resolve_dir(c, arg, &home, path);
    if (e == WT_OK) {
        c->sh->in_arena = !home;
        snprintf(c->sh->cwd, sizeof c->sh->cwd, "%s", path);
    }
    return e;
}

WtError cmd_ls(Call *c)
{
    bool home;
    char path[WT_PATH_BYTES];
    WtError e = shell_resolve_dir(c, c->args[0], &home, path);
    if (e != WT_OK) {
        return e;
    }
    if (home) {
        shell_say(c, "arena/", TONE_FOLDER);
        return WT_OK;
    }
    int kids[WT_MAX_NODES];
    int n = wt_list(c->wt, path, kids, WT_MAX_NODES);
    char line[TEXT_BYTES] = "";
    for (int i = 0; i < n; i++) {
        const WtNode *node = &c->wt->nodes[kids[i]];
        char item[WT_PATH_BYTES + 4];
        snprintf(item, sizeof item, "%s%s  ", wt_basename(node->path), node->is_dir ? "/" : "");
        if (strlen(line) + strlen(item) >= (size_t)c->sh->width) {
            shell_say(c, line, TONE_PLAIN);
            line[0] = 0;
        }
        strncat(line, item, sizeof line - strlen(line) - 1);
    }
    if (line[0] != 0) {
        shell_say(c, line, TONE_PLAIN);
    }
    return WT_OK;
}

/* True if no later node sits in the same folder as node i. */
static bool last_in_folder(const Worktree *wt, int i)
{
    int depth = wt_depth(wt->nodes[i].path);
    for (int j = i + 1; j < wt->count; j++) {
        int d = wt_depth(wt->nodes[j].path);
        if (d <= depth) {
            return d < depth;
        }
    }
    return true;
}

WtError cmd_tree(Call *c)
{
    shell_say(c, "arena/", TONE_FOLDER);
    for (int i = 0; i < c->wt->count; i++) {
        const WtNode *n = &c->wt->nodes[i];
        char line[TEXT_BYTES];
        size_t used = 0;
        for (int d = 0; d < wt_depth(n->path); d++) {
            used += (size_t)snprintf(line + used, sizeof line - used, "\xe2\x94\x82   ");
        }
        snprintf(line + used, sizeof line - used, "%s %s%s",
                 last_in_folder(c->wt, i) ? "\xe2\x94\x94\xe2\x94\x80\xe2\x94\x80" : "\xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80",
                 wt_basename(n->path), n->is_dir ? "/" : "");
        shell_say(c, line, n->is_dir ? TONE_FOLDER : TONE_PLAIN);
    }
    return WT_OK;
}

WtError cmd_cat(Call *c)
{
    char path[WT_PATH_BYTES];
    WtError e = shell_resolve(c, c->args[0], path);
    if (e != WT_OK) {
        return e;
    }
    const char *text = wt_read(c->wt, path);
    if (text == NULL) {
        return wt_find(c->wt, path) >= 0 ? WT_IS_DIR : WT_NOT_FOUND;
    }
    for (int shown = 0; *text != 0 && shown < c->sh->height; shown++) {
        size_t len = strcspn(text, "\n");
        char line[TEXT_BYTES];
        snprintf(line, sizeof line, "%.*s", (int)(len < sizeof line ? len : sizeof line - 1), text);
        shell_say(c, line, TONE_PLAIN);
        text += len + (text[len] == '\n');
    }
    return WT_OK;
}

WtError cmd_mkdir(Call *c)
{
    char path[WT_PATH_BYTES];
    WtError e = shell_resolve(c, c->args[0], path);
    return e == WT_OK ? wt_mkdir(c->wt, path) : e;
}

WtError cmd_touch(Call *c)
{
    char path[WT_PATH_BYTES];
    WtError e = shell_resolve(c, c->args[0], path);
    return e == WT_OK ? wt_touch(c->wt, path) : e;
}

WtError cmd_rm(Call *c)
{
    bool recursive = strcmp(c->args[0], "-r") == 0;
    const char *target = c->args[recursive ? 1 : 0];
    if (target[0] == 0) {
        return WT_BAD_PATH; /* never fall back to the current folder */
    }
    char path[WT_PATH_BYTES];
    WtError e = shell_resolve(c, target, path);
    if (e != WT_OK) return e;
    bool main_file = strcmp(path, "bot.c") == 0 && wt_read(c->wt, path) != NULL;
    if (main_file && !shell_keep(c, tr(S_SH_BEFORE_RM), true)) return WT_OK;
    e = wt_remove(c->wt, path, recursive);
    if (main_file && e == WT_OK) {
        shell_sayf(c, TONE_FOLDER, tr(S_SH_RESTORE_RM), project_history(c->project)->last);
    }
    return e;
}

WtError cmd_mv(Call *c)
{
    char from[WT_PATH_BYTES];
    char to[WT_PATH_BYTES];
    WtError e = shell_resolve(c, c->args[0], from);
    if (e == WT_OK) {
        e = shell_resolve(c, c->args[1], to);
    }
    if (e != WT_OK) {
        return e;
    }
    /* "mv a.c src" puts a.c inside the folder src */
    if (wt_is_dir(c->wt, to) && to[0] != 0) {
        char inside[WT_PATH_BYTES * 2];
        snprintf(inside, sizeof inside, "%s/%s", to, wt_basename(from));
        e = wt_resolve("", inside, to, sizeof to);
    }
    c->blame = c->args[0];
    return e == WT_OK ? wt_move(c->wt, from, to) : e;
}

WtError cmd_edit(Call *c)
{
    char path[WT_PATH_BYTES];
    WtError e = shell_resolve(c, c->args[0], path);
    if (e != WT_OK) {
        return e;
    }
    if (wt_is_dir(c->wt, path)) {
        return WT_IS_DIR;
    }
    if (wt_find(c->wt, path) < 0) {
        e = wt_touch(c->wt, path); /* like any editor: a new name is a new file */
    }
    if (e == WT_OK) {
        snprintf(c->sh->edit, sizeof c->sh->edit, "%s", path);
    }
    return e;
}
