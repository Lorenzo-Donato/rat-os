#include "core/project.h"

#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "core/files.h"
#include "core/progress.h"
#include "core/saves.h"
#include "core/starters.h"

static Project arena_project;

static void set_aside(const char *path)
{
    char bad[sizeof arena_project.path + 8];
    if (snprintf(bad, sizeof bad, "%s.bad", path) < (int)sizeof bad) {
        remove(bad);
        rename(path, bad);
    }
}

Project *project_arena(void)
{
    Project *p = &arena_project;
    if (p->loaded) {
        return p;
    }
    wt_init(&p->wt);
    p->from_backup = p->lost = false;
    char name[64];
    int field = progress()->field;
    field_file_name(field, name, sizeof name);
    if (!save_file_path(name, p->path, sizeof p->path)) {
        p->path[0] = 0;
    } else if (!wt_load(&p->wt, p->path)) {
        p->from_backup = wt_load_or_backup(&p->wt, p->path);
        p->lost = !p->from_backup && file_exists(p->path);
        if (p->lost) {
            set_aside(p->path); /* the next save must not write over what is left of it */
        }
    }
    const WtNode *bot = wt_find(&p->wt, "bot.c") >= 0 ? &p->wt.nodes[wt_find(&p->wt, "bot.c")] : NULL;
    if (p->wt.count == 0 || (bot != NULL && !bot->is_dir && starter_outdated(bot->text))) {
        field_starter_project(field, &p->wt);
    }
    p->loaded = true;
    return p;
}

bool project_save(Project *p)
{
    if (!p->loaded || p->path[0] == 0) {
        return true;
    }
    return wt_save(&p->wt, p->path);
}

/* "arena.wt" keeps its versions in "arena.hist"; see field_history_name. */
static bool history_path(const Project *p, char *out, size_t size)
{
    size_t n = strlen(p->path);
    return n > 3 && snprintf(out, size, "%.*s.hist", (int)(n - 3), p->path) < (int)size;
}

Versions *project_history(Project *p)
{
    char path[sizeof p->path + 8];
    if (!p->history_loaded) {
        history_init(&p->history);
        p->history_loaded = true;
        if (history_path(p, path, sizeof path)) {
            history_load(&p->history, path);
        }
    }
    return &p->history;
}

bool project_save_history(Project *p)
{
    char path[sizeof p->path + 8];
    return !history_path(p, path, sizeof path) || history_save(project_history(p), path);
}

void project_forget(void)
{
    if (arena_project.history_loaded) {
        history_free(&arena_project.history);
        arena_project.history_loaded = false;
    }
    if (arena_project.loaded) {
        wt_free(&arena_project.wt);
        arena_project.loaded = false;
    }
}
