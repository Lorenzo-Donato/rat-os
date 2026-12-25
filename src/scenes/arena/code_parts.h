#ifndef RATOS_CODE_PARTS_H
#define RATOS_CODE_PARTS_H

#include <stdbool.h>

#include "app/app.h"
#include "core/buffer.h"
#include "core/worktree.h"
#include "guide/live_code.h"
#include "scenes/arena/run_desk.h"
#include "term/split.h"
#include "term/grid.h"
#include "vm/vm.h"

/* What the files of the worktree's workspace share. */

typedef enum { PROMPT_NONE, PROMPT_NEW_FILE, PROMPT_NEW_DIR, PROMPT_MOVE, PROMPT_FIND, PROMPT_DELETE, PROMPT_RESTORE } PromptKind;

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
    bool broken;         /* it did not build at the last look */
} CodeView;

enum { CODE_Y = 2 }; /* the editor's first row, under the tabs */

/* The tree or the board beside the editor, and the editor over the build. */
SplitRow code_columns(const Grid *g);
SplitRow code_lines(const ArenaSession *s);
extern CodeView code_view;

/* bot.c as it is in the editor, for R-07. False when there is none. The
 * text lasts until the next call. */
/* Adds which of its lines ran, if this very text was played. */
void session_traced(const ArenaSession *s, const char *path, bool stale, LiveCode *out);

bool arena_live(const ArenaSession *s, LiveCode *out);
const WtNode *code_selected(const Worktree *wt);
bool code_in_tree(ArenaSession *s);
void code_run_tests(ArenaSession *s, App *app);
void code_mark_line(ArenaSession *s);
void code_prompt_start(PromptKind kind, const char *initial);
void code_find_next(ArenaSession *s);

#endif
