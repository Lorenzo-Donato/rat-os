#include "scenes/arena/code.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "arena/api_words.h"
#include "arena/bot_tests.h"
#include "arena/round_words.h"
#include "arena/run_code.h"
#include "arena/word_help.h"
#include "core/complete.h"
#include "scenes/arena/board.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/side_panels.h"
#include "scenes/arena/ui.h"
#include "scenes/split.h"

typedef enum { PROMPT_NONE, PROMPT_NEW_FILE, PROMPT_NEW_DIR, PROMPT_MOVE, PROMPT_FIND, PROMPT_DELETE } PromptKind;

enum { TREE_W = BOARD_W, BUILD_H = 7 };
#define CHECK_AFTER 0.8   /* seconds without typing */

static SplitDrag code_tree_split;
static SplitDrag code_build_split;

static int code_left_w(const Grid *g)
{
    int max_w = g->cols - 42;
    if (max_w < 20) max_w = 20;
    return split_resolve(&code_tree_split, TREE_W, 20, max_w);
}

static int code_build_h(const ArenaSession *s)
{
    int max_h = s->bottom - 10;
    if (max_h < 4) max_h = 4;
    if (max_h > 14) max_h = 14;
    return split_resolve(&code_build_split, BUILD_H, 4, max_h);
}

typedef struct {
    PromptKind kind;
    char text[WT_PATH_BYTES];
    bool untouched; /* the last search: typing replaces it whole */
} Prompt;

typedef struct {
    bool tree_focus;
    bool alone;          /* focus: the editor takes the whole screen */
    int tree_sel;
    char find_text[64];
    bool unchecked;      /* the text changed and was not compiled yet */
    int seen_turn;       /* the last turn shown */
    bool show_action;    /* keep the line that acted in sight, until a key moves the cursor */
    TextPos cursor;
    double idle;         /* seconds since the last change */
    VmDiag mistake;      /* what the compiler said of it */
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

bool code_alone(ArenaSession *s)
{
    return code.alone && !in_tree(s);
}

void code_show_board(void)
{
    code.alone = false;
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

/* Every tab is taken: one that is not of this round goes. */
static void make_room(ArenaSession *s)
{
    int open = 0;
    int other = -1;
    for (int i = 0; i < MAX_TABS; i++) {
        const Tab *t = &s->tabs.at[i];
        open += t->open;
        other = t->open && strcmp(t->path, "bot.c") != 0 && strcmp(t->path, RUN_TASK_FILE) != 0 ? i : other;
    }
    if (open == MAX_TABS && other >= 0 && session_sync(s)) {
        s->tabs.at[other].open = false;
    }
}

void code_open_round(ArenaSession *s)
{
    code.alone = false;
    if (s->desk.module_file[0] != 0) {
        make_room(s);
        code_open_task(s, s->desk.module_file);
    }
    make_room(s);
    code_open_task(s, RUN_TASK_FILE);
    code.seen_turn = s->match.arena.turn; /* the file to write, not the line that acted */
    code.show_action = false;
}

void code_open_task(ArenaSession *s, const char *path)
{
    code_open(s, path);
    const int i = tabs_find(&s->tabs, path);
    const char *text = wt_read(&s->project->wt, path);
    const char *code_starts = text != NULL ? strstr(text, "#include") : NULL; /* above it, a TODO is an idea */
    const char *todo = code_starts != NULL ? strstr(code_starts, "TODO") : NULL;
    todo = todo != NULL || text == NULL ? todo : strstr(text, "TODO");
    if (i < 0 || todo == NULL) {
        return;
    }
    int line = 1;
    for (const char *p = text; p < todo; p++) {
        line += *p == '\n';
    }
    s->tabs.at[i].ed.top = 0;
    tab_go_to(&s->tabs.at[i], line, 1);
}

/* Opens the file of a message at its line, with the message below. */
static void show_diag(ArenaSession *s, const VmDiag *d)
{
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

void code_open_at(ArenaSession *s, const char *path, int line)
{
    code_open(s, path);
    const int i = tabs_find(&s->tabs, path);
    if (i >= 0) {
        tab_go_to(&s->tabs.at[i], line, 1);
        code.seen_turn = s->match.arena.turn; /* this line, not the one that acted */
        code.show_action = false;
    }
}

void code_go_to_error(ArenaSession *s)
{
    const VmDiag *d = &s->bot.result.diag;
    RoundHit hit;
    if (!s->bot.ok && d->file[0] != 0) {
        show_diag(s, d);
    } else if (session_battle(s) && round_hit(&s->project->wt, &s->match.arena, &hit)) {
        code_open_at(s, hit.path, hit.line);
        round_tell(s);
    } else {
        session_say(s, "%s", tr(S_AR_NO_ERROR));
    }
}

/* Runs the player's tests and opens the first that fails. */
static void run_tests(ArenaSession *s, App *app)
{
    static BotTests run; /* large */
    if (!session_save(s, true)) {
        return;
    }
    bot_tests_run(&s->project->wt, &run);
    bool good = run.built && run.passed == run.count;
    beeper_play(&app->beeper, good ? BEEP_TICK : BEEP_FAULT);
    if (!run.built) {
        show_diag(s, &run.error);
    } else if (run.count == 0) {
        session_say(s, "%s", tr(S_VC_NO_TESTS));
    } else {
        session_say(s, tr(S_VC_TESTS), run.passed, run.count);
    }
    for (int i = 0; i < run.count && !good; i++) {
        if (!run.at[i].passed) {
            show_diag(s, &run.at[i].why);
            return;
        }
    }
}

static void mark_line(ArenaSession *s)
{
    Tab *t = tabs_current(&s->tabs);
    if (!breaks_toggle(&s->breaks, t->path, t->ed.buf.row + 1)) {
        session_say(s, tr(S_AR_BREAKS_FULL), BREAKS_MAX);
    }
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
    prompt.untouched = kind == PROMPT_FIND;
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
    int ch = key_char();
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
    while ((ch = key_char()) != 0) {
        if (prompt.untouched) {
            prompt.text[0] = 0;
            prompt.untouched = false;
        }
        size_t len = strlen(prompt.text);
        if (ch >= 32 && ch < 127 && len + 1 < sizeof prompt.text) {
            prompt.text[len] = (char)ch;
            prompt.text[len + 1] = 0;
        }
    }
    size_t len = strlen(prompt.text);
    if (key_hit(KEY_BACKSPACE) && len > 0) {
        prompt.text[prompt.untouched ? 0 : len - 1] = 0;
        prompt.untouched = false;
    }
    if (key_enter()) {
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
    } else if (IsKeyPressed(KEY_B)) {
        mark_line(s);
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
    int rows = code_alone(s) ? s->bottom - 2 : s->bottom - code_build_h(s) - 4;
    int page = key_page();
    if (page != 0) {
        editor_view_page(ed, rows, page);
        return;
    }
    int before = buffer_line_count(&ed->buf);
    int row = ed->buf.row;
    if (editor_view_input(ed, app) != 0) {
        int top = ed->buf.row < row ? ed->buf.row : row;
        breaks_shift(&s->breaks, tabs_current(&s->tabs)->path, top + 1, buffer_line_count(&ed->buf) - before);
        code.unchecked = true;
        code.idle = 0.0;
        s->mistake[0] = 0;
        if (s->desk.tried) {
            desk_rehearsal_end(s); /* whoever writes has seen enough */
        }
    }
}

/* A moment after the typing stops: saves, and compiles apart from the
 * build the rats are using, to mark a mistake before the player runs. */
void code_check(ArenaSession *s, double dt)
{
    static BotProgram trial;
    code.idle += dt;
    if (!code.unchecked || code.idle < CHECK_AFTER) {
        return;
    }
    code.unchecked = false;
    s->mistake[0] = 0;
    if (session_save(s, true) && !session_check(s, &trial)) {
        code.mistake = trial.result.diag;
        vm_format_diag(&code.mistake, "arena", s->mistake, sizeof s->mistake);
    }
}

void code_input(ArenaSession *s, App *app)
{
    if (!code_alone(s)) {
        const Grid *g = &app->grid;
        int lw = code_left_w(g);
        int bh = code_build_h(s);
        int max_lw = g->cols - 42;
        int max_bh = s->bottom - 10;
        if (max_bh > 14) max_bh = 14;
        bool drag_v = split_v_update(&code_tree_split, &app->pointer, g->cols, lw,
                                     1, s->bottom - 1, 20, max_lw < 20 ? 20 : max_lw, false);
        bool drag_h = !drag_v && split_h_update(&code_build_split, &app->pointer, s->bottom,
                                                s->bottom - bh, lw, g->cols - 1,
                                                4, max_bh < 4 ? 4 : max_bh, true);
        if (drag_v || drag_h) {
            return;
        }
    }
    Tab *tab = tabs_current(&s->tabs);
    if (tab && app->pointer.pressed && app->pointer.x >= tab->ed.x && app->pointer.x < tab->ed.x + tab->ed.cols &&
        app->pointer.y >= tab->ed.y && app->pointer.y < tab->ed.y + tab->ed.rows) {
        code.tree_focus = false;
    }
    if (key_focus()) {
        code.alone = !code_alone(s);
        code.tree_focus = false;
    } else if (key_ctrl() && IsKeyPressed(KEY_T)) {
        code.tree_focus = !in_tree(s) || tabs_current(&s->tabs) == NULL;
    } else if (key_f(6)) {
        code_go_to_error(s);
    } else if (key_ctrl() && IsKeyPressed(KEY_S)) {
        session_save(s, false);
    } else if (key_ctrl() && IsKeyPressed(KEY_R)) {
        run_tests(s, app);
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
    int lw = code_left_w(g);
    int h = g->rows - 2 - 1;
    Style frame = code.tree_focus ? st[ST_FRAME] : st[ST_DIM];
    grid_window(g, 0, 1, lw, h, tr(S_AR_WIN_TREE), BOX_SINGLE, frame);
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
        grid_print_n(g, 2, 2 + (i - top), line, lw - 4, row);
    }
    char usage[48];
    snprintf(usage, sizeof usage, "%d/%d · %zuK", wt->count, WT_MAX_NODES, (wt->total + 1023) / 1024);
    grid_print_n(g, 2, h, usage, lw - 4, st[ST_DIM]);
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

/* Lights the path of the rat being followed, while the text is still
 * the one that ran. */
static void light_last_turn(const ArenaSession *s, Tab *t)
{
    const BotReport *r = &s->match.reports[s->rat];
    t->ed.lines = NULL;
    t->ed.mark = 0;
    if (s->by_hand || s->match.arena.turn == 0 || session_stale(s) ||
        bot_source(&s->bot, t->path, &t->ed.lines_file) == NULL) {
        return;
    }
    t->ed.lines = &r->lines;
    if (r->intent.kind != ACT_NONE && r->acted_in == t->ed.lines_file) {
        t->ed.mark = r->intent.line;
        t->ed.mark_color = arena_op_color(r->intent.kind);
    }
}

/* Right after a turn the editor shows the line that acted, or the last
 * one that ran; otherwise, the cursor. */
static void scroll_editor(const ArenaSession *s, EditorView *ed, int rows, int cols)
{
    TextPos at = buffer_cursor(&ed->buf);
    if (code.seen_turn != s->match.arena.turn) {
        code.seen_turn = s->match.arena.turn;
        ed->scrolled = false;
        code.show_action = true;
        code.cursor = at;
    }
    if (ed->scrolled || at.row != code.cursor.row || at.col != code.cursor.col || ed->lines == NULL) {
        code.show_action = false;
    }
    editor_view_follow(ed, rows, cols);
    if (!code.show_action) {
        return;
    }
    int line = ed->mark;
    for (int n = buffer_line_count(&ed->buf); n > 0 && line == 0; n--) {
        line = vm_line_ran(ed->lines, ed->lines_file, n) ? n : 0;
    }
    if (line > 0) {
        editor_view_reveal(ed, line, rows, cols);
    }
}

static void draw_editor(const ArenaSession *s, Tab *t, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    if (t == NULL) {
        grid_window(g, x, y, w, h, "", BOX_SINGLE, st[ST_DIM]);
        grid_print_n(g, x + 2, y + 1, tr(S_AR_NO_FILE), w - 4, st[ST_DIM]);
        return;
    }
    char title[WT_PATH_BYTES + 8];
    snprintf(title, sizeof title, "%s%s", t->path, t->ed.buf.dirty ? " *" : "");
    const VmDiag *d = s->mistake[0] != 0 ? &code.mistake : &s->bot.result.diag;
    bool wrong = s->mistake[0] != 0 || (!s->bot.ok && !session_stale(s));
    t->ed.related_line = d->related_line;
    t->ed.error = wrong && strcmp(d->file, t->path) == 0 ? d->line : 0;
    int marked[BREAKS_MAX];
    t->ed.breaks = marked;
    t->ed.break_count = breaks_in(&s->breaks, t->path, marked);
    light_last_turn(s, t);
    t->ed.words = round_words(&s->match.arena, &t->ed.word_count);
    scroll_editor(s, &t->ed, h - 2, w - 2 - EDITOR_GUTTER);
    editor_view_draw(&t->ed, g, x, y, w, h, title, !code.tree_focus);
    t->ed.break_count = 0;
    t->ed.breaks = NULL;
}

static bool name_char(uint32_t c)
{
    return c == '_' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/* What the game's word under the cursor means, or the call that holds the
 * cursor while its arguments are written. False if it is none. */
static bool draw_word(ArenaSession *s, Grid *g, int x, int y, int w, int rows)
{
    const Tab *t = tabs_current(&s->tabs);
    if (t == NULL) {
        return false;
    }
    const Buffer *b = &t->ed.buf;
    const TextPos at = buffer_cursor(b);
    int from = at.col;
    char word[40];
    size_t n = 0;
    while (from > 0 && name_char(buffer_char(b, (TextPos){at.row, from - 1}))) {
        from--;
    }
    for (int c = from; n + 1 < sizeof word && name_char(buffer_char(b, (TextPos){at.row, c})); c++) {
        word[n++] = (char)buffer_char(b, (TextPos){at.row, c});
    }
    word[n] = 0;
    const ApiWord *info = n > 0 ? api_word(word) : NULL;
    if (info == NULL) {
        const KnownWord *call = complete_call_at(b, t->ed.words, t->ed.word_count);
        if (call != NULL) {
            info = api_word(call->name);
        }
    }
    if (info == NULL) {
        return false;
    }
    char text[400];
    if (!word_help(&s->match.arena, info->name, text, sizeof text)) {
        return false;
    }
    char signature[96];
    const KnownWord known = {info->name, info->usage, info->tone};
    const bool is_call = complete_signature(&known, signature, sizeof signature);
    const Style *st = arena_styles();
    int used = grid_print(g, x, y, is_call ? signature : info->name, st[ST_WARM]);
    grid_print_wrapped(g, x + used + 2, y, w - used - 2, rows, text, st[ST_TEXT]);
    return true;
}

/* Why the word under the cursor cannot be written here, when the help above
 * is not already saying what it does: a module the run did not take. */
static bool draw_notice(ArenaSession *s, Grid *g, int x, int y, int w, int rows)
{
    const Tab *t = tabs_current(&s->tabs);
    char notice[300];
    if (t == NULL || !word_notice(&t->ed.buf, t->ed.words, t->ed.word_count, WORD_PLACE_ARENA, session_locks(s), notice,
                                 sizeof notice)) {
        return false;
    }
    grid_print_wrapped(g, x, y, w, rows, notice, arena_styles()[ST_WARM]);
    return true;
}

void code_draw(ArenaSession *s, Grid *g)
{
    if (code_alone(s)) {
        draw_editor(s, tabs_current(&s->tabs), g, 0, 0, g->cols, s->bottom);
        return;
    }
    int lw = code_left_w(g);
    int bh = code_build_h(s);
    int x = lw;
    int w = g->cols - lw;
    int y = 2;
    int h = s->bottom - y - bh;
    if (in_tree(s)) {
        draw_tree(s, g);
    } else {
        BoardLook look = {VIEW_MAP, ZOOM_NEAR, false, 0, 0};
        board_draw(s, g, &look, lw, BOARD_H);
        int y0 = BOARD_Y + BOARD_H;
        if (desk_run(s)) {
            run_small_draw(s, g, 0, y0, lw, g->rows - 2 - y0);
        } else if (session_battle(s) && s->match.arena.round_every > 0) {
            round_small_draw(s, g, 0, y0, lw, g->rows - 2 - y0);
        } else if (session_battle(s)) {
            board_draw_minimap(s, g, &look, 0, y0, lw, g->rows - 2 - y0);
        } else {
            objective_draw(s, g, 0, y0, lw, g->rows - 2 - y0, -1);
        }
    }
    draw_tab_bar(&s->tabs, g, x + 1);
    draw_editor(s, tabs_current(&s->tabs), g, x, y, w, h);
    arena_draw_build(s, g, x, y + h, w, bh);
    if (bh >= 4) {
        if (s->bot.ok && s->bot.result.warning_count == 0 && s->mistake[0] == 0) {
            if (!draw_word(s, g, x + 2, y + h + 2, w - 4, bh - 3)) {
                desk_run(s) ? run_words_draw(s, g, x + 2, y + h + 2, w - 4, bh - 3) : round_idea_draw(s, g, x + 2, y + h + 2, w - 4, bh - 3);
            }
        } else {
            draw_notice(s, g, x + 2, y + h + 2, w - 4, bh - 3);
        }
    }
    split_v_draw(&code_tree_split, g, lw, 1, s->bottom - 1);
    split_h_draw(&code_build_split, g, y + h, lw, g->cols - 1);
}

bool code_escape(ArenaSession *s)
{
    Tab *t = tabs_current(&s->tabs);
    return !in_tree(s) && t != NULL && editor_view_escape(&t->ed);
}

StrId code_help(ArenaSession *s)
{
    return in_tree(s) ? S_AR_HELP_TREE : code_alone(s) ? S_FOCUS_HELP : desk_run(s) ? S_RN_HELP_CODE : S_AR_HELP_CODE;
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
    int y = g->rows - 2;
    grid_hline(g, 0, y, g->cols, ' ', st[ST_SEL]);
    int n = grid_print_n(g, 1, y, line, g->cols - 3, st[ST_SEL]);
    if (prompt.kind != PROMPT_DELETE) {
        grid_put(g, 1 + n, y, 0x2588, style_of(PAL_BG, PAL_SIGNAL, ATTR_BLINK));
    }
}
