#include "scenes/arena/setup.h"

#include <stdio.h>

#include <time.h>

#include "app/keys.h"
#include "arena/rivals.h"
#include "core/conquest.h"
#include "core/difficulty.h"
#include "core/i18n.h"
#include "core/saves.h"
#include "scenes/arena/board.h"
#include "scenes/arena/league_view.h"
#include "scenes/arena/ui.h"

typedef enum { ROW_MODE, ROW_LEVEL, ROW_SIZE, ROW_TERRAIN, ROW_PACE, ROW_FOE, ROW_ALLY, ROW_FAULTS, ROW_SEED, ROW_COUNT } Row;

static struct {
    bool open;
    int row;
    Arena preview; /* the map that will be played */
} setup;

static void preview(void)
{
    const Battles b = battle_next();
    arena_generate(&setup.preview, &b.setup, b.seed);
}

void setup_open(ArenaSession *s)
{
    Battles *b = battles();
    s->play.running = false;
    setup.open = true;
    if (!commander_exists(b->foe)) { /* a version that went, a save that was erased */
        b->foe = commander_next((Commander){BY_RIVAL, 0}, 1, false);
    }
    if (!commander_exists(b->ally)) {
        b->ally = (Commander){BY_NOBODY, 0};
    }
    preview();
}

bool setup_is_open(void)
{
    return setup.open;
}

void setup_close(void)
{
    league_view_close();
    setup.open = false;
}

/* The sector of a conquest decides everything else. */
static bool free_row(int row)
{
    return row == ROW_MODE || row == ROW_LEVEL || row == ROW_ALLY;
}

/* Left and right on the chosen row. */
static void change(int dir)
{
    static const int sizes[BATTLE_SIZES] = {12, 32, 64};
    Battles *b = battles();
    if (b->conquest && !free_row(setup.row)) {
        return;
    }
    switch (setup.row) {
    case ROW_MODE: b->conquest = !b->conquest; break;
    case ROW_ALLY: b->ally = commander_next(b->ally, dir, true); break;
    case ROW_LEVEL:
        level_set((Level)(((int)level_now() + dir + LEVEL_COUNT) % LEVEL_COUNT));
        saves_write((long long)time(NULL));
        break;
    case ROW_PACE: b->setup.pace = (Pace)(((int)b->setup.pace + dir + PACE_COUNT) % PACE_COUNT); break;
    case ROW_SIZE: b->setup.size = sizes[(battle_size_index(b->setup.size) + dir + BATTLE_SIZES) % BATTLE_SIZES]; break;
    case ROW_TERRAIN: b->setup.terrain = (Terrain)(((int)b->setup.terrain + dir + TERRAIN_COUNT) % TERRAIN_COUNT); break;
    case ROW_FOE: b->foe = commander_next(b->foe, dir, false); break;
    case ROW_FAULTS: b->setup.faults = !b->setup.faults; break;
    default: b->seed = b->seed + (uint32_t)dir; break;
    }
    b->seed = b->seed != 0 ? b->seed : 1;
    preview();
}

void setup_input(ArenaSession *s, App *app)
{
    if (league_view_input(s)) {
        return;
    }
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
    static const StrId paces[PACE_COUNT] = {S_BT_PACE_STILL, S_BT_PACE_CALM, S_BT_PACE_NORMAL, S_BT_PACE_WILD};
    switch (row) {
    case ROW_LEVEL: snprintf(out, size, "%s", level_name(level_now())); break;
    case ROW_PACE: snprintf(out, size, "%s", tr(paces[b->setup.pace])); break;
    case ROW_MODE: snprintf(out, size, "%s", tr(b->conquest ? S_BT_CONQUEST : S_BT_SINGLE)); break;
    case ROW_ALLY: commander_name(b->ally, out, size); break;
    case ROW_SIZE: snprintf(out, size, "%d x %d", b->setup.size, b->setup.size); break;
    case ROW_TERRAIN: snprintf(out, size, "%s", tr(terrains[b->setup.terrain])); break;
    case ROW_FOE: commander_name(b->foe, out, size); break;
    case ROW_FAULTS: snprintf(out, size, "%s", tr(b->setup.faults ? S_BT_FAULTS_ON : S_BT_FAULTS_OFF)); break;
    default: snprintf(out, size, "%u", (unsigned)b->seed); break;
    }
}

static int how_many(unsigned techs)
{
    int n = 0;
    for (; techs != 0; techs >>= 1) {
        n += (int)(techs & 1u);
    }
    return n;
}

/* The sector, and what each side brings to it. */
static void draw_conquest(const Battles *b, Grid *g, int x, int y, int w)
{
    const Conquest *c = conquest();
    const int at = conquest_sector(c);
    const HeadStart *theirs = &b->setup.start[SIDE_RIVAL];
    char foe[80];
    char line[300];
    commander_name(b->foe, foe, sizeof foe);
    snprintf(line, sizeof line, tr(S_CQ_STATE), at + 1, sector_count(), sector_at(at)->name[i18n_lang()], foe, theirs->bytes,
             how_many(theirs->techs));
    y += grid_print_wrapped(g, x, y, w, 4, line, arena_styles()[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_CQ_CARRY), c->bytes, how_many(c->techs), c->battles, c->wins);
    grid_print_wrapped(g, x, y, w, 3, line, arena_styles()[ST_DIM]);
}

/* What the chosen row means, or how the foe plays and what was won. */
static void draw_notes(const Battles *b, Grid *g, int x, int y, int w)
{
    static const StrId notes[ROW_COUNT] = {S_BT_NOTE_MODE, S_BT_NOTE_MODE, S_BT_NOTE_SIZE, S_BT_NOTE_TERRAIN, S_BT_NOTE_PACE, S_BT_NOTE_FOE, S_BT_NOTE_ALLY, S_BT_NOTE_FAULTS, S_BT_NOTE_SEED};
    const Style *st = arena_styles();
    if (setup.row == ROW_LEVEL) {
        y += grid_print_wrapped(g, x, y, w, 6, level_about(level_now()), st[ST_WARM]);
    } else if (setup.row == ROW_FOE && b->foe.by == BY_RIVAL) {
        y += grid_print_wrapped(g, x, y, w, 3, rival_at(b->foe.index)->style[i18n_lang()], st[ST_WARM]);
    } else {
        y += grid_print_wrapped(g, x, y, w, 5, tr(notes[setup.row]), st[ST_WARM]);
    }
    if (b->conquest) {
        draw_conquest(b, g, x, y + 1, w);
    } else if (b->foe.by == BY_RIVAL) {
        const BattleRecord *r = &b->best[b->foe.index][battle_size_index(b->setup.size)];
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
    static const StrId names[ROW_COUNT] = {S_BT_MODE, S_LV_LABEL, S_BT_SIZE, S_BT_TERRAIN, S_BT_PACE, S_BT_FOE, S_BT_ALLY, S_BT_FAULTS, S_BT_SEED};
    (void)s;
    const Style *st = arena_styles();
    const Battles next = battle_next();
    const Battles *b = &next;
    const int w = 48;
    grid_window(g, 0, 1, w, SCREEN_ROWS - 3, tr(S_BT_TITLE), BOX_SINGLE, st[ST_FRAME]);
    int y = 3 + grid_print_wrapped(g, 2, 2, w - 4, 5, tr(S_BT_INTRO), st[ST_TEXT]);
    for (int i = 0; i < ROW_COUNT; i++, y++) {
        char value[80];
        char line[160];
        row_value(b, i, value, sizeof value);
        bool fixed = b->conquest && !free_row(i);
        snprintf(line, sizeof line, fixed ? "  %s" : "< %s >", value);
        bool here = i == setup.row;
        grid_print(g, 2, y, tr(names[i]), st[here ? ST_TEXT : ST_DIM]);
        grid_print_n(g, 14, y, line, w - 16, st[here ? ST_SEL : ST_FRAME]);
    }
    draw_notes(b, g, 2, y + 1, w - 4);
    grid_print_n(g, 2, SCREEN_ROWS - 4, tr(S_BT_LEGEND), w - 4, st[ST_FRAME]);
    if (league_view_draw(g, w, 1, SCREEN_COLS - w, SCREEN_ROWS - 3)) {
        return;
    }
    board_draw_preview(&setup.preview, g, w, 1, SCREEN_COLS - w, SCREEN_ROWS - 3);
}
