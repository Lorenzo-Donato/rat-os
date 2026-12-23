/* The session's project: saving it, building it and reading its files. */
#include "arena/fields.h"
#include "arena/rivals.h"
#include "arena/scenarios.h"
#include "core/battles.h"
#include "core/bench.h"
#include "core/conquest.h"
#include "core/difficulty.h"
#include "core/i18n.h"
#include "core/progress.h"
#include "core/story.h"
#include "core/trail.h"
#include "scenes/arena/director.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/session.h"
#include "scenes/arena/ui.h"

bool session_sync(ArenaSession *s)
{
    const Tab *failed = NULL;
    WtError e = tabs_sync(&s->tabs, &s->project->wt, &failed);
    if (e != WT_OK) {
        session_say(s, "%s: %s", failed->path, wt_error_text(e));
    }
    return e == WT_OK;
}

bool session_save(ArenaSession *s, bool quiet)
{
    s->unsaved = !session_sync(s);
    if (s->unsaved) {
        return false;
    }
    s->unsaved = !project_save(s->project);
    if (s->unsaved) {
        session_say(s, "%s", tr(S_AR_SAVE_FAIL));
        return false;
    }
    if (!quiet) {
        session_say(s, "%s", tr(S_AR_SAVED));
    }
    return true;
}

/* The modules the colony does not have: their words do not build. */
unsigned session_locks(const ArenaSession *s)
{
    return session_battle(s) ? bot_locks(s->replaying ? &s->present.arena : &s->match.arena, SIDE_COLONY) : 0;
}

bool session_check(const ArenaSession *s, BotProgram *trial)
{
    trial->locked = session_locks(s);
    return bot_build(trial, &s->project->wt);
}

bool session_solo(const ArenaSession *s)
{
    return session_battle(s) && s->battle.free && s->battle.sealed;
}

bool session_sealed(const ArenaSession *s)
{
    const Arena *now = s->replaying ? &s->present.arena : &s->match.arena;
    return session_solo(s) && now->turn > 0 && now->outcome == OUTCOME_RUNNING;
}

/* The match goes on with what it began with; this is for the next one. */
static bool build_for_later(ArenaSession *s)
{
    static BotProgram trial;
    const bool ok = session_check(s, &trial);
    s->mistake[0] = 0;
    if (ok) {
        session_say(s, "%s", tr(S_AU_BUILT_LATER));
    } else {
        char line[VM_MSG_BYTES + 96];
        vm_format_diag(&trial.result.diag, "arena", line, sizeof line);
        session_say(s, "%s", line);
    }
    bot_free(&trial);
    return ok;
}

bool session_build(ArenaSession *s)
{
    /* what cannot reach the project cannot be built: running the last
     * version instead would lie about what the code does */
    s->unsaved = !session_sync(s);
    if (s->unsaved) {
        return false;
    }
    s->unsaved = !project_save(s->project); /* the build is still right, and the bar says so */
    if (session_sealed(s)) {
        return build_for_later(s);
    }
    bool ok = session_check(s, &s->bot);
    s->build_number++;
    s->mistake[0] = 0;
    if (ok && (story_active() >= 0 ? !story_at(story_active())->is_battle : field_at(s->field)->lesson)) {
        session_restart(s, s->match.start.seed);
        session_say(s, tr(S_AR_LESSON_BUILD), s->build_number);
    } else if (ok) {
        session_say(s, tr(desk_run(s) ? S_RN_NEW_BUILD : S_AR_NEW_BUILD), s->build_number, s->match.arena.turn + 1);
    } else {
        char line[VM_MSG_BYTES + 96];
        vm_format_diag(&s->bot.result.diag, "arena", line, sizeof line);
        session_say(s, "%s", line);
    }
    return ok;
}

/* The text a file has now: in its tab, if it is open. */
static const char *current_text(const ArenaSession *s, const WtNode *n)
{
    static char text[WT_FILE_MAX + 1];
    int tab = tabs_find(&s->tabs, n->path);
    if (tab < 0) {
        return n->text;
    }
    buffer_get_text(&s->tabs.at[tab].ed.buf, text, sizeof text);
    return text;
}

const char *session_text(const ArenaSession *s, const char *path)
{
    const int i = wt_find(&s->project->wt, path);
    return i >= 0 && !s->project->wt.nodes[i].is_dir ? current_text(s, &s->project->wt.nodes[i]) : NULL;
}

bool session_stale(const ArenaSession *s)
{
    const Worktree *wt = &s->project->wt;
    uint64_t now = 0;
    for (int i = 0; i < wt->count; i++) {
        const WtNode *n = &wt->nodes[i];
        if (!n->is_dir && bot_is_source(n->path)) {
            now = bot_revision_add(now, n->path, current_text(s, n));
        }
    }
    return now != s->bot.revision;
}

bool session_refresh(ArenaSession *s)
{
    return session_sealed(s) || !session_stale(s) || session_build(s);
}
