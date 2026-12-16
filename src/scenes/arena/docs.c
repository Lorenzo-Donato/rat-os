#include "scenes/arena/docs.h"

#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/doc_pages.h"
#include "scenes/arena/ui.h"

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
    if (key_hit(KEY_PAGE_DOWN)) docs.scroll += 10;
    if (key_hit(KEY_PAGE_UP)) docs.scroll = docs.scroll > 10 ? docs.scroll - 10 : 0;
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
    /* scroll by skipping whole wrapped lines: draw into a tall scratch area */
    static Grid scratch;
    if (scratch.cells == NULL && !grid_init(&scratch, SCREEN_COLS, 120)) {
        return;
    }
    grid_clear(&scratch, st[ST_TEXT]);
    int used = grid_print_wrapped(&scratch, 0, 0, SCREEN_COLS - lw - 4, 120, arena_doc_body(docs.page), st[ST_TEXT]);
    int rows = SCREEN_ROWS - 5;
    if (docs.scroll > used - rows) {
        docs.scroll = used - rows > 0 ? used - rows : 0;
    }
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < SCREEN_COLS - lw - 4; c++) {
            const Cell *cell = grid_at_const(&scratch, c, r + docs.scroll);
            if (cell != NULL) {
                grid_put(g, lw + 2 + c, 2 + r, cell->cp, cell->style);
            }
        }
    }
}
