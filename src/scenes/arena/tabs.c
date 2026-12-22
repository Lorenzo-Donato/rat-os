#include "scenes/arena/tabs.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "term/utf8.h"

/* One tab's text on its way to or from the worktree. */
static char text[WT_FILE_MAX + BUFFER_MAX_LINES + 1];

Tab *tabs_current(TabSet *t)
{
    return t->at[t->current].open ? &t->at[t->current] : NULL;
}

int tabs_find(const TabSet *t, const char *path)
{
    for (int i = 0; i < MAX_TABS; i++) {
        if (t->at[i].open && strcmp(t->at[i].path, path) == 0) {
            return i;
        }
    }
    return -1;
}

/* Moves to the first open tab at or after from, if there is one. */
static void select_open(TabSet *t, int from)
{
    for (int k = 0; k < MAX_TABS; k++) {
        int i = (from + k) % MAX_TABS;
        if (t->at[i].open) {
            t->current = i;
            return;
        }
    }
}

static int free_tab(const TabSet *t)
{
    for (int i = 0; i < MAX_TABS; i++) {
        if (!t->at[i].open) {
            return i;
        }
    }
    return -1;
}

static void set_clean_text(Tab *tab, const char *now)
{
    buffer_set_text(&tab->ed.buf, now);
}

static bool init_editor(EditorView *ed)
{
    int count;
    const KnownWord *words = bot_words(&count);
    return editor_view_init(ed, words, count);
}

TabOpen tabs_open(TabSet *t, const Worktree *wt, const char *path)
{
    int i = tabs_find(t, path);
    if (i >= 0) {
        t->current = i;
        return TAB_OPENED;
    }
    const char *now = wt_read(wt, path);
    if (now == NULL) {
        return TAB_NO_FILE;
    }
    i = free_tab(t);
    if (i < 0 || (!t->at[i].ed.ready && !init_editor(&t->at[i].ed))) {
        return TAB_NO_ROOM;
    }
    Tab *tab = &t->at[i];
    set_clean_text(tab, now);
    tab->ed.top = 0;
    snprintf(tab->path, sizeof tab->path, "%s", path);
    tab->open = true;
    t->current = i;
    return TAB_OPENED;
}

void tabs_close_current(TabSet *t)
{
    t->at[t->current].open = false;
    select_open(t, t->current);
}

void tabs_next(TabSet *t)
{
    select_open(t, t->current + 1);
}

bool tabs_dirty(const TabSet *t)
{
    for (int i = 0; i < MAX_TABS; i++) {
        if (t->at[i].open && t->at[i].ed.buf.dirty) {
            return true;
        }
    }
    return false;
}

WtError tabs_sync(TabSet *t, Worktree *wt, const Tab **failed)
{
    WtError result = WT_OK;
    for (int i = 0; i < MAX_TABS; i++) {
        Tab *tab = &t->at[i];
        if (!tab->open) {
            continue;
        }
        size_t need = buffer_get_text(&tab->ed.buf, text, sizeof text);
        WtError e = need >= sizeof text ? WT_TOO_BIG : wt_write(wt, tab->path, text);
        if (e == WT_OK) {
            tab->ed.buf.dirty = false;
        } else {
            result = e;
            *failed = tab;
        }
    }
    return result;
}

static void reload_tab(Tab *tab, const char *now)
{
    Buffer *b = &tab->ed.buf;
    buffer_get_text(b, text, sizeof text);
    if (strcmp(text, now) == 0) {
        return;
    }
    int row = b->row;
    int col = b->col;
    set_clean_text(tab, now);
    tab_go_to(tab, row + 1, col + 1);
}

void tabs_reload(TabSet *t, const Worktree *wt)
{
    for (int i = 0; i < MAX_TABS; i++) {
        Tab *tab = &t->at[i];
        if (!tab->open || tab->ed.buf.dirty) {
            continue; /* dirty here: it could not be saved, so it is the only copy */
        }
        const char *now = wt_read(wt, tab->path);
        if (now == NULL) {
            tab->open = false;
        } else {
            reload_tab(tab, now);
        }
    }
    select_open(t, t->current);
}

void tabs_retarget(TabSet *t, const char *from, const char *to)
{
    size_t n = strlen(from);
    for (int i = 0; i < MAX_TABS; i++) {
        Tab *tab = &t->at[i];
        bool affected = tab->open && strncmp(tab->path, from, n) == 0 && (tab->path[n] == 0 || tab->path[n] == '/');
        if (!affected) {
            continue;
        }
        if (to == NULL) {
            tab->open = false;
            continue;
        }
        char moved[WT_PATH_BYTES * 2];
        snprintf(moved, sizeof moved, "%s%s", to, tab->path + n);
        if (strlen(moved) < sizeof tab->path) {
            memcpy(tab->path, moved, strlen(moved) + 1);
        }
    }
}

/* Bytes taken by the first cols codepoints of s. */
static size_t bytes_of_cols(const char *s, int cols)
{
    size_t from = 0;
    uint32_t cp;
    for (int c = 0; c < cols; c++) {
        size_t used = utf8_decode(s + from, &cp);
        if (used == 0) {
            break;
        }
        from += used;
    }
    return from;
}

static int cols_of_bytes(const char *s, const char *end)
{
    int col = 0;
    uint32_t cp;
    while (s < end) {
        s += utf8_decode(s, &cp);
        col++;
    }
    return col;
}

bool tab_find_next(Tab *t, const char *wanted)
{
    Buffer *b = &t->ed.buf;
    int lines = buffer_line_count(b);
    for (int k = 0; k <= lines; k++) {
        int row = (b->row + k) % lines;
        const char *line = buffer_line(b, row);
        /* on the cursor's line, search after the cursor */
        const char *hit = strstr(line + (k == 0 ? bytes_of_cols(line, b->col + 1) : 0), wanted);
        if (hit != NULL) {
            buffer_move_to(b, (TextPos){row, cols_of_bytes(line, hit)}, false);
            return true;
        }
    }
    return false;
}

void tab_go_to(Tab *t, int line, int col)
{
    enum { ABOVE = 7, SHORTEST = 12 }; /* lines kept above, and of the smallest editor */
    buffer_move_to(&t->ed.buf, (TextPos){line - 1, col - 1}, false);
    const int row = t->ed.buf.row;
    if (row < t->ed.top || row >= t->ed.top + SHORTEST) {
        t->ed.scrolled = false;
        t->ed.top = row > ABOVE ? row - ABOVE : 0; /* a jump lands with both sides in view */
    }
}

void tabs_free(TabSet *t)
{
    for (int i = 0; i < MAX_TABS; i++) {
        editor_view_free(&t->at[i].ed);
        t->at[i].open = false;
    }
    t->current = 0;
}
