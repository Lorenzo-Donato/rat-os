#include "scenes/page_view.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "core/i18n.h"
#include "scenes/code_line.h"

#define PAGE_ROWS 200
#define PAGE_COLS 100

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

static void draw_code(Grid *g, int y, int w, const char *line, bool *in_comment)
{
    unsigned char kinds[BUFFER_LINE_BYTES] = {0};
    int count;
    const KnownWord *words = bot_words(&count);
    highlight_line(line, kinds, in_comment, words, count);
    code_line_draw(g, 0, y, 0, w, line, kinds, PAL_BG);
}

/* Draws the whole page from row 0. Returns its height. */
static int draw_all(Grid *g, int w, const char *body)
{
    int y = 0;
    bool in_comment = false;
    while (*body != 0 && y < PAGE_ROWS) {
        char line[2048];
        char shown[2048];
        size_t len = strcspn(body, "\n");
        snprintf(line, sizeof line, "%.*s", (int)(len < sizeof line ? len : sizeof line - 1), body);
        i18n_key_names(line, shown, sizeof shown);
        if (strncmp(shown, "  ", 2) == 0) {
            draw_code(g, y++, w, shown, &in_comment);
        } else if (strncmp(shown, "# ", 2) == 0) {
            y += grid_print_wrapped(g, 0, y, w, PAGE_ROWS - y, shown + 2, ink(PAL_AMBER));
        } else {
            int rows = grid_print_wrapped(g, 0, y, w, PAGE_ROWS - y, shown, ink(PAL_SIGNAL));
            y += rows > 0 ? rows : 1; /* an empty line */
        }
        body += len + (body[len] == '\n');
    }
    return y;
}

void page_view_draw(Grid *g, int x, int y, int w, int h, const char *body, int *scroll)
{
    static Grid page;
    if (page.cells == NULL && !grid_init(&page, PAGE_COLS, PAGE_ROWS)) {
        return;
    }
    grid_clear(&page, ink(PAL_SIGNAL));
    int rows = draw_all(&page, w, body);
    int last = rows > h ? rows - h : 0;
    *scroll = *scroll < 0 ? 0 : *scroll > last ? last : *scroll;
    for (int r = 0; r < h; r++) {
        for (int c = 0; c < w; c++) {
            const Cell *cell = grid_at_const(&page, c, r + *scroll);
            if (cell != NULL) {
                grid_put(g, x + c, y + r, cell->cp, cell->style);
            }
        }
    }
    if (*scroll < last) {
        grid_put(g, x + w, y + h - 1, 0x2193 /* ↓ */, ink(PAL_AMBER));
    }
    if (*scroll > 0) {
        grid_put(g, x + w, y, 0x2191 /* ↑ */, ink(PAL_AMBER));
    }
}
