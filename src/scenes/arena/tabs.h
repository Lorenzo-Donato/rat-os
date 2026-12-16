#ifndef RATOS_ARENA_TABS_H
#define RATOS_ARENA_TABS_H

#include "core/worktree.h"
#include "scenes/editor_view.h"

/* The files open in the editor. Text lives in the tab while it is being
 * edited and goes back to the worktree with tabs_sync. */

#define MAX_TABS 4

typedef struct {
    bool open;
    char path[WT_PATH_BYTES];
    EditorView ed;
} Tab;

typedef struct {
    Tab at[MAX_TABS];
    int current;
} TabSet;

typedef enum { TAB_OPENED, TAB_NO_FILE, TAB_NO_ROOM } TabOpen;

Tab *tabs_current(TabSet *t);                 /* NULL when none is open */
int tabs_find(const TabSet *t, const char *path);
TabOpen tabs_open(TabSet *t, const Worktree *wt, const char *path);
void tabs_close_current(TabSet *t);           /* sync first */
void tabs_next(TabSet *t);
bool tabs_dirty(const TabSet *t);
void tabs_free(TabSet *t);

/* Writes every open tab into the worktree. On failure returns the error
 * and, in failed, the tab that did not fit. */
WtError tabs_sync(TabSet *t, Worktree *wt, const Tab **failed);

/* Open tabs take the worktree's text again, keeping the cursor; tabs of
 * deleted files close. */
void tabs_reload(TabSet *t, const Worktree *wt);

/* After a move (or a delete, to = NULL) open tabs follow their files. */
void tabs_retarget(TabSet *t, const char *from, const char *to);

/* Moves the cursor to the next occurrence, wrapping around. */
bool tab_find_next(Tab *t, const char *text);
void tab_go_to(Tab *t, int line, int col);    /* 1-based, clamped */

#endif
