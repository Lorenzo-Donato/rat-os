#include "scenes/arena/docs.h"

#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/doc_pages.h"
#include "scenes/arena/ui.h"
#include "scenes/page_view.h"

typedef struct {
    int page;
    int scroll;
} DocsView;

static DocsView docs;

static void turn_page(int page)
{
    if (page >= 0 && page < arena_doc_count()) {
        docs.page = page;
        docs.scroll = 0;
    }
}

void docs_input(ArenaSession *s, App *app)
{
    (void)s;
    (void)app;
    if (key_hit(KEY_UP)) turn_page(docs.page - 1);
    if (key_hit(KEY_DOWN)) turn_page(docs.page + 1);
    docs.scroll += key_page() * 10;
    key_discard_text();
}

void docs_draw(ArenaSession *s, Grid *g)
{
    (void)s;
    const Style *st = arena_styles();
    int lw = 34;
    grid_window(g, 0, 1, lw, SCREEN_ROWS - 3, tr(S_AR_WIN_DOCS), BOX_SINGLE, st[ST_FRAME]);
    for (int i = 0; i < arena_doc_count(); i++) {
        grid_print_n(g, 2, 2 + i, arena_doc_title(i), lw - 4, i == docs.page ? st[ST_SEL] : st[ST_TEXT]);
    }
    grid_window(g, lw, 1, SCREEN_COLS - lw, SCREEN_ROWS - 3, arena_doc_title(docs.page), BOX_SINGLE, st[ST_FRAME]);
    page_view_draw(g, lw + 2, 2, SCREEN_COLS - lw - 4, SCREEN_ROWS - 5, arena_doc_body(docs.page), &docs.scroll);
}
