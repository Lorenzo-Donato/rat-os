#include "scenes/arena/docs.h"

#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/doc_pages.h"
#include "scenes/arena/ui.h"
#include "scenes/page_view.h"

typedef struct {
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

void docs_input(ArenaSession *s, App *app)
{
    (void)app;
    find_page(s);
    if (key_hit(KEY_UP)) turn_page(docs.page - 1);
    if (key_hit(KEY_DOWN)) turn_page(docs.page + 1);
    docs.scroll += reading_delta(10);
    key_discard_text();
}

void docs_draw(ArenaSession *s, Grid *g)
{
    find_page(s);
    const Style *st = arena_styles();
    int lw = 34;
    grid_window(g, 0, 1, lw, SCREEN_ROWS - 3, tr(S_AR_WIN_DOCS), BOX_SINGLE, st[ST_FRAME]);
    for (int i = 0; i < arena_doc_count(); i++) {
        grid_print_n(g, 2, 2 + i, arena_doc_title(i), lw - 4, i == docs.page ? st[ST_SEL] : st[ST_TEXT]);
    }
    grid_window(g, lw, 1, SCREEN_COLS - lw, SCREEN_ROWS - 3, arena_doc_title(docs.page), BOX_SINGLE, st[ST_FRAME]);
    page_view_draw(g, lw + 2, 2, SCREEN_COLS - lw - 4, SCREEN_ROWS - 5, arena_doc_body(docs.page), &docs.scroll);
}
