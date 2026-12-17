#include "arena/run_files.h"

#include <stdio.h>
#include <string.h>

enum { UNLOCK_TRIES = 12 };

static char fresh[WT_FILE_MAX];

/* "guardados/oficina.txt", or "guardados/tarefa3.txt": not a source. */
static void shelf_path(const char *file, int round, char *out, size_t size)
{
    char name[WT_NAME_MAX + 1];
    const char *base = wt_basename(file);
    const char *dot = strrchr(base, '.');
    const int n = dot != NULL ? (int)(dot - base) : (int)strlen(base);
    snprintf(name, sizeof name, "%.*s", n, base);
    if (round > 0) {
        snprintf(out, size, RUN_SHELF "/%s%d.txt", name, round);
    } else {
        snprintf(out, size, RUN_SHELF "/%s.txt", name);
    }
}

static void shelve(Worktree *wt, const char *file, int round)
{
    char path[WT_PATH_BYTES + 16];
    const char *text = wt_read(wt, file);
    shelf_path(file, round, path, sizeof path);
    if (text == NULL) {
        return;
    }
    if (!wt_is_dir(wt, RUN_SHELF)) {
        wt_mkdir(wt, RUN_SHELF);
    }
    if (wt_write(wt, path, text) == WT_OK) {
        wt_remove(wt, file, false);
    }
}

/* --- modules ---------------------------------------------------------------------- */

static bool sync_module(Worktree *wt, const Arena *a, Module m, CodeHelp help, RunFiles *out)
{
    char path[WT_PATH_BYTES + 16];
    const char *file = module_file(m);
    const char *now = wt_read(wt, file);
    const bool owned = module_owned(a, SIDE_COLONY, m);
    if (owned == (now != NULL)) {
        return true;
    }
    module_code(m, help, fresh, sizeof fresh);
    if (!owned) {
        if (strcmp(now, fresh) == 0) {
            wt_remove(wt, file, false); /* nobody touched it */
        } else {
            shelve(wt, file, 0);
        }
        return true;
    }
    shelf_path(file, 0, path, sizeof path);
    const char *kept = wt_read(wt, path);
    if (kept != NULL) {
        snprintf(fresh, sizeof fresh, "%s", kept);
    }
    out->returned = kept != NULL;
    snprintf(out->opened[1], sizeof out->opened[1], "%s", file);
    return wt_write(wt, file, fresh) == WT_OK;
}

/* --- the task ---------------------------------------------------------------------- */

/* The comment on top says which task a file is for. */
static size_t head_of(const char *text)
{
    const char *end = strstr(text, "#include");
    return end != NULL ? (size_t)(end - text) : strlen(text);
}

/* The round in "// Rodada 3: Cofre.", or 0. */
static int round_of(const char *text)
{
    const size_t line = strcspn(text, "\n");
    const size_t at = strcspn(text, "123456789");
    return at < line && strncmp(text, "//", 2) == 0 ? text[at] - '0' : 0;
}

static bool sync_task(Worktree *wt, const Arena *a, CodeHelp help, RunFiles *out)
{
    char path[WT_PATH_BYTES + 16];
    char head[900];
    task_code(a, SIDE_COLONY, CODE_BARE, fresh, sizeof fresh);
    const size_t n = head_of(fresh);
    snprintf(head, sizeof head, "%.*s", (int)n, fresh);
    const char *now = wt_read(wt, RUN_TASK_FILE);
    if (now != NULL && strncmp(now, head, strlen(head)) == 0) {
        return true;
    }
    if (now != NULL) {
        shelve(wt, RUN_TASK_FILE, round_of(now));
    }
    shelf_path(RUN_TASK_FILE, a->round + 1, path, sizeof path);
    const char *kept = wt_read(wt, path);
    if (kept != NULL && strncmp(kept, head, strlen(head)) == 0) {
        snprintf(fresh, sizeof fresh, "%s", kept);
    } else {
        task_code(a, SIDE_COLONY, help, fresh, sizeof fresh);
    }
    snprintf(out->opened[0], sizeof out->opened[0], "%s", RUN_TASK_FILE);
    return wt_write(wt, RUN_TASK_FILE, fresh) == WT_OK;
}

bool run_files_sync(Worktree *wt, const Arena *a, CodeHelp help, RunFiles *out)
{
    bool ok = true;
    memset(out, 0, sizeof *out);
    for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) {
        ok = sync_module(wt, a, (Module)m, help, out) && ok;
    }
    return sync_task(wt, a, help, out) && ok;
}

/* --- the start ----------------------------------------------------------------------- */

static void restore(Worktree *wt, const char *file)
{
    const char *starter = run_starter_file(file);
    if (starter != NULL && wt_read(wt, file) == NULL) {
        wt_write(wt, file, starter);
    }
}

void run_files_unlock(Worktree *wt, const Arena *a, RunFiles *out)
{
    static BotProgram trial;
    restore(wt, "bot.c");
    for (int k = 0; k < UNLOCK_TRIES; k++) {
        trial.locked = bot_locks(a, SIDE_COLONY);
        if (bot_build(&trial, wt)) {
            break;
        }
        char file[WT_PATH_BYTES];
        snprintf(file, sizeof file, "%s", trial.result.diag.file);
        trial.locked = 0;
        if (file[0] == 0 || !bot_build(&trial, wt)) {
            break; /* a mistake like any other: the player mends it */
        }
        shelve(wt, file, 0);
        if (wt_read(wt, file) != NULL) {
            break;
        }
        snprintf(out->shelved, sizeof out->shelved, "%s", file);
        restore(wt, file);
    }
    bot_free(&trial);
}

bool run_file_pending(const char *text)
{
    return text != NULL && strstr(text, "TODO") != NULL;
}
