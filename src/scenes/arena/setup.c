#include "scenes/arena/setup.h"

#include <stdio.h>

#include "app/keys.h"
#include "arena/rivals.h"
#include "core/battles.h"
#include "core/i18n.h"
#include "scenes/arena/board.h"
#include "scenes/arena/ui.h"

typedef enum { ROW_SIZE, ROW_TERRAIN, ROW_FOE, ROW_FAULTS, ROW_SEED, ROW_COUNT } Row;

static struct {
    bool open;
    int row;
    Arena preview; /* the map that will be played */
} setup;

static void preview(void)
{
    const Battles *b = battles();
    arena_generate(&setup.preview, &b->setup, b->seed);
}

void setup_open(ArenaSession *s)
{
    s->play.running = false;
    setup.open = true;
    preview();
}

bool setup_is_open(void)
{
    return setup.open;
}

void setup_close(void)
{
    setup.open = false;
}

/* Left and right on the chosen row. */
static void change(int dir)
{
    static const int sizes[BATTLE_SIZES] = {12, 32, 64};
    Battles *b = battles();
    switch (setup.row) {
    case ROW_SIZE: b->setup.size = sizes[(battle_size_index(b->setup.size) + dir + BATTLE_SIZES) % BATTLE_SIZES]; break;
    case ROW_TERRAIN: b->setup.terrain = (Terrain)(((int)b->setup.terrain + dir + TERRAIN_COUNT) % TERRAIN_COUNT); break;
    case ROW_FOE: battle_next_foe(b, dir); break;
    case ROW_FAULTS: b->setup.faults = !b->setup.faults; break;
    default: b->seed = b->seed + (uint32_t)dir; break;
    }
    b->seed = b->seed != 0 ? b->seed : 1;
    preview();
}

void setup_input(ArenaSession *s, App *app)
{
    if (key_hit(KEY_UP)) setup.row = (setup.row + ROW_COUNT - 1) % ROW_COUNT;
    if (key_hit(KEY_DOWN)) setup.row = (setup.row + 1) % ROW_COUNT;
    if (key_hit(KEY_LEFT)) change(-1);
    if (key_hit(KEY_RIGHT)) change(1);
    if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        battles_save();
        setup.open = false;
        bool ready = session_start_battle(s);
        beeper_play(&app->beeper, ready ? BEEP_TICK : BEEP_FAULT);
    }
    key_discard_text();
}

static void row_value(const Battles *b, int row, char *out, size_t size)
{
    static const StrId terrains[TERRAIN_COUNT] = {S_BT_PLAIN, S_BT_CAVES, S_BT_RUINS};
    switch (row) {
    case ROW_SIZE: snprintf(out, size, "%d x %d", b->setup.size, b->setup.size); break;
    case ROW_TERRAIN: snprintf(out, size, "%s", tr(terrains[b->setup.terrain])); break;
    case ROW_FOE: battle_foe_name(b, out, size); break;
    case ROW_FAULTS: snprintf(out, size, "%s", tr(b->setup.faults ? S_BT_FAULTS_ON : S_BT_FAULTS_OFF)); break;
    default: snprintf(out, size, "%u", (unsigned)b->seed); break;
    }
}

/* What the chosen row means, or how the foe plays and what was won. */
static void draw_notes(const Battles *b, Grid *g, int x, int y, int w)
{
    static const StrId notes[ROW_COUNT] = {S_BT_NOTE_SIZE, S_BT_NOTE_TERRAIN, S_BT_NOTE_FOE, S_BT_NOTE_FAULTS, S_BT_NOTE_SEED};
    const Style *st = arena_styles();
    if (setup.row == ROW_FOE && b->foe == FOE_RIVAL) {
        y += grid_print_wrapped(g, x, y, w, 3, rival_at(b->foe_index)->style[i18n_lang()], st[ST_WARM]);
    } else {
        y += grid_print_wrapped(g, x, y, w, 5, tr(notes[setup.row]), st[ST_WARM]);
    }
    if (b->foe == FOE_RIVAL) {
        const BattleRecord *r = &b->best[b->foe_index][battle_size_index(b->setup.size)];
        char line[160];
        if (r->wins > 0) {
            snprintf(line, sizeof line, tr(S_BT_RECORD), r->wins, r->best_lead, r->best_cost);
        } else {
            snprintf(line, sizeof line, "%s", tr(S_BT_NO_RECORD));
        }
        grid_print_wrapped(g, x, y + 1, w, 3, line, st[ST_DIM]);
    }
}

void setup_draw(const ArenaSession *s, Grid *g)
{
    static const StrId names[ROW_COUNT] = {S_BT_SIZE, S_BT_TERRAIN, S_BT_FOE, S_BT_FAULTS, S_BT_SEED};
    (void)s;
    const Style *st = arena_styles();
    const Battles *b = battles();
    const int w = 48;
    grid_window(g, 0, 1, w, SCREEN_ROWS - 3, tr(S_BT_TITLE), BOX_SINGLE, st[ST_FRAME]);
    int y = 3 + grid_print_wrapped(g, 2, 2, w - 4, 5, tr(S_BT_INTRO), st[ST_TEXT]);
    for (int i = 0; i < ROW_COUNT; i++, y++) {
        char value[80];
        char line[160];
        row_value(b, i, value, sizeof value);
        snprintf(line, sizeof line, "< %s >", value);
        bool here = i == setup.row;
        grid_print(g, 2, y, tr(names[i]), st[here ? ST_TEXT : ST_DIM]);
        grid_print_n(g, 14, y, line, w - 16, st[here ? ST_SEL : ST_FRAME]);
    }
    draw_notes(b, g, 2, y + 1, w - 4);
    board_draw_preview(&setup.preview, g, w, 1, SCREEN_COLS - w, SCREEN_ROWS - 3);
}
