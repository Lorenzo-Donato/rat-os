/* The archive: every exercise by sector, and at the end the sandbox and the
 * native laboratory. */
#include <stdio.h>

#include "app/keys.h"
#include "scenes/memories/state.h"
#include "scenes/page_view.h"
#include "scenes/scenes.h"
#include "term/split.h"

enum { LAB_ITEM = MEMORIES_EXERCISES, NATIVE_ITEM, ITEMS, TOP = 3 };
/* Each chapter has a heading, and the two last items one blank line before them. */
enum { ROWS = MEMORIES_CHAPTERS + ITEMS + 1 };

/* The list, and what is told of the item chosen. */
static SplitRow columns_of(const Grid *g)
{
    static Split split;
    return split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{g->cols / 2, 30}, {0, 34}});
}

static int list_w(const Grid *g)
{
    const SplitRow columns = columns_of(g);
    return columns.size[0];
}

static int list_rows(const Grid *g)
{
    return g->rows - 3 - TOP - 2;
}

/* Where an item is in the whole list, headings counted. */
static int row_of(int item)
{
    return item >= LAB_ITEM ? ROWS - ITEMS + item : item + memories_chapter_of(item) + 1;
}

static int first_row(const Grid *g)
{
    const int rows = list_rows(g);
    int first = row_of(memories_view.selected) - rows / 2;
    first = first > ROWS - rows ? ROWS - rows : first;
    return first < 0 ? 0 : first;
}

/* The item on a row, or -1 for a heading. */
static int item_at(int row)
{
    for (int i = 0; i < ITEMS; i++) {
        if (row_of(i) == row) {
            return i;
        }
    }
    return -1;
}

/* --- input ------------------------------------------------------------------------- */

static void open_selected(App *app)
{
    MemoriesView *v = &memories_view;
    beeper_play(&app->beeper, BEEP_TICK);
    if (v->selected == LAB_ITEM) {
        lab_enter();
    } else if (v->selected == NATIVE_ITEM) {
        native_enter();
    } else {
        memories_open(v->selected);
    }
}

static void choose(App *app, int item)
{
    MemoriesView *v = &memories_view;
    if (item >= 0 && item < ITEMS && item != v->selected) {
        v->selected = item;
        v->theory_scroll = 0;
        v->status[0] = 0;
        beeper_play(&app->beeper, BEEP_KEY);
    }
}

/* To the first exercise of a chapter near; down from the last, the sandbox. */
static void move_chapter(App *app, int dir)
{
    const int selected = memories_view.selected;
    const int chapter = (selected >= LAB_ITEM ? MEMORIES_CHAPTERS : memories_chapter_of(selected)) + dir;
    if (chapter >= 0 && chapter < MEMORIES_CHAPTERS) {
        choose(app, memories_first(chapter));
    } else if (chapter == MEMORIES_CHAPTERS && !memories_view.theory_open) {
        choose(app, LAB_ITEM);
    }
}

/* Up and down go through the exercises; with the theory open, chapters. */
static void move(App *app, int dir)
{
    MemoriesView *v = &memories_view;
    if (!v->theory_open) {
        choose(app, v->selected + dir);
        return;
    }
    move_chapter(app, dir);
}

static void pointer_input(App *app)
{
    const Grid *g = &app->grid;
    const GridPointer *p = &app->pointer;
    const int row = p->y - TOP - 1;
    if (memories_view.theory_open || p->x < 1 || p->x >= list_w(g) - 1 || row < 0 || row >= list_rows(g)) {
        return;
    }
    if (p->wheel != 0) {
        move(app, p->wheel > 0 ? -1 : 1);
        return;
    }
    const int item = p->pressed ? item_at(first_row(g) + row) : -1;
    if (item >= 0 && item == memories_view.selected) {
        open_selected(app);
    } else {
        choose(app, item);
    }
}

void archive_input(App *app)
{
    MemoriesView *v = &memories_view;
    const int page = key_hit(KEY_PAGE_DOWN) - key_hit(KEY_PAGE_UP);
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (v->theory_open) {
            v->theory_open = false;
        } else {
            app->next_scene = SCENE_DESK;
        }
    } else if (key_f(1) && v->selected < LAB_ITEM) {
        v->theory_open = !v->theory_open;
        v->theory_scroll = 0;
    } else if (key_hit(KEY_UP)) {
        move(app, -1);
    } else if (key_hit(KEY_DOWN)) {
        move(app, 1);
    } else if (key_f(8)) {
        const int next = memories_next(memories_progress(), v->selected >= LAB_ITEM ? MEMORIES_EXERCISES - 1 : v->selected);
        choose(app, next);
    } else if (IsKeyPressed(KEY_S) && !key_ctrl()) {
        lab_enter();
    } else if (IsKeyPressed(KEY_N) && !key_ctrl()) {
        native_enter();
    } else if (key_enter()) {
        open_selected(app);
    } else if (v->theory_open) {
        v->theory_scroll += reading_delta(app->grid.rows - 8);
    } else if (page != 0) {
        move_chapter(app, page);
    } else {
        pointer_input(app);
    }
    key_discard_text();
}

/* --- drawing ----------------------------------------------------------------------- */

static void draw_heading(Grid *g, int chapter, int y, int w)
{
    const MemoryChapter *c = memories_chapter(chapter);
    const int done = memories_done_in(memories_progress(), chapter);
    char line[96];
    snprintf(line, sizeof line, "%02d %s", c->number, c->name);
    grid_print_n(g, 2, y, line, w - 10, memories_ink(PAL_AMBER));
    snprintf(line, sizeof line, "%d/%d", done, c->count);
    grid_print(g, w - 6, y, line, memories_ink(done == c->count ? PAL_SIGNAL : PAL_DIM));
}

static void draw_item(Grid *g, int item, int y, int w)
{
    char line[128];
    const bool chosen = item == memories_view.selected;
    const bool lab = item >= LAB_ITEM;
    const bool done = !lab && memories_progress()->entry[item].done;
    const Style ink = chosen ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : memories_ink(done ? PAL_SIGNAL : PAL_PHOSPHOR);
    if (lab) {
        snprintf(line, sizeof line, "\xe2\x96\xb8 %s", tr(item == LAB_ITEM ? S_MR_LAB : S_MR_NV)); /* ▸ */
    } else {
        char label[8];
        memories_label(item, label, sizeof label);
        snprintf(line, sizeof line, "%s %s %s", done ? "\xe2\x97\x8f" : "\xe2\x97\x8b", label, /* ● ○ */
                 memories_at(item)->mission.title[i18n_lang()]);
    }
    grid_hline(g, 2, y, w - 4, ' ', ink);
    grid_print_n(g, 3, y, line, w - 6, ink);
}

static void draw_list(Grid *g)
{
    const int w = list_w(g);
    const int rows = list_rows(g);
    const int first = first_row(g);
    char title[48];
    snprintf(title, sizeof title, tr(S_MR_ARCHIVE), memories_done(memories_progress()), MEMORIES_EXERCISES);
    grid_pane(g, 0, TOP, w, rows + 2, title, BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    for (int c = 0; c < MEMORIES_CHAPTERS; c++) {
        const int row = row_of(memories_first(c)) - 1 - first;
        if (row >= 0 && row < rows) {
            draw_heading(g, c, TOP + 1 + row, w);
        }
    }
    for (int i = 0; i < ITEMS; i++) {
        const int row = row_of(i) - first;
        if (row >= 0 && row < rows) {
            draw_item(g, i, TOP + 1 + row, w);
        }
    }
    if (first > 0) {
        grid_put(g, w - 2, TOP + 1, 0x2191, memories_ink(PAL_DIM));
    }
    if (first + rows < ROWS) {
        grid_put(g, w - 2, TOP + rows, 0x2193, memories_ink(PAL_DIM));
    }
}

/* One cell of the archive for each exercise of the sector. */
static void draw_cells(Grid *g, int x, int y, int chapter)
{
    const int first = memories_first(chapter);
    for (int i = 0; i < memories_chapter(chapter)->count; i++) {
        const bool done = memories_progress()->entry[first + i].done;
        const Style ink = memories_ink(done ? PAL_SIGNAL : PAL_DIM);
        grid_put(g, x + i * 4, y, '[', ink);
        grid_put(g, x + i * 4 + 1, y, done ? 0x2588 : 0xB7, ink);
        grid_put(g, x + i * 4 + 2, y, ']', ink);
    }
}

static int paragraph(Grid *g, int x, int y, int w, int last, const char *text, PaletteIndex color)
{
    if (y > last) {
        return y;
    }
    return y + grid_print_wrapped(g, x, y, w, last - y + 1, text, memories_ink(color)) + 1;
}

static void draw_exercise(Grid *g, int x, int y, int w, int last, int item)
{
    const MemoryExercise *e = memories_at(item);
    const int chapter = memories_chapter_of(item);
    const MemoryChapter *c = memories_chapter(chapter);
    const MemoryEntry *entry = &memories_progress()->entry[item];
    const Lang lang = i18n_lang();
    char line[160];
    y = paragraph(g, x, y, w, last, c->sector[lang], PAL_PHOSPHOR);
    draw_cells(g, x, y++, chapter);
    const int done = memories_done_in(memories_progress(), chapter);
    snprintf(line, sizeof line, tr(S_MR_PROGRESS), done, c->count);
    grid_print_n(g, x, y, done == c->count ? tr(S_MR_RECOVERED) : line, w, memories_ink(PAL_DIM));
    y += 2;
    y = paragraph(g, x, y, w, last, c->topic[lang], PAL_AMBER);
    snprintf(line, sizeof line, "%s · %s", tr(memories_mode_name(e->mode)), e->mission.title[lang]);
    y = paragraph(g, x, y, w, last, line, PAL_SIGNAL) - 1;
    y = paragraph(g, x, y, w, last, tr(memories_mode_how(e->mode)), PAL_PHOSPHOR);
    if (entry->done && e->mode == MEM_OPTIMIZE && entry->best >= 0) {
        snprintf(line, sizeof line, tr(e->max_steps > 0 ? S_MR_BEST_STEPS : S_MR_BEST), entry->best);
        paragraph(g, x, y, w, last, line, PAL_SIGNAL);
    }
}

static void draw_details(Grid *g)
{
    const int x = list_w(g);
    const int w = g->cols - x;
    const int h = list_rows(g) + 2;
    const int item = memories_view.selected;
    char title[48];
    if (item >= LAB_ITEM) {
        const bool lab = item == LAB_ITEM;
        grid_pane(g, x, TOP, w, h, tr(lab ? S_MR_LAB : S_MR_NV), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
        const int y = paragraph(g, x + 2, TOP + 2, w - 4, TOP + h - 2, tr(lab ? S_MR_LAB_ABOUT : S_MR_NV_ABOUT), PAL_SIGNAL);
        paragraph(g, x + 2, y, w - 4, TOP + h - 2, tr(lab ? S_MR_LAB_MODEL : S_MR_NV_NOTE), PAL_AMBER);
        return;
    }
    snprintf(title, sizeof title, tr(S_MR_SECTOR), memories_chapter(memories_chapter_of(item))->number);
    grid_pane(g, x, TOP, w, h, title, BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    const int foot = TOP + h - 4;
    draw_exercise(g, x + 2, TOP + 2, w - 4, foot - 2, item);
    grid_print_wrapped(g, x + 2, foot, w - 4, 3, tr(S_MR_FREE), memories_ink(PAL_DIM));
}

void archive_draw(Grid *g)
{
    MemoriesView *v = &memories_view;
    if (v->theory_open) {
        const int w = g->cols < 84 ? g->cols : 84;
        const int x = (g->cols - w) / 2;
        const int h = g->rows - 1 - TOP;
        memories_draw_bars(g, memories_chapter_of(v->selected), S_MR_HELP_ARCHIVE_THEORY);
        grid_window(g, x, TOP, w, h, tr(S_MR_WIN_THEORY), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
        page_view_draw(g, x + 2, TOP + 1, w - 4, h - 2, memories_theory_page(v->selected), &v->theory_scroll);
        return;
    }
    memories_draw_bars(g, -1, S_MR_HELP_ARCHIVE);
    draw_list(g);
    draw_details(g);
    const SplitRow columns = columns_of(g);
    split_show(g, &columns, TOP, TOP + list_rows(g) + 1);
    grid_print_wrapped(g, 1, g->rows - 3, g->cols - 2, 2, v->status[0] != 0 ? v->status : tr(S_MR_LORE),
                       memories_ink(v->status[0] != 0 ? PAL_AMBER : PAL_DIM));
}
