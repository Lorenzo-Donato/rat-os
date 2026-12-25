#include "scenes/arena/docs.h"

#include <stdio.h>
#include <string.h>
#include "arena/word_help.h"
#include "guide/handbook.h"
#include "term/split.h"
#include "term/utf8.h"
#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/doc_pages.h"
#include "scenes/arena/ui.h"
#include "scenes/page_view.h"

typedef struct {
    char query[32];
    int selected;
    int matches;
    int page;
    int scroll;
    bool turned; /* the reader chose the page */
} DocsView;

static DocsView docs;

static void turn_page(int page)
{
    if (page >= 0 && page < arena_doc_count()) {
        docs.page = page;
        docs.scroll = 0;
        docs.turned = true;
    }
}

/* Until a page is chosen, the one that serves what is being played. */
static void find_page(const ArenaSession *s)
{
    if (!docs.turned) {
        int page = desk_run(s) ? arena_doc_run() : 0;
        if (docs.page != page) docs.scroll = 0;
        docs.page = page;
    }
}

bool docs_clear(void)
{
    if (!docs.query[0]) return false;
    docs.query[0] = 0;
    docs.selected = 0;
    return true;
}

static void edit_search(void)
{
    size_t len = strlen(docs.query);
    if (key_hit(KEY_BACKSPACE) && len) {
        do { len--; } while (len && ((unsigned char)docs.query[len] & 0xc0) == 0x80);
        docs.query[len] = 0;
        docs.selected = 0;
    }
    int ch;
    while ((ch = key_char()) != 0) {
        char piece[5];
        size_t n = utf8_encode((uint32_t)ch, piece);
        if (ch >= 32 && !key_ctrl() && !key_alt() && len + n < sizeof docs.query) {
            memcpy(docs.query + len, piece, n + 1);
            len += n;
            docs.selected = 0;
        }
    }
}

static void draw_search(const Arena *a, Grid *g, int lw, const Style *st)
{
    int count;
    const KnownWord *words = bot_words(&count);
    int first = docs.selected >= g->rows - 6 ? docs.selected - (g->rows - 7) : 0;
    int n = 0;
    grid_print_n(g, 2, 2, docs.query, lw - 4, st[ST_WARM]);
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < count; i++) {
            const KnownWord *w = &words[i];
            bool named = handbook_mentions(w->name, docs.query);
            if (named != (pass == 0)) continue;
            char help[512] = "";
            word_help(a, w->name, help, sizeof help);
            if (!named && !handbook_mentions(help, docs.query)) continue;
            if (n >= first && n - first < g->rows - 6)
                grid_print_n(g, 2, 3 + n - first, w->name, lw - 4, st[n == docs.selected ? ST_SEL : ST_TEXT]);
            if (n == docs.selected) {
                grid_window(g, lw, 1, g->cols - lw, g->rows - 3, w->name, BOX_SINGLE, st[ST_FRAME]);
                char usage[160];
                const char *sig = w->usage ? w->usage : w->name;
                snprintf(usage, sizeof usage, "%.*s", (int)strcspn(sig, "\n{"), sig);
                grid_print_wrapped(g, lw + 2, 3, g->cols - lw - 4, 3, usage, st[ST_WARM]);
                grid_print_wrapped(g, lw + 2, 7, g->cols - lw - 4, g->rows - 10, help, st[ST_TEXT]);
            }
            n++;
        }
    }
    docs.matches = n;
    if (!n) grid_print(g, lw + 2, 3, tr(S_AR_NO_WORD), st[ST_WARM]);
    if (docs.selected >= n) docs.selected = 0;
}

void docs_input(ArenaSession *s, App *app)
{
    (void)app;
    find_page(s);
    edit_search();
    if (docs.query[0]) {
        if (key_hit(KEY_UP) && docs.selected > 0) docs.selected--;
        if (key_hit(KEY_DOWN) && docs.selected + 1 < docs.matches) docs.selected++;
        return;
    }
    if (key_hit(KEY_UP)) turn_page(docs.page - 1);
    if (key_hit(KEY_DOWN)) turn_page(docs.page + 1);
    docs.scroll += reading_delta(10);
    key_discard_text();
}

void docs_draw(ArenaSession *s, Grid *g)
{
    find_page(s);
    const Style *st = arena_styles();
    static Split split;
    const SplitRow columns = split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{34, 20}, {0, 40}});
    const int lw = columns.size[0];
    grid_window(g, 0, 1, lw, g->rows - 3, tr(S_AR_WIN_DOCS), BOX_SINGLE, st[ST_FRAME]);
    if (docs.query[0]) {
        draw_search(&s->match.arena, g, lw, st);
        split_show(g, &columns, 1, g->rows - 3);
        return;
    }
    for (int i = 0; i < arena_doc_count(); i++) {
        grid_print_n(g, 2, 2 + i, arena_doc_title(i), lw - 4, i == docs.page ? st[ST_SEL] : st[ST_TEXT]);
    }
    grid_window(g, lw, 1, g->cols - lw, g->rows - 3, arena_doc_title(docs.page), BOX_SINGLE, st[ST_FRAME]);
    page_view_draw(g, lw + 2, 2, g->cols - lw - 4, g->rows - 5, arena_doc_body(docs.page), &docs.scroll);
    split_show(g, &columns, 1, g->rows - 3);
}
