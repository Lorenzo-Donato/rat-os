/* F2 Worktree: the prompts for a name, a search or a yes. */
#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "arena/run_files.h"
#include "battle/difficulty.h"
#include "scenes/arena/code.h"
#include "scenes/arena/code_parts.h"
#include "scenes/arena/ui.h"

static Prompt code_prompt;

/* The folder new files go into: the selected folder, or the folder of
 * the selected file. */
static void code_selected_folder(const Worktree *wt, char *out, size_t size)
{
    const WtNode *n = code_selected(wt);
    snprintf(out, size, "%s", n != NULL ? n->path : "");
    if (n != NULL && !n->is_dir) {
        char *slash = strrchr(out, '/');
        *(slash != NULL ? slash : out) = 0;
    }
}

/* --- prompts ---------------------------------------------------------------- */

void code_prompt_start(PromptKind kind, const char *initial)
{
    code_prompt.kind = kind;
    code_prompt.untouched = kind == PROMPT_FIND;
    snprintf(code_prompt.text, sizeof code_prompt.text, "%s", initial);
    key_discard_text(); /* the key that opened it must not be typed into it */
}

bool code_prompt_open(void)
{
    return code_prompt.kind != PROMPT_NONE;
}

void code_find_next(ArenaSession *s)
{
    Tab *t = tabs_current(&s->tabs);
    if (t != NULL && code_view.find_text[0] != 0 && !tab_find_next(t, code_view.find_text)) {
        session_say(s, tr(S_AR_NOT_FOUND), code_view.find_text);
    }
}

static WtError create_file(ArenaSession *s, const char *path)
{
    Worktree *wt = &s->project->wt;
    if (wt_find(wt, path) >= 0) {
        return WT_EXISTS;
    }
    WtError e = wt_touch(wt, path);
    if (e == WT_OK) {
        code_open(s, path);
    }
    return e;
}

static WtError move_selected(ArenaSession *s, const char *path)
{
    Worktree *wt = &s->project->wt;
    const WtNode *n = code_selected(wt);
    if (n == NULL) {
        return WT_NOT_FOUND;
    }
    char from[WT_PATH_BYTES];
    snprintf(from, sizeof from, "%s", n->path);
    session_sync(s);
    WtError e = wt_move(wt, from, path);
    if (e == WT_OK) {
        tabs_retarget(&s->tabs, from, path);
    }
    return e;
}

/* New file, new folder and move: they all end with a path. */
static void apply_path_prompt(ArenaSession *s, PromptKind kind)
{
    Worktree *wt = &s->project->wt;
    char folder[WT_PATH_BYTES] = "";
    char path[WT_PATH_BYTES];
    if (kind != PROMPT_MOVE) {
        code_selected_folder(wt, folder, sizeof folder);
    }
    WtError e = wt_resolve(folder, code_prompt.text, path, sizeof path);
    if (e == WT_OK && path[0] == 0) {
        e = WT_BAD_PATH;
    }
    if (e == WT_OK) {
        e = kind == PROMPT_NEW_FILE ? create_file(s, path)
          : kind == PROMPT_NEW_DIR ? wt_mkdir(wt, path)
                                   : move_selected(s, path);
    }
    if (e != WT_OK) {
        session_say(s, "%s: %s", code_prompt.text, wt_error_text(e));
        return;
    }
    code_view.tree_sel = wt_find(wt, path);
    project_save(s->project);
    session_say(s, "%s", path);
}

static void prompt_finish(ArenaSession *s)
{
    PromptKind kind = code_prompt.kind;
    code_prompt.kind = PROMPT_NONE;
    if (kind == PROMPT_FIND) {
        snprintf(code_view.find_text, sizeof code_view.find_text, "%s", code_prompt.text);
        code_find_next(s);
    } else if (code_prompt.text[0] != 0) {
        apply_path_prompt(s, kind);
    }
}

static void delete_selected(ArenaSession *s)
{
    Worktree *wt = &s->project->wt;
    const WtNode *n = code_selected(wt);
    if (n == NULL) {
        return;
    }
    char path[WT_PATH_BYTES];
    snprintf(path, sizeof path, "%s", n->path);
    WtError e = wt_remove(wt, path, true);
    if (e == WT_OK) {
        tabs_retarget(&s->tabs, path, NULL);
        if (code_view.tree_sel >= wt->count) {
            code_view.tree_sel = wt->count - 1;
        }
        project_save(s->project);
    }
    session_say(s, "%s: %s", path, e == WT_OK ? "ok" : wt_error_text(e));
}

/* The file as the game gave it, in the language of now. */
static bool given_file(const ArenaSession *s, const char *path, char *out, size_t size)
{
    return desk_run(s) ? run_file_given(&s->match.arena, level_rules(level_now())->code, path, i18n_lang(), out, size)
                       : project_given(s->field, path, out, size);
}

/* The text is another: what was marked on the old one no longer holds. */
static void forget_marks(ArenaSession *s, const char *path)
{
    int lines[BREAKS_MAX];
    const int count = breaks_in(&s->breaks, path, lines);
    for (int i = 0; i < count; i++) {
        breaks_toggle(&s->breaks, path, lines[i]);
    }
    code_view.unchecked = true;
    code_view.idle = 0.0;
    code_view.show_action = false;
    s->mistake[0] = 0;
}

static void restore_file(ArenaSession *s, const char *path)
{
    static char given[WT_FILE_MAX + 1];
    if (!given_file(s, path, given, sizeof given)) {
        session_say(s, tr(S_AR_FILE_YOURS), path);
        return;
    }
    if (!session_save(s, true)) return;
    const int version = project_put_back(s->project, path, given);
    if (version < 0) {
        session_say(s, "%s", tr(S_AR_RESET_FAIL));
        return;
    }
    if (version > 0) {
        tabs_reload(&s->tabs, &s->project->wt);
        forget_marks(s, path);
        if (s->desk.tried) desk_rehearsal_end(s);
    }
    code_open_task(s, path);
    if (version > 0) session_say(s, tr(S_AR_FILE_RESTORED), path, version);
    else session_say(s, tr(S_AR_FILE_UNCHANGED), path);
}

/* Only an explicit yes may replace or delete a file. */
static void confirm_file_input(ArenaSession *s)
{
    int ch = key_char();
    if (ch == 0) {
        return;
    }
    PromptKind kind = code_prompt.kind;
    code_prompt.kind = PROMPT_NONE;
    if (ch == 's' || ch == 'S' || ch == 'y' || ch == 'Y') {
        if (kind == PROMPT_RESTORE) restore_file(s, code_prompt.text);
        else delete_selected(s);
    }
}

void code_prompt_input(ArenaSession *s)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        code_prompt.kind = PROMPT_NONE;
        return;
    }
    if (code_prompt.kind == PROMPT_DELETE || code_prompt.kind == PROMPT_RESTORE) {
        confirm_file_input(s);
        return;
    }
    int ch;
    while ((ch = key_char()) != 0) {
        if (code_prompt.untouched) {
            code_prompt.text[0] = 0;
            code_prompt.untouched = false;
        }
        size_t len = strlen(code_prompt.text);
        if (ch >= 32 && ch < 127 && len + 1 < sizeof code_prompt.text) {
            code_prompt.text[len] = (char)ch;
            code_prompt.text[len + 1] = 0;
        }
    }
    size_t len = strlen(code_prompt.text);
    if (key_hit(KEY_BACKSPACE) && len > 0) {
        code_prompt.text[code_prompt.untouched ? 0 : len - 1] = 0;
        code_prompt.untouched = false;
    }
    if (key_enter()) {
        prompt_finish(s);
    }
}

static StrId prompt_label(PromptKind kind)
{
    switch (kind) {
    case PROMPT_NEW_FILE: return S_AR_PROMPT_NEW_FILE;
    case PROMPT_NEW_DIR: return S_AR_PROMPT_NEW_DIR;
    case PROMPT_MOVE: return S_AR_PROMPT_MOVE;
    default: return S_AR_PROMPT_FIND;
    }
}

void code_prompt_draw(const ArenaSession *s, Grid *g)
{
    if (!code_prompt_open()) {
        return;
    }
    const Style *st = arena_styles();
    char line[160];
    if (code_prompt.kind == PROMPT_RESTORE) {
        snprintf(line, sizeof line, tr(S_AR_CONFIRM_FILE), code_prompt.text);
    } else if (code_prompt.kind == PROMPT_DELETE) {
        const WtNode *n = code_selected(&s->project->wt);
        snprintf(line, sizeof line, tr(S_AR_CONFIRM_DELETE), n != NULL ? n->path : "");
    } else {
        snprintf(line, sizeof line, "%s%s", tr(prompt_label(code_prompt.kind)), code_prompt.text);
    }
    int y = g->rows - 2;
    grid_hline(g, 0, y, g->cols, ' ', st[ST_SEL]);
    int n = grid_print_n(g, 1, y, line, g->cols - 3, st[ST_SEL]);
    if (code_prompt.kind != PROMPT_DELETE && code_prompt.kind != PROMPT_RESTORE) {
        grid_put(g, 1 + n, y, 0x2588, style_of(PAL_BG, PAL_SIGNAL, ATTR_BLINK));
    }
}
