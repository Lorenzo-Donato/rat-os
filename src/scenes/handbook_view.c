#include "scenes/handbook_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "guide/handbook.h"
#include "guide/knowledge.h"
#include "scenes/page_view.h"
#include "term/split.h"
#include "term/utf8.h"

enum { TOP = 1 };

typedef struct {
    bool open;
    int page;
    int scroll;
    const char *note;     /* shown on the page it came with */
    int first;
    char query[32];
    bool full;            /* every page, or only what was already presented */
    bool visit_only;      /* full does not follow, nor change, the player's choice */
    Knowledge known[HANDBOOK_MOST_PAGES]; /* of each page; nothing changes while it is open */
    int found[HANDBOOK_MOST_PAGES];
    int found_count;
    int hidden;           /* found too, but only shown by the full view */
    int first_hidden;
} HandbookView;

static HandbookView view;

/* The page asked for by the screen is about what the player is doing. */
static bool shown(int page)
{
    return view.full || page == view.first || !view.known[page].topic || view.known[page].state != KNOWLEDGE_NEW;
}

/* The subjects come first in the guided view: the current one, then the
 * others, then the pages about the game. */
static int group(int page)
{
    const Knowledge *k = &view.known[page];
    return k->current ? 0 : k->topic ? 1 : 2;
}

static void subjects_first(void)
{
    int sorted[HANDBOOK_MOST_PAGES];
    int n = 0;
    for (int g = 0; g <= 2; g++) {
        for (int i = 0; i < view.found_count; i++) {
            if (group(view.found[i]) == g) {
                sorted[n++] = view.found[i];
            }
        }
    }
    memcpy(view.found, sorted, (size_t)n * sizeof sorted[0]);
}

static void search(void)
{
    const int all = handbook_count() <= HANDBOOK_MOST_PAGES ? handbook_find(view.query, i18n_lang(), view.found) : 0;
    view.found_count = view.hidden = 0;
    for (int i = 0; i < all; i++) {
        if (shown(view.found[i])) {
            view.found[view.found_count++] = view.found[i];
        } else if (view.hidden++ == 0) {
            view.first_hidden = view.found[i];
        }
    }
    if (!view.full && view.query[0] == 0) {
        subjects_first();
    }
}

static void show(int page)
{
    view.page = page;
    view.scroll = 0;
}

void handbook_open(const App *app, const char *page, const char *note)
{
    view.open = true;
    view.note = note;
    view.query[0] = 0;
    /* the Arena is free: nobody has to study first to look something up in it */
    view.visit_only = app->scene == SCENE_ARENA || app->scene == SCENE_API;
    view.full = view.visit_only || app->settings.handbook_full;
    for (int i = 0; i < handbook_count() && i < HANDBOOK_MOST_PAGES; i++) {
        view.known[i] = knowledge_of(handbook_page(i)->id);
    }
    show(handbook_index(page));
    view.first = view.page;
    search();
}

bool handbook_is_open(void)
{
    return view.open;
}

/* --- input ---------------------------------------------------------------------- */

static bool page_listed(void)
{
    for (int i = 0; i < view.found_count; i++) {
        if (view.found[i] == view.page) {
            return true;
        }
    }
    return false;
}

static void switch_view(App *app)
{
    view.full = !view.full;
    if (!view.visit_only) {
        app->settings.handbook_full = view.full;
    }
    search();
    if (view.found_count > 0 && (view.query[0] != 0 || !page_listed())) {
        show(view.found[0]);
    }
    beeper_play(&app->beeper, BEEP_TICK);
}

static void move_in_list(int dir)
{
    if (dir == 0) return;
    int at = -1;
    for (int i = 0; i < view.found_count; i++) {
        at = view.found[i] == view.page ? i : at;
    }
    int next = at + dir;
    if (next >= 0 && next < view.found_count) {
        show(view.found[next]);
    }
}

static bool edit_query(App *app)
{
    size_t len = strlen(view.query);
    bool changed = false;
    if (key_hit(KEY_BACKSPACE) && len > 0) {
        do {
            len--;
        } while (len > 0 && ((unsigned char)view.query[len] & 0xC0) == 0x80);
        view.query[len] = 0;
        changed = true;
    }
    int ch;
    while ((ch = key_char()) != 0) {
        char piece[8];
        size_t n = utf8_encode((uint32_t)ch, piece);
        if (ch >= 32 && !key_ctrl() && !key_alt() && len + n < sizeof view.query) {
            memcpy(view.query + len, piece, n);
            len += n;
            view.query[len] = 0;
            beeper_play(&app->beeper, BEEP_KEY);
            changed = true;
        }
    }
    return changed;
}

void handbook_input(App *app)
{
    if (key_f(9) || (IsKeyPressed(KEY_ESCAPE) && view.query[0] == 0)) {
        view.open = false;
        key_discard_text();
        return;
    }
    bool cleared = IsKeyPressed(KEY_ESCAPE);
    if (cleared) {
        view.query[0] = 0;
    }
    if (edit_query(app) || cleared) {
        search();
        if (view.found_count > 0 && view.query[0] != 0) {
            show(view.found[0]);
        }
    }
    if (key_hit(KEY_TAB)) {
        switch_view(app);
    }
    view.scroll += reading_delta(app->grid.rows - 11);
    if (!key_alt()) {
        move_in_list((key_hit(KEY_DOWN) ? 1 : 0) - (key_hit(KEY_UP) ? 1 : 0));
    }
}

/* --- drawing -------------------------------------------------------------------- */

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

/* The same four marks in the list and over the page. */
static uint32_t state_mark(KnowledgeState state)
{
    static const uint32_t marks[] = {
        [KNOWLEDGE_NEW] = 0x00B7, [KNOWLEDGE_DISCOVERED] = 0x25CB, [KNOWLEDGE_PRACTICED] = 0x25CF,
        [KNOWLEDGE_MASTERED] = 0x25C6,
    };
    return marks[state];
}

static void draw_views(Grid *g, int y)
{
    const Style on = style_of(PAL_BG, PAL_PHOSPHOR, ATTR_NONE);
    int x = 2;
    for (int full = 0; full < 2; full++) {
        char name[32];
        snprintf(name, sizeof name, " %s ", tr(full ? S_HB_FULL : S_HB_GUIDED));
        x += grid_print(g, x, y, name, view.full == (full != 0) ? on : ink(PAL_DIM)) + 1;
    }
    grid_print(g, x, y, "Tab", ink(PAL_DIM));
}

/* How much is not in the list, and how to get to it. */
static void draw_hidden(Grid *g, int list_w)
{
    char line[160];
    if (view.hidden == 0) {
        return;
    }
    const bool searching = view.query[0] != 0;
    const char *title = handbook_page(view.first_hidden)->title[i18n_lang()];
    if (!searching) {
        snprintf(line, sizeof line, tr(S_HB_COMING), view.hidden);
    } else if (view.hidden == 1) {
        snprintf(line, sizeof line, tr(S_HB_HIDDEN), title);
    } else {
        snprintf(line, sizeof line, tr(S_HB_HIDDEN_MORE), title, view.hidden - 1);
    }
    grid_print_wrapped(g, 2, TOP + (g->rows - 2) - 4, list_w - 4, 3, line, ink(searching ? PAL_AMBER : PAL_DIM));
}

static void draw_row(Grid *g, int y, int list_w, int page)
{
    const Knowledge *k = &view.known[page];
    const bool chosen = page == view.page;
    const bool coming = k->topic && k->state == KNOWLEDGE_NEW;
    const Style st = chosen ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE)
                            : ink(k->current ? PAL_AMBER : coming ? PAL_DIM : PAL_PHOSPHOR);
    grid_hline(g, 1, y, list_w - 2, ' ', st);
    if (k->topic) {
        grid_put(g, 1, y, state_mark(k->state), st);
    }
    grid_print_n(g, 3, y, handbook_page(page)->title[i18n_lang()], list_w - 4, st);
}

static void draw_list(Grid *g, int list_w)
{
    grid_pane(g, 0, TOP, list_w, (g->rows - 2), tr(S_HB_TITLE), BOX_SINGLE, ink(PAL_PHOSPHOR));
    draw_views(g, TOP + 1);
    int x = 2 + grid_print(g, 2, TOP + 2, tr(S_HB_SEARCH), ink(PAL_DIM));
    if (view.query[0] == 0) {
        grid_print(g, x + 1, TOP + 2, tr(S_HB_SEARCH_EMPTY), ink(PAL_DIM));
    } else {
        x += grid_print(g, x, TOP + 2, view.query, ink(PAL_SIGNAL));
    }
    grid_put(g, x, TOP + 2, 0x2588, style_of(PAL_SIGNAL, PAL_BG, ATTR_BLINK));
    int at = 0;
    for (int i = 0; i < view.found_count; i++) {
        at = view.found[i] == view.page ? i : at;
    }
    const int first = TOP + 4;
    const int rows = (g->rows - 2) - (view.hidden > 0 ? 9 : 5); /* the chosen page stays near the middle of a long list */
    const int most = view.found_count > rows ? view.found_count - rows : 0;
    const int top = at - rows / 2 < 0 ? 0 : at - rows / 2 < most ? at - rows / 2 : most;
    for (int i = top; i < view.found_count && i < top + rows; i++) {
        draw_row(g, first + i - top, list_w, view.found[i]);
    }
    if (view.found_count == 0 && view.hidden == 0) {
        grid_print_wrapped(g, 2, first, list_w - 4, 4, tr(S_HB_NONE), ink(PAL_AMBER));
    }
    draw_hidden(g, list_w);
}

/* What the player already did with the page's subject. Returns the lines used. */
static int draw_state(Grid *g, int x, int y, int w)
{
    static const StrId names[] = {
        [KNOWLEDGE_NEW] = S_HB_NEW, [KNOWLEDGE_DISCOVERED] = S_HB_DISCOVERED, [KNOWLEDGE_PRACTICED] = S_HB_PRACTICED,
        [KNOWLEDGE_MASTERED] = S_HB_MASTERED,
    };
    const Knowledge *k = &view.known[view.page];
    char line[192];
    if (!k->topic) {
        return 0;
    }
    size_t n = (size_t)snprintf(line, sizeof line, "%s", tr(names[k->state]));
    if (k->done > 0) {
        n += (size_t)snprintf(line + n, sizeof line - n, tr(S_HB_DONE), k->done);
    }
    if (k->current) {
        snprintf(line + n, sizeof line - n, "%s", tr(S_HB_CURRENT));
    }
    const Style st = ink(k->current ? PAL_AMBER : PAL_DIM);
    grid_put(g, x, y, state_mark(k->state), st);
    return grid_print_wrapped(g, x + 2, y, w - 2, 2, line, st) + 1;
}

void handbook_draw(App *app)
{
    Grid *g = &app->grid;
    const HandbookPage *p = handbook_page(view.page);
    Lang lang = i18n_lang();
    Style bar = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    static Split split;
    const SplitRow columns = split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{34, 20}, {0, 40}});
    const int left = columns.at[1];
    int x = left + 2;
    int w = columns.size[1] - 4;
    int y = TOP + 1;
    grid_clear(g, ink(PAL_PHOSPHOR));
    draw_list(g, left);
    grid_window(g, left, TOP, columns.size[1], (g->rows - 2), p->title[lang], BOX_SINGLE, ink(PAL_PHOSPHOR));
    if (view.note != NULL && view.page == view.first) {
        char note[512];
        snprintf(note, sizeof note, tr(S_HB_HINT), view.note);
        y += grid_print_wrapped(g, x, y, w, 5, note, ink(PAL_AMBER)) + 1;
    }
    y += draw_state(g, x, y, w);
    page_view_draw(g, x, y, w, TOP + (g->rows - 2) - 1 - y, p->body[lang], &view.scroll);
    split_show(g, &columns, TOP, g->rows - 2);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar);
    grid_print_n(g, 1, g->rows - 1, tr(S_HB_HELP), g->cols - 2, bar);
}
