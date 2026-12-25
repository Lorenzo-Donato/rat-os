/* An exercise: the code on the left and, on the right, what F2, F3 and F4
 * show. F1 takes the screen for the chapter's theory. */
#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "scenes/memories/state.h"
#include "scenes/mentor_view.h"
#include "scenes/page_view.h"
#include "scenes/snapshot_view.h"
#include "scenes/todo_notes.h"
#include "term/split.h"
#include "term/utf8.h"

#define CHECK_AFTER 0.8 /* seconds without typing */

enum { TOP = 3, HEAP_H = 5, GUESS_H = 3, STATUS_H = 2 };

/* The code, and what is beside it. */
static SplitRow columns_of(const Grid *g)
{
    static Split split;
    return split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{0, 36}, {g->cols * 44 / 100, 30}});
}

static int height_of(const Grid *g)
{
    return g->rows - 1 - STATUS_H - TOP;
}

static bool predicting(void)
{
    return memories_open_one()->mode == MEM_PREDICT;
}

/* --- input ------------------------------------------------------------------------- */

static void show(App *app, MemoryTab tab)
{
    MemoriesView *v = &memories_view;
    const bool memory = tab == TAB_MEMORY || tab == TAB_DEBUG;
    if (memory && !memories_may_look()) {
        memories_say("%s", tr(S_MR_FIRST_GUESS));
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    v->tab = tab;
    v->focus = false;
    beeper_play(&app->beeper, BEEP_KEY);
}

static void go_next(void)
{
    const int next = memories_next(memories_progress(), memories_view.exercise);
    const int target = next >= 0 ? next : (memories_view.exercise + 1) % MEMORIES_EXERCISES;
    if (memories_leave_exercise(1)) {
        memories_open(target);
    }
}

/* ESC closes one thing at a time. */
static void step_back(void)
{
    MemoriesView *v = &memories_view;
    if (v->focus) {
        v->focus = false;
    } else if (v->tab != TAB_EDITOR) {
        v->tab = TAB_EDITOR;
    } else if (memories_leave_exercise(2)) {
        v->place = PLACE_ARCHIVE;
        v->theory_open = false;
        v->status[0] = 0;
        memories_save(); /* where the player was */
    }
}

/* The keys that are not the editor's. False if the frame is over. */
static bool commands(App *app)
{
    MemoriesView *v = &memories_view;
    if (IsKeyPressed(KEY_ESCAPE) && !editor_view_escape(&v->ed)) {
        step_back();
        return false;
    }
    for (int tab = 0; tab < 4; tab++) {
        if (key_f(tab + 1)) {
            show(app, (MemoryTab)tab);
            return false;
        }
    }
    if (key_f(8)) {
        go_next();
        return false;
    }
    if (key_run()) {
        memories_run(app);
        return false;
    }
    if (key_f(6)) {
        v->hint = mentor_more((Subject){ACTIVITY_EXERCISE, v->exercise}, v->hint);
        v->tab = TAB_EDITOR;
        v->focus = false;
        v->mission_scroll = 0;
    }
    if (key_focus()) {
        v->focus = !v->focus;
        v->tab = TAB_EDITOR;
    }
    if (key_ctrl() && IsKeyPressed(KEY_S)) {
        memories_keep_source(false);
    }
    if (key_ctrl() && IsKeyPressed(KEY_R)) {
        memories_start_over();
    }
    return true;
}

/* The page keys belong to the panel beside the code. */
static void panel_keys(App *app)
{
    MemoriesView *v = &memories_view;
    const int page = key_page();
    if (v->tab == TAB_EDITOR) {
        v->mission_scroll += page * 5;
        return;
    }
    if (page != 0) {
        memories_go_to_step(app, v->step + page);
    } else if (key_ctrl() && IsKeyPressed(KEY_J)) {
        if (v->event_count == 0) {
            memories_say("%s", tr(v->has_report ? S_MR_NO_CHANGES : S_MR_RUN_FIRST));
        } else {
            memories_go_to_step(app, heap_ledger_jump(v->events, v->event_count, v->step, key_shift() ? -1 : 1));
        }
    }
}

/* The code of a prediction is only read; what is typed is the answer. */
static void guess_input(App *app)
{
    MemoriesView *v = &memories_view;
    size_t n = strlen(v->guess);
    if (key_hit(KEY_UP)) {
        buffer_move_up(&v->ed.buf, false);
    }
    if (key_hit(KEY_DOWN)) {
        buffer_move_down(&v->ed.buf, false);
    }
    if (key_enter()) {
        key_discard_text();
        memories_run(app);
        return;
    }
    if (key_hit(KEY_BACKSPACE)) {
        while (n > 0 && ((unsigned char)v->guess[n - 1] & 0xC0) == 0x80) {
            n--;
        }
        v->guess[n > 0 ? n - 1 : 0] = 0;
        n = strlen(v->guess);
    }
    for (int c = key_char(); c != 0; c = key_char()) {
        char glyph[8] = "";
        utf8_encode((uint32_t)c, glyph);
        if (c >= ' ' && !key_ctrl() && n + strlen(glyph) + 1 < sizeof v->guess) {
            snprintf(v->guess + n, sizeof v->guess - n, "%s", glyph);
            n = strlen(v->guess);
        }
    }
}

static void editor_input(App *app, double dt)
{
    MemoriesView *v = &memories_view;
    if (editor_view_input(&v->ed, app) != 0) {
        v->edited = v->unchecked = true;
        v->ed.error = 0;
        v->idle = 0.0;
        v->status[0] = 0;
    }
    v->idle += dt;
    if (v->unchecked && v->idle > CHECK_AFTER) {
        memories_check_source();
    }
}

void exercise_input(App *app, double dt)
{
    MemoriesView *v = &memories_view;
    if (v->lang != i18n_lang()) {
        memories_swap_language();
    }
    if (!commands(app)) {
        key_discard_text();
        return;
    }
    if (v->tab == TAB_THEORY) {
        v->theory_scroll += reading_delta(app->grid.rows - 8) + key_hit(KEY_DOWN) - key_hit(KEY_UP);
        key_discard_text();
        return;
    }
    panel_keys(app);
    if (predicting()) {
        guess_input(app);
    } else {
        editor_input(app, dt);
    }
    const VmSnapshot *s = memory_snapshot(v->has_report ? &v->report : NULL, v->step);
    v->ed.mark = s != NULL && s->file == 0 && !v->edited && v->tab != TAB_EDITOR ? s->line : 0;
    const SplitRow columns = columns_of(&app->grid);
    const int rows = v->focus ? app->grid.rows - 4 : height_of(&app->grid) - 2;
    const int cols = (v->focus ? app->grid.cols : columns.size[0]) - 2 - EDITOR_GUTTER;
    if (v->ed.mark > 0) {
        editor_view_reveal(&v->ed, v->ed.mark, rows, cols);
    } else {
        editor_view_follow(&v->ed, rows, cols);
    }
}

/* --- drawing ----------------------------------------------------------------------- */

/* Beside the memory of the step where the program stopped: why it did. */
static const char *stop_reason(void)
{
    const MemoriesView *v = &memories_view;
    const bool memory = v->tab == TAB_MEMORY || v->tab == TAB_DEBUG;
    if (!memory || !v->has_report || v->edited || v->step != memories_last_step()) {
        return NULL;
    }
    if (predicting() && v->verdict != VERDICT_DONE) {
        return NULL; /* it is what was asked */
    }
    const VmResult *vm = &v->report.vm;
    return !vm->ok ? vm->diag.msg : vm->leaked_blocks > 0 ? vm->leak.msg : NULL;
}

/* What the compiler says of the text being typed, or the last message. */
static void draw_status(Grid *g)
{
    const MemoriesView *v = &memories_view;
    char line[VM_MSG_BYTES + 64];
    PaletteIndex color = PAL_AMBER;
    if (v->ed.error > 0) {
        snprintf(line, sizeof line, tr(S_STUDIO_LINT), v->mistake.line, v->mistake.msg);
        color = PAL_FAULT;
    } else if (v->status[0] == 0 && stop_reason() != NULL) {
        snprintf(line, sizeof line, "%s", stop_reason());
        color = PAL_FAULT;
    } else {
        i18n_key_names(v->status, line, sizeof line);
    }
    grid_print_wrapped(g, 1, g->rows - 1 - STATUS_H, g->cols - 2, STATUS_H, line, memories_ink(color));
}

static void draw_guess(Grid *g, int x, int y, int w)
{
    const MemoriesView *v = &memories_view;
    grid_pane(g, x, y, w, GUESS_H, tr(S_MR_GUESS), BOX_SINGLE, memories_ink(PAL_AMBER));
    const int room = w - 5;
    const int length = (int)utf8_length(v->guess);
    const char *text = v->guess;
    for (int skip = length - room; skip > 0; skip--) { /* the end of a long answer */
        uint32_t cp;
        text += utf8_decode(text, &cp);
    }
    const int used = grid_print_n(g, x + 2, y + 1, text, room, memories_ink(PAL_SIGNAL));
    grid_put(g, x + 2 + used, y + 1, 0x2588, memories_ink(PAL_AMBER));
}

static void draw_mission(Grid *g, int x, int y, int w, int h)
{
    if (predicting()) {
        h -= GUESS_H;
        draw_guess(g, x, y + h, w);
    }
    grid_pane(g, x, y, w, h, tr(S_MR_WIN_MISSION), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    page_view_draw(g, x + 2, y + 1, w - 4, h - 2, memories_mission_page(), &memories_view.mission_scroll);
}

static void draw_side(Grid *g, int x, int w)
{
    static Split split;
    if (memories_view.tab == TAB_MEMORY) {
        inspector_draw_memory(g, x, TOP, w, height_of(g));
        return;
    }
    const SplitRow lines = split_lines(&split, TOP, height_of(g), 0, 2, (SplitPane[]){{HEAP_H, 3}, {0, 9}});
    inspector_draw_heap(g, x, lines.at[0], w, lines.size[0]);
    if (memories_view.tab == TAB_DEBUG) {
        inspector_draw_debug(g, x, lines.at[1], w, lines.size[1]);
    } else {
        draw_mission(g, x, lines.at[1], w, lines.size[1]);
    }
    split_show(g, &lines, x, x + w - 1);
}

static StrId help_line(void)
{
    switch (memories_view.tab) {
    case TAB_THEORY: return S_MR_HELP_THEORY;
    case TAB_EDITOR: return predicting() ? S_MR_HELP_PREDICT : S_MR_HELP_EDITOR;
    default: return S_MR_HELP_STEPS;
    }
}

/* "Exercise 04.03 — Dynamic allocation", and the four tabs. */
static void draw_heading(Grid *g)
{
    const MemoriesView *v = &memories_view;
    char label[8];
    char line[160];
    memories_label(v->exercise, label, sizeof label);
    snprintf(line, sizeof line, tr(S_MR_EXERCISE), label, memories_open_one()->mission.title[i18n_lang()]);
    grid_print_n(g, 1, 2, line, g->cols - 2, memories_ink(PAL_SIGNAL));
    static const MemoryTab order[] = {TAB_THEORY, TAB_EDITOR, TAB_MEMORY, TAB_DEBUG};
    const char *p = tr(S_MR_TABS);
    int x = g->cols - 1 - (int)utf8_length(p);
    int part = 0;
    uint32_t cp;
    size_t used;
    for (; (used = utf8_decode(p, &cp)) > 0; p += used, x++) {
        part += cp == 0xB7;
        const bool open = cp != 0xB7 && order[part] == v->tab;
        grid_put(g, x, 1, cp, memories_ink(open ? PAL_SIGNAL : PAL_DIM));
    }
}

static void draw_code(Grid *g, int x, int y, int w, int h)
{
    static char text[MEMORIES_SOURCE_MAX];
    MemoriesView *v = &memories_view;
    LiveCode live;
    memories_live(&live, text, sizeof text);
    todo_notes(&v->ed, memories_open_one()->mode >= MEM_REPAIR ? &live : NULL);
    editor_view_draw(&v->ed, g, x, y, w, h, "missao.c", !predicting()); /* as the messages call it */
}

void exercise_draw(Grid *g)
{
    MemoriesView *v = &memories_view;
    if (v->focus) {
        draw_code(g, 0, 0, g->cols, g->rows - 2);
        grid_print_n(g, 1, g->rows - 2, v->ed.error > 0 ? v->mistake.msg : v->status, g->cols - 2,
                     memories_ink(v->ed.error > 0 ? PAL_FAULT : PAL_AMBER));
        grid_print_n(g, 1, g->rows - 1, tr(S_FOCUS_HELP), g->cols - 2, memories_ink(PAL_DIM));
        return;
    }
    memories_draw_bars(g, memories_chapter_of(v->exercise), help_line());
    draw_heading(g);
    draw_status(g);
    const int h = height_of(g);
    if (v->tab == TAB_THEORY) {
        const int w = g->cols < 84 ? g->cols : 84; /* long lines are hard to read */
        const int x = (g->cols - w) / 2;
        grid_window(g, x, TOP, w, h, tr(S_MR_WIN_THEORY), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
        page_view_draw(g, x + 2, TOP + 1, w - 4, h - 2, memories_theory_page(v->exercise), &v->theory_scroll);
        return;
    }
    const SplitRow columns = columns_of(g);
    draw_code(g, columns.at[0], TOP, columns.size[0], h);
    draw_side(g, columns.at[1], columns.size[1]);
    split_show(g, &columns, TOP, TOP + h - 1);
}
