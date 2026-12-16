/* Commands over the whole project: its versions, its tests, and trading
 * it with other players. */
#include "shell/command.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "arena/bot_tests.h"
#include "core/battles.h"
#include "core/i18n.h"
#include "core/line_diff.h"
#include "core/saves.h"

/* --- versions --------------------------------------------------------------------- */

/* Keeps the project as it is now. Says so only if asked to. */
static bool keep(Call *c, const char *note, bool quiet)
{
    int number = history_add(project_history(c->project), c->wt, note, (long long)time(NULL));
    if (number < 0 || (number > 0 && !project_save_history(c->project))) {
        shell_say(c, tr(S_VC_NOT_KEPT), TONE_ERROR);
        return false;
    }
    if (number > 0) {
        shell_sayf(c, TONE_GOOD, tr(S_VC_KEPT), number);
    } else if (!quiet) {
        shell_say(c, tr(S_VC_SAME), TONE_FOLDER);
    }
    return true;
}

WtError cmd_commit(Call *c)
{
    keep(c, c->rest, false);
    return WT_OK;
}

WtError cmd_log(Call *c)
{
    const Versions *h = project_history(c->project);
    for (int i = h->count - 1; i >= 0; i--) {
        const Version *v = &h->at[i];
        time_t when = (time_t)v->when;
        struct tm *local = localtime(&when);
        char date[32] = "";
        if (local != NULL) {
            strftime(date, sizeof date, tr(S_SV_DATE), local);
        }
        shell_sayf(c, TONE_PLAIN, "%3d  %s  %s", v->number, date, v->note);
    }
    shell_say(c, tr(h->count > 0 ? S_VC_LOG_HINT : S_VC_EMPTY), TONE_FOLDER);
    return WT_OK;
}

/* The version an argument names. NULL, with the reason said, if none. */
static const Version *version_of(Call *c, const char *arg)
{
    const Version *v = history_find(project_history(c->project), atoi(arg));
    if (v == NULL) {
        shell_say(c, tr(project_history(c->project)->count > 0 ? S_VC_NO_VERSION : S_VC_EMPTY), TONE_ERROR);
    }
    return v;
}

typedef struct {
    const Call *call;
    int room;       /* lines still to show */
    int hidden;
} DiffPrinter;

static void print_change(void *ctx, char sign, int line, const char *text, int len)
{
    DiffPrinter *p = ctx;
    if (p->room-- <= 0) {
        p->hidden++;
        return;
    }
    shell_sayf(p->call, sign == '+' ? TONE_GOOD : TONE_ERROR, "%c%4d  %.*s", sign, line, len, text);
}

static void diff_file(DiffPrinter *p, const char *path, const char *before, const char *after)
{
    if (before != NULL && after != NULL && strcmp(before, after) == 0) {
        return;
    }
    LineDiff d = line_diff(before != NULL ? before : "", after != NULL ? after : "", NULL, NULL);
    shell_sayf(p->call, TONE_FOLDER, "%s  +%d -%d%s%s", path, d.added, d.removed, before != NULL && after != NULL ? "" : "  ",
               before == NULL ? tr(S_VC_NEW_FILE) : after == NULL ? tr(S_VC_GONE_FILE) : "");
    if (after != NULL) {
        line_diff(before != NULL ? before : "", after, print_change, p);
    }
}

WtError cmd_diff(Call *c)
{
    const Version *v = version_of(c, c->args[0]);
    Worktree old;
    wt_init(&old);
    if (v == NULL || !history_read(v, &old)) {
        return WT_OK;
    }
    DiffPrinter p = {c, c->sh->height - 4, 0};
    bool changed = wt_serialize(&old, NULL, 0) != wt_serialize(c->wt, NULL, 0);
    for (int i = 0; i < old.count; i++) {
        const WtNode *n = &old.nodes[i];
        const char *now = wt_read(c->wt, n->path);
        changed = changed || (!n->is_dir && (now == NULL || strcmp(now, n->text) != 0));
        if (!n->is_dir) {
            diff_file(&p, n->path, n->text, now);
        }
    }
    for (int i = 0; i < c->wt->count; i++) {
        const WtNode *n = &c->wt->nodes[i];
        if (!n->is_dir && wt_read(&old, n->path) == NULL) {
            diff_file(&p, n->path, NULL, n->text);
        }
    }
    if (p.hidden > 0) {
        shell_sayf(c, TONE_FOLDER, tr(S_VC_MORE), p.hidden);
    } else if (!changed) {
        shell_sayf(c, TONE_FOLDER, tr(S_VC_NO_CHANGE), v->number);
    }
    wt_free(&old);
    return WT_OK;
}

/* Puts another project in the place of this one, which stays in the
 * versions. */
static bool replace_project(Call *c, Worktree *with, const char *note)
{
    if (!keep(c, note, true)) {
        return false; /* nothing is replaced without a way back */
    }
    wt_free(c->wt);
    *c->wt = *with;
    c->sh->cwd[0] = 0; /* the folder may be gone */
    return true;
}

WtError cmd_restore(Call *c)
{
    const Version *v = version_of(c, c->args[0]);
    Worktree old;
    char note[HISTORY_NOTE_BYTES];
    wt_init(&old);
    if (v == NULL || !history_read(v, &old)) {
        return WT_OK;
    }
    int number = v->number; /* keeping the present may push v out */
    snprintf(note, sizeof note, tr(S_VC_BEFORE_RESTORE), number);
    if (replace_project(c, &old, note)) {
        shell_sayf(c, TONE_GOOD, tr(S_VC_RESTORED), number);
    } else {
        wt_free(&old);
    }
    return WT_OK;
}

/* --- trading ---------------------------------------------------------------------------- */

/* trocas/name.wt. False, with the reason said. */
static bool shared_path(Call *c, char *out, size_t size)
{
    const char *name = c->args[0];
    size_t n = strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_");
    if (name[n] != 0 || n == 0 || n > WT_NAME_MAX) {
        shell_say(c, tr(S_VC_BAD_NAME), TONE_ERROR);
        return false;
    }
    if (!saves_shared_path(name, out, size)) {
        shell_say(c, tr(S_VC_NO_FOLDER), TONE_ERROR);
        return false;
    }
    return true;
}

WtError cmd_export(Call *c)
{
    char path[SAVE_PATH_BYTES];
    if (shared_path(c, path, sizeof path)) {
        bool ok = wt_save(c->wt, path);
        shell_sayf(c, ok ? TONE_GOOD : TONE_ERROR, tr(ok ? S_VC_EXPORTED : S_VC_NOT_WRITTEN), ok ? c->args[0] : path);
        if (ok) {
            shell_say(c, path, TONE_PLAIN);
        }
    }
    return WT_OK;
}

static bool read_shared(Call *c, Worktree *out)
{
    char path[SAVE_PATH_BYTES];
    if (!shared_path(c, path, sizeof path)) {
        return false;
    }
    if (!wt_load(out, path)) {
        shell_sayf(c, TONE_ERROR, tr(S_VC_NOT_READ), path);
        return false;
    }
    return true;
}

WtError cmd_import(Call *c)
{
    Worktree in;
    char note[HISTORY_NOTE_BYTES];
    wt_init(&in);
    if (!read_shared(c, &in)) {
        return WT_OK;
    }
    snprintf(note, sizeof note, tr(S_VC_BEFORE_IMPORT), c->args[0]);
    if (replace_project(c, &in, note)) {
        shell_sayf(c, TONE_GOOD, tr(S_VC_IMPORTED), c->args[0]);
    } else {
        wt_free(&in);
    }
    return WT_OK;
}

/* The project of another player becomes the next battle's foe. */
WtError cmd_challenge(Call *c)
{
    Worktree in;
    wt_init(&in);
    if (read_shared(c, &in)) {
        bool ok = battle_invite(battles(), &in, c->args[0]);
        shell_sayf(c, ok ? TONE_GOOD : TONE_ERROR, tr(ok ? S_VC_CHALLENGED : S_VC_NOT_WRITTEN), c->args[0]);
    }
    wt_free(&in);
    return WT_OK;
}

/* --- tests --------------------------------------------------------------------------------- */

WtError cmd_test(Call *c)
{
    static BotTests run; /* large */
    char line[VM_MSG_BYTES + 96];
    bot_tests_run(c->wt, &run);
    if (!run.built) {
        vm_format_diag(&run.error, "arena", line, sizeof line);
        shell_say(c, line, TONE_ERROR);
        return WT_OK;
    }
    if (run.count == 0) {
        shell_say(c, tr(S_VC_NO_TESTS), TONE_FOLDER);
        return WT_OK;
    }
    for (int i = 0; i < run.count; i++) {
        const BotTest *t = &run.at[i];
        shell_sayf(c, t->passed ? TONE_GOOD : TONE_ERROR, "%s %s", t->passed ? "ok  " : tr(S_VC_FAILED), t->name);
        if (!t->passed) {
            vm_format_diag(&t->why, "arena", line, sizeof line);
            shell_sayf(c, TONE_PLAIN, "     %s", line);
        }
    }
    shell_sayf(c, run.passed == run.count ? TONE_GOOD : TONE_ERROR, tr(S_VC_TESTS), run.passed, run.count);
    return WT_OK;
}
