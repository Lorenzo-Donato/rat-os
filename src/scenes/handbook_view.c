#include "scenes/handbook_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/handbook.h"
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
    int found[HANDBOOK_MOST_PAGES];
    int found_count;
} HandbookView;

static HandbookView view;

static void search(void)
{
    view.found_count = handbook_count() <= HANDBOOK_MOST_PAGES ? handbook_find(view.query, i18n_lang(), view.found) : 0;
}

static void show(int page)
{
    view.page = page;
    view.scroll = 0;
}

void handbook_open(const char *page, const char *note)
{
    view.open = true;
    view.note = note;
    view.query[0] = 0;
    search();
    show(handbook_index(page));
    view.first = view.page;
}

bool handbook_is_open(void)
{
    return view.open;
}

/* --- input ---------------------------------------------------------------------- */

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

static void draw_list(Grid *g, int list_w)
{
    grid_pane(g, 0, TOP, list_w, (g->rows - 2), tr(S_HB_TITLE), BOX_SINGLE, ink(PAL_PHOSPHOR));
    int x = 2 + grid_print(g, 2, TOP + 1, tr(S_HB_SEARCH), ink(PAL_DIM));
    if (view.query[0] == 0) {
        grid_print(g, x + 1, TOP + 1, tr(S_HB_SEARCH_EMPTY), ink(PAL_DIM));
    } else {
        x += grid_print(g, x, TOP + 1, view.query, ink(PAL_SIGNAL));
    }
    grid_put(g, x, TOP + 1, 0x2588, style_of(PAL_SIGNAL, PAL_BG, ATTR_BLINK));
    int at = 0;
    for (int i = 0; i < view.found_count; i++) {
        at = view.found[i] == view.page ? i : at;
    }
    const int rows = (g->rows - 2) - 4; /* the chosen page stays near the middle of a long list */
    const int most = view.found_count > rows ? view.found_count - rows : 0;
    const int top = at - rows / 2 < 0 ? 0 : at - rows / 2 < most ? at - rows / 2 : most;
    for (int i = top; i < view.found_count && i < top + rows; i++) {
        bool chosen = view.found[i] == view.page;
        Style st = chosen ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : ink(PAL_PHOSPHOR);
        grid_hline(g, 1, TOP + 3 + i - top, list_w - 2, ' ', st);
        grid_print_n(g, 2, TOP + 3 + i - top, handbook_page(view.found[i])->title[i18n_lang()], list_w - 4, st);
    }
    if (view.found_count == 0) {
        grid_print_wrapped(g, 2, TOP + 3, list_w - 4, 4, tr(S_HB_NONE), ink(PAL_AMBER));
    }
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
    page_view_draw(g, x, y, w, TOP + (g->rows - 2) - 1 - y, p->body[lang], &view.scroll);
    split_show(g, &columns, TOP, g->rows - 2);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar);
    grid_print_n(g, 1, g->rows - 1, tr(S_HB_HELP), g->cols - 2, bar);
}
