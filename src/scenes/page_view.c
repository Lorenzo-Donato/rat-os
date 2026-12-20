#include "scenes/page_view.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "core/i18n.h"
#include "scenes/code_line.h"

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

typedef enum {
    PAGE_CODE,
    PAGE_HEADING,
    PAGE_TEXT,
} PageKind;

/* Reads one line of the page: applies the key names, classifies it and
 * leaves the text to draw in shown. */
static bool page_line(const char **body, char *shown, size_t size, PageKind *kind)
{
    if (**body == 0) {
        return false;
    }
    char line[2048];
    size_t len = strcspn(*body, "\n");
    snprintf(line, sizeof line, "%.*s", (int)(len < sizeof line ? len : sizeof line - 1), *body);
    i18n_key_names(line, shown, size);
    if (strncmp(shown, "  ", 2) == 0) {
        *kind = PAGE_CODE;
    } else if (strncmp(shown, "# ", 2) == 0) {
        *kind = PAGE_HEADING;
    } else {
        *kind = PAGE_TEXT;
    }
    *body += len + ((*body)[len] == '\n');
    return true;
}

static Style page_style(PageKind kind)
{
    return ink(kind == PAGE_HEADING ? PAL_AMBER : PAL_SIGNAL);
}

static const char *page_text(const char *shown, PageKind kind)
{
    return kind == PAGE_HEADING ? shown + 2 : shown;
}

/* How many rows the whole page takes, wrapped at w columns. */
static int page_rows(int w, const char *body)
{
    char shown[2048];
    PageKind kind;
    int rows = 0;
    while (page_line(&body, shown, sizeof shown, &kind)) {
        if (kind == PAGE_CODE) {
            rows++;
            continue;
        }
        int used = grid_print_slice(NULL, 0, 0, w, 0, 1 << 20, page_text(shown, kind), page_style(kind));
        rows += used > 0 ? used : 1; /* an empty line */
    }
    return rows;
}

/* Draws the rows of the page that fall inside the window. */
static void page_draw_rows(Grid *g, int x, int y, int w, int h, const char *body, int scroll)
{
    char shown[2048];
    PageKind kind;
    bool in_comment = false;
    int row = 0;
    const int end = scroll + h;
    while (page_line(&body, shown, sizeof shown, &kind)) {
        if (kind == PAGE_CODE) {
            unsigned char kinds[BUFFER_LINE_BYTES] = {0};
            int count;
            const KnownWord *words = bot_words(&count);
            highlight_line(shown, kinds, &in_comment, words, count);
            if (row >= scroll && row < end) {
                code_line_draw(g, x, y + row - scroll, 0, w, shown, kinds, PAL_BG);
            }
            row++;
            continue;
        }
        const char *text = page_text(shown, kind);
        const Style style = page_style(kind);
        int used = grid_print_slice(NULL, 0, 0, w, 0, 1 << 20, text, style);
        if (used == 0) {
            used = 1;
        }
        if (row < end && row + used > scroll) {
            int skip = scroll > row ? scroll - row : 0;
            int visible = end - (row + skip);
            int remaining = used - skip;
            int take = visible < remaining ? visible : remaining;
            if (take > 0) {
                grid_print_slice(g, x, y + row + skip - scroll, w, skip, take, text, style);
            }
        }
        row += used;
    }
}

void page_view_draw(Grid *g, int x, int y, int w, int h, const char *body, int *scroll)
{
    if (w <= 0 || h <= 0) {
        return;
    }
    int rows = page_rows(w, body);
    int last = rows > h ? rows - h : 0;
    *scroll = *scroll < 0 ? 0 : *scroll > last ? last : *scroll;
    grid_fill(g, x, y, w, h, ' ', ink(PAL_SIGNAL));
    page_draw_rows(g, x, y, w, h, body, *scroll);
    if (*scroll < last) {
        grid_put(g, x + w, y + h - 1, 0x2193 /* ↓ */, ink(PAL_AMBER));
    }
    if (*scroll > 0) {
        grid_put(g, x + w, y, 0x2191 /* ↑ */, ink(PAL_AMBER));
    }
}
