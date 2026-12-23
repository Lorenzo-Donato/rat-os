/* The Memory Sandbox on the screen: one region of 1024 bytes, drawn 4
 * bytes to a square. */
#include <stdio.h>

#include "app/keys.h"
#include "scenes/memories/state.h"
#include "term/split.h"

enum { SQUARE = 4, PER_ROW = 64, SQUARES = SANDBOX_BYTES / SQUARE, MAP_ROWS = SQUARES / PER_ROW };
enum { TOP = 4, MAP_H = MAP_ROWS + 5, LOW = TOP + MAP_H };

/* What the screen says of each allocator. */
static const struct {
    StrId name, got, when;
} kinds[SANDBOX_KINDS] = {
    [SANDBOX_MALLOC] = {S_MR_LAB_MALLOC, S_MR_LAB_GOT_GAP, S_MR_LAB_WHEN_MALLOC},
    [SANDBOX_ARENA] = {S_MR_LAB_ARENA, S_MR_LAB_GOT_NEXT, S_MR_LAB_WHEN_ARENA},
    [SANDBOX_STACK] = {S_MR_LAB_STACK, S_MR_LAB_GOT_TOP, S_MR_LAB_WHEN_STACK},
    [SANDBOX_POOL] = {S_MR_LAB_POOL, S_MR_LAB_GOT_SLOT, S_MR_LAB_WHEN_POOL},
    [SANDBOX_BUDDY] = {S_MR_LAB_BUDDY, S_MR_LAB_GOT_BUDDY, S_MR_LAB_WHEN_BUDDY},
    [SANDBOX_CLASSES] = {S_MR_LAB_CLASSES, S_MR_LAB_GOT_CLASS, S_MR_LAB_WHEN_CLASSES},
};

static char block_letter(const SandboxBlock *b)
{
    return (char)('A' + b->name % 26);
}

void lab_enter(void)
{
    MemoriesView *v = &memories_view;
    v->place = PLACE_LAB;
    memories_say("%s", v->lab.count > 0 ? "" : tr(S_MR_LAB_START));
}

/* --- input ------------------------------------------------------------------------- */

static void ask(App *app, int bytes)
{
    MemoriesView *v = &memories_view;
    const int left = SANDBOX_BYTES - sandbox_used(&v->lab);
    const int at = sandbox_alloc(&v->lab, bytes);
    if (at >= 0) {
        v->lab_block = at;
        if (v->lab.kind == SANDBOX_ARENA) {
            memories_say(tr(S_MR_LAB_GOT_NEXT), sandbox_used(&v->lab));
        } else {
            memories_say("%s", tr(kinds[v->lab.kind].got));
        }
        beeper_play(&app->beeper, BEEP_TICK);
        return;
    }
    if (sandbox_rounded(&v->lab, bytes) == 0) {
        memories_say(tr(S_MR_LAB_TOO_LARGE), v->lab.kind == SANDBOX_POOL ? SANDBOX_SLOT : SANDBOX_PAGE);
    } else if (v->lab.kind == SANDBOX_CLASSES && left >= bytes) {
        memories_say(tr(S_MR_LAB_OTHER_CLASS), left);
    } else if (left >= bytes) {
        memories_say(tr(S_MR_LAB_SPLIT), left, sandbox_largest(&v->lab));
    } else {
        memories_say(tr(S_MR_LAB_NO_ROOM), left);
    }
    beeper_play(&app->beeper, BEEP_FAULT);
}

static void give_back(App *app, int block)
{
    MemoriesView *v = &memories_view;
    if (v->lab.count == 0) {
        memories_say("%s", tr(S_MR_LAB_NOTHING));
    } else {
        const SandboxBlock gone = v->lab.blocks[block];
        if (sandbox_free(&v->lab, block)) {
            memories_say(tr(S_MR_LAB_FREED), block_letter(&gone), gone.size);
            v->lab_block = block < v->lab.count ? block : v->lab.count > 0 ? v->lab.count - 1 : 0;
            beeper_play(&app->beeper, BEEP_KEY);
            return;
        }
        memories_say("%s", tr(v->lab.kind == SANDBOX_STACK ? S_MR_LAB_ONLY_LAST : S_MR_LAB_ONLY_ALL));
    }
    beeper_play(&app->beeper, BEEP_FAULT);
}

static void start_with(App *app, SandboxKind kind, StrId said)
{
    sandbox_reset(&memories_view.lab, kind);
    memories_view.lab_block = 0;
    memories_say("%s", tr(said));
    beeper_play(&app->beeper, BEEP_KEY);
}

void lab_input(App *app)
{
    static const int sizes[] = {64, 128, 256, 100};
    MemoriesView *v = &memories_view;
    for (int i = 0; i < 4; i++) {
        if ((IsKeyPressed(KEY_ONE + i) || IsKeyPressed(KEY_KP_1 + i)) && !key_ctrl()) {
            ask(app, sizes[i]);
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        v->place = PLACE_ARCHIVE;
        v->status[0] = 0;
    } else if (IsKeyPressed(KEY_TAB)) {
        start_with(app, (SandboxKind)((v->lab.kind + 1) % SANDBOX_KINDS), S_MR_LAB_START);
    } else if (IsKeyPressed(KEY_R) && !key_ctrl()) {
        start_with(app, v->lab.kind, S_MR_LAB_RESET);
    } else if (IsKeyPressed(KEY_F) && !key_ctrl()) {
        give_back(app, 0);
    } else if (key_hit(KEY_DELETE) || key_hit(KEY_BACKSPACE)) {
        give_back(app, v->lab_block);
    } else if (key_hit(KEY_LEFT) && v->lab_block > 0) {
        v->lab_block--;
    } else if (key_hit(KEY_RIGHT) && v->lab_block + 1 < v->lab.count) {
        v->lab_block++;
    }
    key_discard_text();
}

/* --- drawing ----------------------------------------------------------------------- */

static void draw_map(Grid *g, const Sandbox *s, int chosen)
{
    static const PaletteIndex colors[] = {PAL_PHOSPHOR, PAL_AMBER, PAL_NOTE};
    grid_window(g, 0, TOP, g->cols, MAP_H, tr(S_MR_LAB_MAP), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    const int x = (g->cols - PER_ROW - 6) / 2;
    for (int i = 0; i < SQUARES; i++) {
        const int y = TOP + 2 + i / PER_ROW;
        const int block = sandbox_block_at(s, i * SQUARE);
        if (i % PER_ROW == 0) {
            char at[8];
            snprintf(at, sizeof at, "%4d", i * SQUARE);
            grid_print(g, x, y, at, memories_ink(PAL_DIM));
        }
        if (block < 0) {
            grid_put(g, x + 6 + i % PER_ROW, y, 0xB7, memories_ink(PAL_DIM));
            continue;
        }
        const SandboxBlock *b = &s->blocks[block];
        const PaletteIndex color = colors[b->name % 3];
        const Style ink = block == chosen ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : style_of(PAL_BG, color, ATTR_NONE);
        const uint32_t inside = i * SQUARE < b->start + b->asked ? ' ' : '-'; /* handed out, and not asked for */
        grid_put(g, x + 6 + i % PER_ROW, y, b->start == i * SQUARE ? (uint32_t)block_letter(b) : inside, ink);
    }
    if (chosen < s->count) {
        char line[96];
        const SandboxBlock *b = &s->blocks[chosen];
        snprintf(line, sizeof line, tr(b->size > b->asked ? S_MR_LAB_BLOCK_WASTE : S_MR_LAB_BLOCK), block_letter(b), b->size,
                 b->start, b->size - b->asked);
        grid_print_n(g, x + 6, TOP + MAP_H - 2, line, PER_ROW, memories_ink(PAL_SIGNAL));
    }
}

static void figure(Grid *g, int y, StrId name, const char *value, PaletteIndex color)
{
    grid_print(g, 2, y, tr(name), memories_ink(PAL_PHOSPHOR));
    grid_print(g, 24, y, value, memories_ink(color));
}

static void draw_figures(Grid *g, const Sandbox *s, int w, int h)
{
    const int used = sandbox_used(s);
    const int lost = sandbox_fragmentation(s);
    char value[32];
    int y = LOW + 1;
    grid_pane(g, 0, LOW, w, h, tr(S_MR_LAB_STATE), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    snprintf(value, sizeof value, "%d B", used);
    figure(g, y++, S_MR_LAB_USED, value, PAL_AMBER);
    snprintf(value, sizeof value, "%d B / %d B", SANDBOX_BYTES - used, SANDBOX_BYTES);
    figure(g, y++, S_MR_LAB_FREE, value, PAL_SIGNAL);
    snprintf(value, sizeof value, "%d", s->count);
    figure(g, y++, S_MR_LAB_BLOCKS, value, PAL_SIGNAL);
    snprintf(value, sizeof value, "%d B", sandbox_largest(s));
    figure(g, y++, S_MR_LAB_GAP, value, PAL_SIGNAL);
    snprintf(value, sizeof value, "%d%%", lost);
    figure(g, y++, S_MR_LAB_FRAG, lost < 0 ? "-" : value, lost > 0 ? PAL_AMBER : PAL_SIGNAL);
    snprintf(value, sizeof value, "%d B", sandbox_wasted(s));
    figure(g, y++, S_MR_LAB_WASTE, value, sandbox_wasted(s) > 0 ? PAL_AMBER : PAL_SIGNAL);
    snprintf(value, sizeof value, "%d", s->refused);
    figure(g, y, S_MR_LAB_REFUSED, value, s->refused > 0 ? PAL_FAULT : PAL_SIGNAL);
}

void lab_draw(Grid *g)
{
    const MemoriesView *v = &memories_view;
    const Style on = style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE);
    memories_draw_bars(g, -1, S_MR_LAB_HELP);
    grid_print_n(g, 1, 2, tr(S_MR_LAB_MODEL), g->cols - 2, memories_ink(PAL_DIM));
    int x = 1 + grid_print(g, 1, 3, tr(S_MR_LAB), memories_ink(PAL_SIGNAL)) + 2;
    for (int k = 0; k < SANDBOX_KINDS; k++) {
        x += grid_print(g, x, 3, tr(kinds[k].name), k == (int)v->lab.kind ? on : memories_ink(PAL_DIM)) + 1;
    }
    draw_map(g, &v->lab, v->lab_block);
    const int h = g->rows - 3 - LOW;
    static Split split;
    const SplitRow columns = split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{g->cols * 44 / 100, 30}, {0, 30}});
    const int w = columns.size[0];
    draw_figures(g, &v->lab, w, h);
    grid_pane(g, w, LOW, g->cols - w, h, tr(S_MR_LAB_WHEN), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    grid_print_wrapped(g, w + 2, LOW + 1, g->cols - w - 4, h - 2, tr(kinds[v->lab.kind].when),
                       memories_ink(PAL_PHOSPHOR));
    split_show(g, &columns, LOW, LOW + h - 1);
    grid_print_wrapped(g, 1, g->rows - 3, g->cols - 2, 2, v->status, memories_ink(PAL_AMBER));
}
