#include "scenes/arena/code.h"

#include <string.h>

#include "arena/api_words.h"
#include "arena/bot_tests.h"
#include "arena/round_words.h"
#include "arena/run_code.h"
#include "arena/word_help.h"
#include "scenes/arena/board.h"
#include "scenes/arena/code_parts.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/side_panels.h"
#include "scenes/arena/ui.h"
#include "scenes/split.h"

enum { TREE_W = BOARD_W, BUILD_H = 7 };

SplitDrag code_tree_split;
SplitDrag code_build_split;

int code_left_w(const Grid *g)
{
    int max_w = g->cols - 42;
    if (max_w < 20) max_w = 20;
    return split_resolve(&code_tree_split, TREE_W, 20, max_w);
}

int code_build_h(const ArenaSession *s)
{
    int max_h = s->bottom - 10;
    if (max_h < 4) max_h = 4;
    if (max_h > 14) max_h = 14;
    return split_resolve(&code_build_split, BUILD_H, 4, max_h);
}

CodeView code_view;

/* --- files ------------------------------------------------------------------ */

const WtNode *code_selected(const Worktree *wt)
{
    return code_view.tree_sel >= 0 && code_view.tree_sel < wt->count ? &wt->nodes[code_view.tree_sel] : NULL;
}

bool code_in_tree(ArenaSession *s)
{
    return code_view.tree_focus || tabs_current(&s->tabs) == NULL;
}

bool code_alone(ArenaSession *s)
{
    return code_view.alone && !code_in_tree(s);
}

void code_show_board(void)
{
    code_view.alone = false;
}

void code_open(ArenaSession *s, const char *path)
{
    TabOpen got = tabs_open(&s->tabs, &s->project->wt, path);
    if (got == TAB_OPENED) {
        code_view.tree_focus = false;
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
    code_view.alone = false;
    if (s->desk.module_file[0] != 0) {
        make_room(s);
        code_open_task(s, s->desk.module_file);
    }
    make_room(s);
    code_open_task(s, RUN_TASK_FILE);
    code_view.seen_turn = s->match.arena.turn; /* the file to write, not the line that acted */
    code_view.show_action = false;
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
        code_view.seen_turn = s->match.arena.turn; /* this line, not the one that acted */
        code_view.show_action = false;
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
void code_run_tests(ArenaSession *s, App *app)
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

void code_mark_line(ArenaSession *s)
{
    Tab *t = tabs_current(&s->tabs);
    if (!breaks_toggle(&s->breaks, t->path, t->ed.buf.row + 1)) {
        session_say(s, tr(S_AR_BREAKS_FULL), BREAKS_MAX);
    }
}

bool code_escape(ArenaSession *s)
{
    Tab *t = tabs_current(&s->tabs);
    return !code_in_tree(s) && t != NULL && editor_view_escape(&t->ed);
}

StrId code_help(ArenaSession *s)
{
    return code_in_tree(s) ? S_AR_HELP_TREE : code_alone(s) ? S_FOCUS_HELP : desk_run(s) ? S_RN_HELP_CODE : S_AR_HELP_CODE;
}
