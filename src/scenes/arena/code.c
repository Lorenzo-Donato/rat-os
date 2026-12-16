#include "scenes/arena/code.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "scenes/arena/ui.h"

typedef enum { PROMPT_NONE, PROMPT_NEW_FILE, PROMPT_NEW_DIR, PROMPT_MOVE, PROMPT_FIND, PROMPT_DELETE } PromptKind;

enum { TREE_W = 26, BUILD_H = 7 };

typedef struct {
    PromptKind kind;
    char text[WT_PATH_BYTES];
} Prompt;

typedef struct {
    bool tree_focus;
    int tree_sel;
    char find_text[64];
} CodeView;

static CodeView code;
static Prompt prompt;

/* --- files ------------------------------------------------------------------ */

static const WtNode *selected(const Worktree *wt)
{
    return code.tree_sel >= 0 && code.tree_sel < wt->count ? &wt->nodes[code.tree_sel] : NULL;
}

static bool in_tree(ArenaSession *s)
{
    return code.tree_focus || tabs_current(&s->tabs) == NULL;
}

void code_open(ArenaSession *s, const char *path)
{
    TabOpen got = tabs_open(&s->tabs, &s->project->wt, path);
    if (got == TAB_OPENED) {
        code.tree_focus = false;
    } else if (got == TAB_NO_ROOM) {
        session_say(s, "%s", tr(S_AR_TABS_FULL));
    }
}

static void go_to_error(ArenaSession *s)
{
    const VmDiag *d = &s->bot.result.diag;
    if (s->bot.ok || d->file[0] == 0) {
        session_say(s, "%s", tr(S_AR_NO_ERROR));
        return;
    }
    code_open(s, d->file);
    int i = tabs_find(&s->tabs, d->file);
    if (i < 0) {
        return;
    }
    tab_go_to(&s->tabs.at[i], d->line, d->col);
    char line[VM_MSG_BYTES + 96];
    vm_format_diag(d, "arena", line, sizeof line);
    session_say(s, "%s", line);
}

/* The folder new files go into: the selected folder, or the folder of
 * the selected file. */
static void selected_folder(const Worktree *wt, char *out, size_t size)
{
    const WtNode *n = selected(wt);
    snprintf(out, size, "%s", n != NULL ? n->path : "");
    if (n != NULL && !n->is_dir) {
        char *slash = strrchr(out, '/');
        *(slash != NULL ? slash : out) = 0;
    }
}

/* --- prompts ---------------------------------------------------------------- */

static void prompt_start(PromptKind kind, const char *initial)
{
    prompt.kind = kind;
    snprintf(prompt.text, sizeof prompt.text, "%s", initial);
    key_discard_text(); /* the key that opened it must not be typed into it */
}

bool code_prompt_open(void)
{
    return prompt.kind != PROMPT_NONE;
}

static void find_next(ArenaSession *s)
{
    Tab *t = tabs_current(&s->tabs);
    if (t != NULL && code.find_text[0] != 0 && !tab_find_next(t, code.find_text)) {
        session_say(s, tr(S_AR_NOT_FOUND), code.find_text);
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
    const WtNode *n = selected(wt);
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
        selected_folder(wt, folder, sizeof folder);
    }
    WtError e = wt_resolve(folder, prompt.text, path, sizeof path);
    if (e == WT_OK && path[0] == 0) {
        e = WT_BAD_PATH;
    }
    if (e == WT_OK) {
        e = kind == PROMPT_NEW_FILE ? create_file(s, path)
          : kind == PROMPT_NEW_DIR ? wt_mkdir(wt, path)
                                   : move_selected(s, path);
    }
    if (e != WT_OK) {
        session_say(s, "%s: %s", prompt.text, wt_error_text(e));
        return;
    }
    code.tree_sel = wt_find(wt, path);
    project_save(s->project);
    session_say(s, "%s", path);
}

static void prompt_finish(ArenaSession *s)
{
    PromptKind kind = prompt.kind;
    prompt.kind = PROMPT_NONE;
    if (kind == PROMPT_FIND) {
        snprintf(code.find_text, sizeof code.find_text, "%s", prompt.text);
        find_next(s);
    } else if (prompt.text[0] != 0) {
        apply_path_prompt(s, kind);
    }
}

static void delete_selected(ArenaSession *s)
{
    Worktree *wt = &s->project->wt;
    const WtNode *n = selected(wt);
    if (n == NULL) {
        return;
    }
    char path[WT_PATH_BYTES];
    snprintf(path, sizeof path, "%s", n->path);
    WtError e = wt_remove(wt, path, true);
    if (e == WT_OK) {
        tabs_retarget(&s->tabs, path, NULL);
        if (code.tree_sel >= wt->count) {
            code.tree_sel = wt->count - 1;
        }
        project_save(s->project);
    }
    session_say(s, "%s: %s", path, e == WT_OK ? "ok" : wt_error_text(e));
}

/* Any key answers; only yes deletes. */
static void confirm_delete_input(ArenaSession *s)
{
    int ch = GetCharPressed();
    if (ch == 0) {
        return;
    }
    prompt.kind = PROMPT_NONE;
    if (ch == 's' || ch == 'S' || ch == 'y' || ch == 'Y') {
        delete_selected(s);
    }
}

void code_prompt_input(ArenaSession *s)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        prompt.kind = PROMPT_NONE;
        return;
    }
    if (prompt.kind == PROMPT_DELETE) {
        confirm_delete_input(s);
        return;
    }
    int ch;
    while ((ch = GetCharPressed()) != 0) {
        size_t len = strlen(prompt.text);
        if (ch >= 32 && ch < 127 && len + 1 < sizeof prompt.text) {
            prompt.text[len] = (char)ch;
            prompt.text[len + 1] = 0;
        }
    }
    size_t len = strlen(prompt.text);
    if (key_hit(KEY_BACKSPACE) && len > 0) {
        prompt.text[len - 1] = 0;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        prompt_finish(s);
    }
}

/* --- input ------------------------------------------------------------------ */

static void tree_input(ArenaSession *s)
{
    const Worktree *wt = &s->project->wt;
    if (key_hit(KEY_UP) && code.tree_sel > 0) {
        code.tree_sel--;
    }
    if (key_hit(KEY_DOWN) && code.tree_sel < wt->count - 1) {
        code.tree_sel++;
    }
    const WtNode *n = selected(wt);
    if (IsKeyPressed(KEY_ENTER) && n != NULL && !n->is_dir) {
        code_open(s, n->path);
    }
    if (IsKeyPressed(KEY_N)) {
        prompt_start(PROMPT_NEW_FILE, "");
    } else if (IsKeyPressed(KEY_D)) {
        prompt_start(PROMPT_NEW_DIR, "");
    } else if (IsKeyPressed(KEY_R) && n != NULL) {
        prompt_start(PROMPT_MOVE, n->path);
    } else if (IsKeyPressed(KEY_DELETE) && n != NULL) {
        prompt_start(PROMPT_DELETE, "");
    }
    key_discard_text();
}

/* Ctrl shortcuts of the editor. Returns true if one was used. */
static bool tab_shortcuts(ArenaSession *s)
{
    if (!key_ctrl()) {
        return false;
    }
    if (IsKeyPressed(KEY_W)) {
        session_sync(s);
        tabs_close_current(&s->tabs);
        code.tree_focus = tabs_current(&s->tabs) == NULL;
    } else if (IsKeyPressed(KEY_TAB)) {
        tabs_next(&s->tabs);
    } else if (IsKeyPressed(KEY_F)) {
        prompt_start(PROMPT_FIND, code.find_text);
    } else if (IsKeyPressed(KEY_G)) {
        find_next(s);
    } else {
        return false;
    }
    return true;
}

static void editor_input(ArenaSession *s, App *app)
{
    if (tab_shortcuts(s)) {
        return;
    }
    EditorView *ed = &tabs_current(&s->tabs)->ed;
    int rows = SCREEN_ROWS - 2 - BUILD_H - 1;
    if (key_hit(KEY_PAGE_UP)) {
        editor_view_page(ed, rows, -1);
    }
    if (key_hit(KEY_PAGE_DOWN)) {
        editor_view_page(ed, rows, 1);
    }
    editor_view_input(ed, app);
}

void code_input(ArenaSession *s, App *app)
{
    if (key_ctrl() && IsKeyPressed(KEY_T)) {
        code.tree_focus = !in_tree(s) || tabs_current(&s->tabs) == NULL;
    } else if (IsKeyPressed(KEY_F6)) {
        go_to_error(s);
    } else if (key_ctrl() && IsKeyPressed(KEY_S)) {
        session_save(s, false);
    } else if (in_tree(s)) {
        code.tree_focus = true;
        tree_input(s);
    } else {
        editor_input(s, app);
    }
}

/* --- drawing ---------------------------------------------------------------- */

static void draw_tree(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    int h = SCREEN_ROWS - 2 - 1;
    Style frame = code.tree_focus ? st[ST_FRAME] : st[ST_DIM];
    grid_window(g, 0, 1, TREE_W, h, tr(S_AR_WIN_TREE), BOX_SINGLE, frame);
    const Worktree *wt = &s->project->wt;
    int rows = h - 2;
    int top = code.tree_sel >= rows ? code.tree_sel - rows + 1 : 0;
    for (int i = top; i < wt->count && i - top < rows; i++) {
        const WtNode *n = &wt->nodes[i];
        char line[80];
        int depth = wt_depth(n->path);
        snprintf(line, sizeof line, "%*s%s%s", depth * 2, "", wt_basename(n->path), n->is_dir ? "/" : "");
        bool open = tabs_find(&s->tabs, n->path) >= 0;
        Style row = i == code.tree_sel && code.tree_focus ? st[ST_SEL]
                : n->is_dir ? st[ST_WARM]
                : open ? st[ST_TEXT]
                       : st[ST_FRAME];
        grid_print_n(g, 2, 2 + (i - top), line, TREE_W - 4, row);
    }
    char usage[48];
    snprintf(usage, sizeof usage, "%d/%d · %zuK", wt->count, WT_MAX_NODES, (wt->total + 1023) / 1024);
    grid_print_n(g, 2, h, usage, TREE_W - 4, st[ST_DIM]);
}

/* The names the editor highlights: functions, constants and callbacks. */
static int api_words(const char *const **words)
{
    static const char *list[64];
    static int n;
    const int max = (int)(sizeof list / sizeof list[0]);
    if (n == 0) {
        for (int i = 0; i < bot_api_count() && n < max; i++) {
            list[n++] = bot_api_name(i);
        }
        for (int i = 0; i < bot_const_count() && n < max; i++) {
            list[n++] = bot_const_name(i);
        }
        for (int i = 0; i < CB_COUNT && n < max; i++) {
            list[n++] = bot_callback_name((Callback)i);
        }
    }
    *words = list;
    return n;
}

static void draw_tab_bar(const TabSet *tabs, Grid *g, int x)
{
    const Style *st = arena_styles();
    for (int i = 0; i < MAX_TABS; i++) {
        const Tab *t = &tabs->at[i];
        if (!t->open) {
            continue;
        }
        char label[WT_PATH_BYTES + 4];
        snprintf(label, sizeof label, " %s%s ", wt_basename(t->path), t->ed.buf.dirty ? "*" : "");
        x += grid_print(g, x, 1, label, i == tabs->current ? st[ST_SEL] : st[ST_DIM]) + 1;
    }
}

static void draw_editor(Tab *t, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    if (t == NULL) {
        grid_window(g, x, y, w, h, "", BOX_SINGLE, st[ST_DIM]);
        grid_print_n(g, x + 2, y + 1, tr(S_AR_NO_FILE), w - 4, st[ST_DIM]);
        return;
    }
    char title[WT_PATH_BYTES + 8];
    snprintf(title, sizeof title, "%s%s", t->path, t->ed.buf.dirty ? " *" : "");
    const char *const *words;
    int word_count = api_words(&words);
    editor_view_follow(&t->ed, h - 2, w - 2 - EDITOR_GUTTER);
    editor_view_draw(&t->ed, g, x, y, w, h, title, !code.tree_focus, words, word_count);
}

void code_draw(ArenaSession *s, Grid *g)
{
    int x = TREE_W;
    int w = SCREEN_COLS - TREE_W;
    int y = 2;
    int h = SCREEN_ROWS - 2 - y - BUILD_H;
    draw_tree(s, g);
    draw_tab_bar(&s->tabs, g, x + 1);
    draw_editor(tabs_current(&s->tabs), g, x, y, w, h);
    arena_draw_build(s, g, x, y + h, w, BUILD_H);
}

StrId code_help(ArenaSession *s)
{
    return in_tree(s) ? S_AR_HELP_TREE : S_AR_HELP_CODE;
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
    if (prompt.kind == PROMPT_DELETE) {
        const WtNode *n = selected(&s->project->wt);
        snprintf(line, sizeof line, tr(S_AR_CONFIRM_DELETE), n != NULL ? n->path : "");
    } else {
        snprintf(line, sizeof line, "%s%s", tr(prompt_label(prompt.kind)), prompt.text);
    }
    int y = SCREEN_ROWS - 2;
    grid_hline(g, 0, y, SCREEN_COLS, ' ', st[ST_SEL]);
    int n = grid_print_n(g, 1, y, line, SCREEN_COLS - 3, st[ST_SEL]);
    if (prompt.kind != PROMPT_DELETE) {
        grid_put(g, 1 + n, y, 0x2588, style_of(PAL_BG, PAL_SIGNAL, ATTR_BLINK));
    }
}
