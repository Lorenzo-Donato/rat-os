#include "arena/run_files.h"

#include <stdio.h>
#include <string.h>

#include "core/i18n.h"

enum { UNLOCK_TRIES = 12 };

static char fresh[WT_FILE_MAX];

/* The game's language may have changed since a file came: what is the
 * same file in the other one is not something the player wrote. */
typedef bool (*SameFn)(const char *text, const void *of);

static bool in_either_language(SameFn same, const char *text, const void *of)
{
    const Lang mine = i18n_lang();
    bool found = false;
    for (int lang = 0; lang < LANG_COUNT && !found; lang++) {
        i18n_set_lang((Lang)lang);
        found = same(text, of);
    }
    i18n_set_lang(mine);
    return found;
}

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

typedef struct {
    Module m;
    CodeHelp help;
} ModuleFile;

static bool same_module(const char *text, const void *of)
{
    const ModuleFile *f = of;
    module_code(f->m, f->help, fresh, sizeof fresh);
    return strcmp(text, fresh) == 0;
}

static bool sync_module(Worktree *wt, const Arena *a, Module m, CodeHelp help, RunFiles *out)
{
    char path[WT_PATH_BYTES + 16];
    const char *file = module_file(m);
    const char *now = wt_read(wt, file);
    const bool owned = module_owned(a, SIDE_COLONY, m);
    if (owned == (now != NULL)) {
        return true;
    }
    if (!owned) {
        if (in_either_language(same_module, now, &(ModuleFile){m, help})) {
            wt_remove(wt, file, false); /* nobody touched it */
        } else {
            shelve(wt, file, 0);
        }
        return true;
    }
    shelf_path(file, 0, path, sizeof path);
    const char *kept = wt_read(wt, path);
    module_code(m, help, fresh, sizeof fresh);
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

/* The file is for this round's task, whatever was written in it. */
static bool same_task(const char *text, const void *of)
{
    task_code(of, SIDE_COLONY, CODE_BARE, fresh, sizeof fresh);
    return strncmp(text, fresh, head_of(fresh)) == 0;
}

static bool sync_task(Worktree *wt, const Arena *a, CodeHelp help, RunFiles *out)
{
    char path[WT_PATH_BYTES + 16];
    const char *now = wt_read(wt, RUN_TASK_FILE);
    if (now != NULL && in_either_language(same_task, now, a)) {
        return true;
    }
    if (now != NULL) {
        shelve(wt, RUN_TASK_FILE, round_of(now));
    }
    shelf_path(RUN_TASK_FILE, a->round + 1, path, sizeof path);
    const char *kept = wt_read(wt, path);
    if (kept != NULL && in_either_language(same_task, kept, a)) {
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

static bool same_starter(const char *text, const void *of)
{
    return strcmp(text, run_starter_file(of)) == 0;
}

/* What nobody touched goes over to the language the game speaks now. */
static void translate(Worktree *wt, const char *file)
{
    const char *now = wt_read(wt, file);
    if (now != NULL && run_starter_file(file) != NULL && in_either_language(same_starter, now, file)) {
        wt_write(wt, file, run_starter_file(file));
    }
}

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
    static const char *const files[] = {"bot.c", "lib.h", "lib.c", "obras.c"};
    for (int i = 0; i < 4; i++) {
        translate(wt, files[i]);
    }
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

/* --- what is left to write ------------------------------------------------------------ */

enum { UNDER_BYTES = 160, UNDER_LINES = 2 };

/* A line's code, without its comment nor the blanks around it. */
static size_t code_of(const char *line, const char **from)
{
    const size_t n = strcspn(line, "\n");
    size_t end = 0;
    while (end < n && strncmp(line + end, "//", 2) != 0) {
        end++;
    }
    size_t start = strspn(line, " \t");
    start = start < end ? start : end;
    while (end > start && (line[end - 1] == ' ' || line[end - 1] == '\t')) {
        end--;
    }
    *from = line + start;
    return end - start;
}

/* The next TODO at or after text, and the code it is about: what is left
 * of its own line and after. Returns where to look for another, or NULL. */
static const char *next_todo(const char *text, char under[UNDER_BYTES])
{
    const char *todo = strstr(text, "TODO");
    if (todo == NULL) {
        return NULL;
    }
    const char *line = todo;
    while (line > text && line[-1] != '\n') {
        line--;
    }
    size_t used = 0;
    under[0] = 0;
    for (int kept = 0; kept < UNDER_LINES && *line != 0;) {
        const char *code;
        const size_t n = code_of(line, &code);
        if (n > 0 && used + n + 2 < UNDER_BYTES) {
            used += (size_t)snprintf(under + used, UNDER_BYTES - used, "%.*s\n", (int)n, code);
            kept++;
        }
        line += strcspn(line, "\n");
        line += *line == '\n';
    }
    return todo + 4;
}

static bool asks(const char *given, const char *under)
{
    char same[UNDER_BYTES];
    for (const char *at = next_todo(given, same); at != NULL; at = next_todo(at, same)) {
        if (strcmp(same, under) == 0) {
            return true;
        }
    }
    return false;
}

/* The file as it came. */
static const char *as_given(const Arena *a, CodeHelp help, const char *file)
{
    if (strcmp(file, RUN_TASK_FILE) == 0) {
        task_code(a, SIDE_COLONY, help, fresh, sizeof fresh);
        return fresh;
    }
    for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) {
        if (strcmp(file, module_file((Module)m)) == 0) {
            module_code((Module)m, help, fresh, sizeof fresh);
            return fresh;
        }
    }
    return run_starter_file(file);
}

bool run_file_pending(const char *text, const Arena *a, CodeHelp help, const char *file)
{
    char under[UNDER_BYTES];
    const char *given = as_given(a, help, file);
    if (text == NULL || given == NULL) {
        return false;
    }
    for (const char *at = next_todo(text, under); at != NULL; at = next_todo(at, under)) {
        if (under[0] != '#' && asks(given, under)) { /* over the #include it is an idea, not a gap */
            return true;
        }
    }
    return false;
}
