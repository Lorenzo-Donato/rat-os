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
    char bad[600];
    snprintf(bad, sizeof bad, "%s.bad", path);
    remove(bad);
    rename(path, bad);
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

void project_forget(void)
{
    if (arena_project.loaded) {
        wt_free(&arena_project.wt);
        arena_project.loaded = false;
    }
}
