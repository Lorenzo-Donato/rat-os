/* The native laboratory on the screen: a load, and what each real allocator
 * makes of it on this computer. */
#include <stdio.h>

#include "app/keys.h"
#include "scenes/memories/state.h"
#include "term/split.h"

enum { TOP = 4, LIST_H = NATIVE_LOADS + 2, LOW = TOP + LIST_H };
enum { NAME_X = 2, FIGURES_X = 22, BAR_X = FIGURES_X + 9 };

static const struct {
    StrId name, about;
} loads[NATIVE_LOADS] = {
    [NATIVE_SAME] = {S_MR_NV_SAME, S_MR_NV_SAME_ABOUT},          [NATIVE_MIXED] = {S_MR_NV_MIXED, S_MR_NV_MIXED_ABOUT},
    [NATIVE_BURST] = {S_MR_NV_BURST, S_MR_NV_BURST_ABOUT},       [NATIVE_THREADS] = {S_MR_NV_THREADS, S_MR_NV_THREADS_ABOUT},
    [NATIVE_HOLES] = {S_MR_NV_HOLES, S_MR_NV_HOLES_ABOUT},       [NATIVE_CLASSES] = {S_MR_NV_CLASSES, S_MR_NV_CLASSES_ABOUT},
};

static const char *allocator_name(int load, int allocator)
{
    const NativeResult *r = &memories_view.native.result[load][allocator];
    switch (allocator) {
    case NATIVE_SYSTEM: return tr(S_MR_NV_SYSTEM);
    case NATIVE_JEMALLOC: return r->state == NATIVE_DONE ? r->version : "jemalloc";
    case NATIVE_ARENA: return tr(S_MR_NV_ARENA);
    default: return tr(S_MR_NV_POOL);
    }
}

void native_enter(void)
{
    MemoriesView *v = &memories_view;
    v->place = PLACE_NATIVE;
    native_open(&v->native, GetApplicationDirectory());
    memories_say("%s", tr(S_MR_NV_START));
}

/* --- running ----------------------------------------------------------------------- */

/* Who did best this time, among those that finished. */
static void tell(const NativeLab *lab)
{
    const NativeResult *r = lab->result[lab->load];
    int fast = -1;
    int small = -1;
    for (int a = 0; a < NATIVE_ALLOCATORS; a++) {
        if (r[a].state == NATIVE_DONE) {
            fast = fast < 0 || r[a].ns < r[fast].ns ? a : fast;
            small = small < 0 || r[a].peak < r[small].peak ? a : small;
        }
    }
    if (fast < 0) {
        memories_say("%s", tr(S_MR_NV_NO_PROGRAM));
    } else if (lab->load == NATIVE_CLASSES) {
        memories_say("%s", tr(S_MR_NV_SIZES_READ));
    } else if (r[small].peak == 0) { /* this system does not tell */
        memories_say(tr(S_MR_NV_FASTEST), allocator_name(lab->load, fast));
    } else {
        memories_say(tr(S_MR_NV_VERDICT), allocator_name(lab->load, fast), allocator_name(lab->load, small));
    }
}

void native_watch(App *app)
{
    NativeLab *lab = &memories_view.native;
    if (!lab->running) {
        return;
    }
    native_step(lab);
    if (!lab->running && memories_view.place == PLACE_NATIVE) {
        tell(lab);
        beeper_play(&app->beeper, BEEP_TICK);
    }
}

static void choose(App *app, int load)
{
    MemoriesView *v = &memories_view;
    if (load >= 0 && load < NATIVE_LOADS && load != v->native_load) {
        v->native_load = load;
        beeper_play(&app->beeper, BEEP_KEY);
    }
}

static void measure(App *app)
{
    MemoriesView *v = &memories_view;
    native_start(&v->native, v->native_load);
    if (v->native.running) {
        memories_say("%s", tr(S_MR_NV_RUNNING));
        beeper_play(&app->beeper, BEEP_KEY);
    } else {
        tell(&v->native);
        beeper_play(&app->beeper, BEEP_FAULT);
    }
}

static SplitRow columns_of(const Grid *g)
{
    static Split split;
    return split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{g->cols * 32 / 100, 26}, {0, 40}});
}

void native_input(App *app)
{
    MemoriesView *v = &memories_view;
    const GridPointer *p = &app->pointer;
    const int row = p->y - TOP - 1;
    const SplitRow columns = columns_of(&app->grid);
    const bool on_list = p->x > 0 && p->x < columns.size[0] - 1 && row >= 0 && row < NATIVE_LOADS;
    if (IsKeyPressed(KEY_ESCAPE)) {
        v->place = PLACE_ARCHIVE;
        v->status[0] = 0;
    } else if (key_hit(KEY_UP)) {
        choose(app, v->native_load - 1);
    } else if (key_hit(KEY_DOWN)) {
        choose(app, v->native_load + 1);
    } else if (key_enter() || key_f(5) || (on_list && p->pressed && row == v->native_load)) {
        measure(app);
    } else if (on_list && p->pressed) {
        choose(app, row);
    }
    key_discard_text();
}

/* --- drawing ----------------------------------------------------------------------- */

static StrId state_text(NativeState state)
{
    switch (state) {
    case NATIVE_WAITING: return S_MR_NV_WAITING;
    case NATIVE_RUNNING: return S_MR_NV_RUNNING;
    case NATIVE_UNFIT: return S_MR_NV_UNFIT;
    case NATIVE_MISSING: return S_MR_NV_MISSING;
    case NATIVE_FAILED: return S_MR_NV_FAILED;
    default: return S_MR_NV_IDLE;
    }
}

/* Nanoseconds and a bar, then the two sums of memory on the right. */
static void draw_measures(Grid *g, int y, const NativeResult *r, double slowest)
{
    const int peak_x = g->cols - 26;
    const int room = peak_x - BAR_X - 2;
    char value[32];
    snprintf(value, sizeof value, "%4.0f ns", r->ns);
    grid_print(g, FIGURES_X, y, value, memories_ink(PAL_SIGNAL));
    const int length = (int)(r->ns / slowest * room + 0.5);
    grid_hline(g, BAR_X, y, length > 0 ? length : 1, 0x2584, memories_ink(PAL_AMBER));
    if (r->peak > 0) {
        snprintf(value, sizeof value, "%7lld KB", r->peak / 1024);
        grid_print(g, peak_x, y, value, memories_ink(PAL_SIGNAL));
        snprintf(value, sizeof value, "%7lld KB", r->after / 1024);
        grid_print(g, peak_x + 13, y, value, memories_ink(PAL_SIGNAL));
    }
}

static void draw_sizes(Grid *g, int y, const int *size, PaletteIndex color)
{
    for (int i = 0; i < NATIVE_SIZES; i++) {
        char value[16];
        snprintf(value, sizeof value, "%6d", size[i]);
        grid_print(g, FIGURES_X + i * 8, y, value, memories_ink(color));
    }
}

static void draw_table(Grid *g, int h)
{
    static const int asked[NATIVE_SIZES] = NATIVE_SIZES_ASKED;
    const MemoriesView *v = &memories_view;
    const int load = v->native_load;
    const NativeResult *results = v->native.result[load];
    const Style dim = memories_ink(PAL_DIM);
    double slowest = 1;
    long long live = 0;
    for (int a = 0; a < NATIVE_ALLOCATORS; a++) {
        slowest = results[a].ns > slowest ? results[a].ns : slowest;
        live = results[a].live > live ? results[a].live : live;
    }
    grid_window(g, 0, LOW, g->cols, h, tr(S_MR_NV_TABLE), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    if (load == NATIVE_CLASSES) {
        grid_print(g, NAME_X, LOW + 1, tr(S_MR_NV_ASKED), dim);
        draw_sizes(g, LOW + 1, asked, PAL_DIM);
    } else {
        grid_print(g, FIGURES_X, LOW + 1, tr(S_MR_NV_TIME), dim);
        grid_print(g, g->cols - 26, LOW + 1, tr(S_MR_NV_PEAK), dim);
        grid_print(g, g->cols - 13, LOW + 1, tr(S_MR_NV_AFTER), dim);
    }
    for (int a = 0; a < NATIVE_ALLOCATORS; a++) {
        const NativeResult *r = &results[a];
        const int y = LOW + 2 + a;
        /* what cannot serve is known before measuring */
        const NativeState state = native_fits(load, a) ? r->state : NATIVE_UNFIT;
        const bool off = state == NATIVE_UNFIT || state == NATIVE_MISSING;
        grid_print_n(g, NAME_X, y, allocator_name(load, a), FIGURES_X - NAME_X - 1, off ? dim : memories_ink(PAL_PHOSPHOR));
        if (state != NATIVE_DONE) {
            grid_print_n(g, FIGURES_X, y, tr(state_text(state)), g->cols - FIGURES_X - 2,
                         state == NATIVE_FAILED ? memories_ink(PAL_FAULT) : dim);
        } else if (load == NATIVE_CLASSES) {
            draw_sizes(g, y, r->size, PAL_SIGNAL);
        } else {
            draw_measures(g, y, r, slowest);
        }
    }
    if (load == NATIVE_CLASSES || live > 0) {
        char line[160];
        snprintf(line, sizeof line, tr(load == NATIVE_CLASSES ? S_MR_NV_CLASS_FOOT : S_MR_NV_LIVE), live / 1024);
        grid_print_wrapped(g, NAME_X, LOW + 3 + NATIVE_ALLOCATORS, g->cols - 4, 2, line, dim);
    }
}

void native_draw(Grid *g)
{
    const MemoriesView *v = &memories_view;
    memories_draw_bars(g, -1, S_MR_NV_HELP);
    grid_print_wrapped(g, 1, 2, g->cols - 2, 2, tr(S_MR_NV_NOTE), memories_ink(PAL_DIM));
    const SplitRow columns = columns_of(g);
    const int w = columns.size[0];
    grid_pane(g, 0, TOP, w, LIST_H, tr(S_MR_NV_LOADS), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    for (int i = 0; i < NATIVE_LOADS; i++) {
        const Style ink = i == v->native_load ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : memories_ink(PAL_PHOSPHOR);
        grid_hline(g, 2, TOP + 1 + i, w - 4, ' ', ink);
        grid_print_n(g, 3, TOP + 1 + i, tr(loads[i].name), w - 6, ink);
    }
    grid_pane(g, w, TOP, g->cols - w, LIST_H, tr(S_MR_NV_WHAT), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    grid_print_wrapped(g, w + 2, TOP + 1, g->cols - w - 4, LIST_H - 2, tr(loads[v->native_load].about),
                       memories_ink(PAL_PHOSPHOR));
    split_show(g, &columns, TOP, TOP + LIST_H - 1);
    draw_table(g, NATIVE_ALLOCATORS + 6);
    grid_print_wrapped(g, 1, g->rows - 3, g->cols - 2, 2, v->status, memories_ink(PAL_AMBER));
}
