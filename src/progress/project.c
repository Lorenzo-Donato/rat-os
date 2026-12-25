#include "progress/project.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "arena/fields.h"
#include "core/i18n.h"
#include "core/files.h"
#include "progress/progress.h"
#include "core/saves.h"
#include "core/starters.h"
#include "story/story.h"

static Project arena_project;

static void set_aside(const char *path)
{
    char bad[sizeof arena_project.path + 12];
    for (int i = 0; i < 10; i++) {
        int n = i == 0 ? snprintf(bad, sizeof bad, "%s.bad", path)
                       : snprintf(bad, sizeof bad, "%s.bad.%d", path, i);
        if (n >= (int)sizeof bad) {
            return;
        }
        if (!file_exists(bad) || i == 9) {
            if (i == 9) remove(bad);
            rename(path, bad);
            return;
        }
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
    int chap = story_active();
    int field = progress()->field;
    if (chap >= 0) {
        story_file_name(chap, name, sizeof name);
    } else {
        field_file_name(field, name, sizeof name);
    }
    if (!save_file_path(name, p->path, sizeof p->path)) {
        p->path[0] = 0;
    } else if (!wt_load(&p->wt, p->path)) {
        p->from_backup = wt_load_or_backup(&p->wt, p->path);
        if (p->from_backup) {
            saves_note_recovery();
        }
        p->lost = !p->from_backup && file_exists(p->path);
        if (p->lost) {
            set_aside(p->path); /* the next save must not write over what is left of it */
        }
    }
    const WtNode *bot = wt_find(&p->wt, "bot.c") >= 0 ? &p->wt.nodes[wt_find(&p->wt, "bot.c")] : NULL;
    if (p->wt.count == 0 || (bot != NULL && !bot->is_dir && starter_outdated(bot->text))) {
        if (chap >= 0) {
            story_starter_project(chap, &p->wt);
        } else {
            field_starter_project(field, &p->wt);
        }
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

/* Rebuild the candidate from the recovery snapshot so an I/O failure
 * cannot replace even part of the current worktree. */
int project_put_back(Project *p, const char *path, const char *starter)
{
    const char *current = wt_read(&p->wt, path);
    if (!p->loaded) return -1;
    if (current && strcmp(current, starter) == 0) return 0;
    char message[WT_PATH_BYTES + 60];
    snprintf(message, sizeof message, tr(S_AR_BEFORE_FILE), path);
    Versions *h = project_history(p);
    if (history_add(h, &p->wt, message, (long long)time(NULL)) < 0 ||
        !project_save_history(p)) return -1;
    const Version *v = history_find(h, 0);
    Worktree candidate;
    wt_init(&candidate);
    if (!v || !history_read(v, &candidate) || wt_write(&candidate, path, starter) != WT_OK ||
        (p->path[0] && !wt_save(&candidate, p->path))) {
        wt_free(&candidate);
        return -1;
    }
    wt_free(&p->wt);
    p->wt = candidate;
    return v->number;
}

bool project_given(int field, const char *path, char *out, size_t size)
{
    const int chap = story_active();
    if (chap < 0 && (field < 0 || field >= field_total())) return false;
    Worktree initial;
    wt_init(&initial);
    if (chap >= 0) story_starter_project(chap, &initial);
    else field_starter_project(field, &initial);
    const char *starter = wt_read(&initial, path);
    if (starter) snprintf(out, size, "%s", starter);
    wt_free(&initial);
    return starter != NULL;
}

int project_restart_field(Project *p, int field)
{
    int chap = story_active();
    if (!p->loaded) return -1;
    if (chap < 0 && (field < 0 || field >= field_count())) return -1;
    const char *starter = chap >= 0 ? story_at(chap)->starter : field_starter(field);
    const char *current = wt_read(&p->wt, "bot.c");
    if (chap < 0 && p->wt.count == 1 && current && strcmp(current, starter) == 0) {
        return project_save(p) ? 0 : -1;
    }
    Worktree fresh;
    wt_init(&fresh);
    if (chap >= 0) story_starter_project(chap, &fresh);
    else field_starter_project(field, &fresh);
    if (!wt_read(&fresh, "bot.c")) return -1;
    Versions *h = project_history(p);
    if (history_add(h, &p->wt, tr(S_AR_BEFORE_RESET), (long long)time(NULL)) < 0 ||
        !project_save_history(p) || (p->path[0] && !wt_save(&fresh, p->path))) {
        wt_free(&fresh);
        return -1;
    }
    wt_free(&p->wt);
    p->wt = fresh;
    return h->last;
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
