#include "core/project.h"

#include <stdio.h>
#include <string.h>

#include "arena/scenarios.h"
#include "core/prefs.h"

static Project arena_project;

Project *project_arena(bool persist)
{
    Project *p = &arena_project;
    if (p->loaded) {
        return p;
    }
    wt_init(&p->wt);
    p->path[0] = 0;
    if (persist && data_file_path("arena.wt", p->path, sizeof p->path)) {
        if (!wt_load(&p->wt, p->path)) {
            p->from_backup = wt_load_or_backup(&p->wt, p->path);
        }
    }
    if (p->wt.count == 0) {
        arena_starter_project(&p->wt);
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
