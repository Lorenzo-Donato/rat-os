#include "core/battles.h"
#include "scenes/arena/setup.h"

#include <stdio.h>

#include <time.h>

#include "app/keys.h"
#include "arena/rivals.h"
#include "core/conquest.h"
#include "core/difficulty.h"
#include "core/i18n.h"
#include "core/saves.h"
#include "scenes/arena/bench_view.h"
#include "scenes/arena/board.h"
#include "scenes/arena/code.h"
#include "scenes/arena/league_view.h"
#include "scenes/arena/ui.h"
#include "term/split.h"

typedef enum { ROW_MODE, ROW_LEVEL, ROW_SIZE, ROW_TERRAIN, ROW_PACE, ROW_FOE, ROW_ALLY, ROW_FAULTS, ROW_SEED, ROW_COUNT } Row;

static struct {
    bool open;
    int row;
    int was;       /* the mode when it opened */
    Arena preview; /* the map that will be played */
} setup;

/* Which match comes next. */
typedef enum { NEXT_RUN, NEXT_CONQUEST, NEXT_FREE, NEXT_SOLO, NEXT_COUNT } Next;

static const struct {
    StrId name, note;
} nexts[NEXT_COUNT] = {{S_BT_RUN, S_BT_NOTE_RUN}, {S_BT_CONQUEST, S_BT_NOTE_CONQUEST}, {S_BT_FREE, S_BT_NOTE_FREE}, {S_AU_NAME, S_AU_NOTE}};

static Next next_of(const Battles *b)
{
    return b->free ? (b->sealed ? NEXT_SOLO : NEXT_FREE) : b->conquest ? NEXT_CONQUEST : NEXT_RUN;
}

static void set_next(Battles *b, Next to)
{
    b->free = to == NEXT_FREE || to == NEXT_SOLO;
    b->sealed = to == NEXT_SOLO;
    b->conquest = to == NEXT_CONQUEST;
}

static void preview(void)
{
    const Battles b = battle_next();
    arena_generate(&setup.preview, &b.setup, b.seed);
}

/* A run has its own rounds, and the sectors of a conquest are held alone. */
static bool row_shown(int row)
{
    const Battles *b = battles();
    return b->free || (row != ROW_PACE && row != ROW_FAULTS && (row != ROW_ALLY || !b->conquest));
}

void setup_open(ArenaSession *s)
{
    Battles *b = battles();
    s->play.state = PLAY_PAUSED;
    setup.open = true;
    if (session_under_way(s)) {
        session_say(s, tr(S_RN_BEHIND), s->match.arena.turn);
    }
    setup.was = (int)next_of(b);
    if (!commander_exists(b->foe)) { /* a version that went, a save that was erased */
        b->foe = commander_next((Commander){BY_RIVAL, 0}, 1, false);
    }
    if (!commander_exists(b->ally)) {
        b->ally = (Commander){BY_NOBODY, 0};
    }
    if (!row_shown(setup.row)) {
        setup.row = ROW_MODE;
    }
    preview();
}

bool setup_is_open(void)
{
    return setup.open;
}

/* The other project comes without tabs: F2 should show a program. */
static void open_program(ArenaSession *s)
{
    if (tabs_current(&s->tabs) == NULL) {
        code_open_task(s, "bot.c");
    }
}

void setup_close(ArenaSession *s)
{
    bench_view_close();
    league_view_close();
    setup.open = false;
    if (desk_run(s) == battles()->free) { /* the one behind is of the other kind, and goes on */
        set_next(battles(), (Next)setup.was);
        session_follow_setup(s);
        open_program(s);
    }
}

/* The sector of a conquest decides everything but how hard it plays. */
static bool row_fixed(int row)
{
    const Battles *b = battles();
    return b->conquest && !b->free && row != ROW_MODE && row != ROW_LEVEL;
}

static void next_row(int dir)
{
    do {
        setup.row = (setup.row + dir + ROW_COUNT) % ROW_COUNT;
    } while (!row_shown(setup.row));
}

/* A run has a project, and the battles with everything unlocked another. */
static void change_mode(ArenaSession *s, int dir)
{
    Battles *b = battles();
    const Next now = next_of(b);
    set_next(b, (Next)(((int)now + dir + NEXT_COUNT) % NEXT_COUNT));
    if (!session_follow_setup(s)) {
        set_next(b, now);
    }
}

/* In a run whoever is not the player writes as it goes: only the game's
 * colonies do. */
static Commander next_one(const Battles *b, Commander c, int dir, bool or_nobody)
{
    do {
        c = commander_next(c, dir, or_nobody);
    } while (!b->free && c.by != BY_RIVAL && c.by != BY_NOBODY);
    return c;
}

/* Left and right on the chosen row. */
static void change(ArenaSession *s, int dir)
{
    static const int sizes[BATTLE_SIZES] = {12, 32, 64};
    Battles *b = battles();
    if (row_fixed(setup.row)) {
        return;
    }
    switch (setup.row) {
    case ROW_MODE: change_mode(s, dir); break;
    case ROW_ALLY: b->ally = next_one(b, b->ally, dir, true); break;
    case ROW_LEVEL:
        level_set((Level)(((int)level_now() + dir + LEVEL_COUNT) % LEVEL_COUNT));
        saves_write((long long)time(NULL));
        break;
    case ROW_PACE: b->setup.pace = (Pace)(((int)b->setup.pace + dir + PACE_COUNT) % PACE_COUNT); break;
    case ROW_SIZE: b->setup.size = sizes[(battle_size_index(b->setup.size) + dir + BATTLE_SIZES) % BATTLE_SIZES]; break;
    case ROW_TERRAIN: b->setup.terrain = (Terrain)(((int)b->setup.terrain + dir + TERRAIN_COUNT) % TERRAIN_COUNT); break;
    case ROW_FOE: b->foe = next_one(b, b->foe, dir, false); break;
    case ROW_FAULTS: b->setup.faults = !b->setup.faults; break;
    default: b->seed = b->seed + (uint32_t)dir; break;
    }
    b->seed = b->seed != 0 ? b->seed : 1;
    preview();
}

void setup_input(ArenaSession *s, App *app)
{
    bool play = false;
    if (battles()->free) {
        if (bench_view_input(s, &play) && !play) {
            league_view_close();
            return;
        }
        if (!play && league_view_input(s)) {
            return;
        }
    } else if (IsKeyPressed(KEY_L) || IsKeyPressed(KEY_V) || IsKeyPressed(KEY_C)) {
        session_say(s, "%s", tr(S_BT_LEAGUE_FREE));
    }
    if (key_hit(KEY_UP)) next_row(-1);
    if (key_hit(KEY_DOWN)) next_row(1);
    if (key_hit(KEY_LEFT)) change(s, -1);
    if (key_hit(KEY_RIGHT)) change(s, 1);
    if (play || key_enter() || IsKeyPressed(KEY_SPACE)) {
        bench_view_close();
        battles_save();
        setup.open = false;
        bool ready = session_follow_setup(s);
        if (ready) {
            open_program(s);
            ready = session_start_battle(s);
        }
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
    case ROW_MODE: snprintf(out, size, "%s", tr(nexts[next_of(b)].name)); break;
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
    static const StrId notes[ROW_COUNT] = {S_BT_NOTE_RUN, S_BT_NOTE_RUN, S_BT_NOTE_SIZE, S_BT_NOTE_TERRAIN, S_BT_NOTE_PACE, S_BT_NOTE_FOE, S_BT_NOTE_ALLY, S_BT_NOTE_FAULTS, S_BT_NOTE_SEED};
    const Style *st = arena_styles();
    if (setup.row == ROW_LEVEL) {
        y += grid_print_wrapped(g, x, y, w, 6, level_about(level_now()), st[ST_WARM]);
    } else if (setup.row == ROW_FOE && b->foe.by == BY_RIVAL) {
        y += grid_print_wrapped(g, x, y, w, 3, rival_at(b->foe.index)->style[i18n_lang()], st[ST_WARM]);
    } else if (setup.row == ROW_MODE) {
        y += grid_print_wrapped(g, x, y, w, 6, tr(nexts[next_of(b)].note), st[ST_WARM]);
    } else if (setup.row == ROW_ALLY && !b->free) {
        y += grid_print_wrapped(g, x, y, w, 6, tr(S_RN_NOTE_ALLY), st[ST_WARM]);
    } else {
        y += grid_print_wrapped(g, x, y, w, 5, tr(notes[setup.row]), st[ST_WARM]);
    }
    if (b->conquest && !b->free) {
        draw_conquest(b, g, x, y + 1, w);
    } else if (!b->free) {
        char line[160];
        snprintf(line, sizeof line, tr(S_BT_RUN_RECORD), b->runs, b->run_wins, b->best_seals, RUN_ROUNDS);
        grid_print_wrapped(g, x, y + 1, w, 2, line, st[ST_DIM]);
    } else if (b->foe.by == BY_RIVAL) {
        const BattleRecord *r = &b->best[b->foe.index][battle_size_index(b->setup.size)];
        char line[160];
        if (r->wins > 0) {
            char metric[16];
            snprintf(line, sizeof line, tr(S_BT_RECORD), r->wins, r->best_lead, battle_metric(r->best_cost, metric));
        } else {
            snprintf(line, sizeof line, "%s", tr(S_BT_NO_RECORD));
        }
        y += 1 + grid_print_wrapped(g, x, y + 1, w, 3, line, st[ST_DIM]);
    }
    if (b->free && b->sealed) {
        char line[160];
        snprintf(line, sizeof line, tr(S_AU_RECORD), b->solo, b->solo_wins);
        grid_print_wrapped(g, x, y + (b->foe.by != BY_RIVAL), w, 2, line, st[ST_DIM]);
    }
}

bool setup_escape(void)
{
    const bool bench = bench_view_open();
    bench_view_close();
    return bench;
}

void setup_draw(const ArenaSession *s, Grid *g)
{
    if (bench_view_draw(g)) {
        return;
    }
    static const StrId names[ROW_COUNT] = {S_BT_MODE, S_LV_LABEL, S_BT_SIZE, S_BT_TERRAIN, S_BT_PACE, S_BT_FOE, S_BT_ALLY, S_BT_FAULTS, S_BT_SEED};
    (void)s;
    const Style *st = arena_styles();
    const Battles next = battle_next();
    const Battles *b = &next;
    static Split split;
    const SplitRow columns = split_columns(&split, 0, SCREEN_COLS, 0, 2, (SplitPane[]){{48, 36}, {0, 24}});
    const int w = columns.size[0];
    grid_pane(g, 0, 1, w, SCREEN_ROWS - 3, tr(S_BT_TITLE), BOX_SINGLE, st[ST_FRAME]);
    int y = 3 + grid_print_wrapped(g, 2, 2, w - 4, 5, tr(S_BT_INTRO), st[ST_TEXT]);
    for (int i = 0; i < ROW_COUNT; i++) {
        if (!row_shown(i)) {
            continue;
        }
        char value[80];
        char line[160];
        row_value(b, i, value, sizeof value);
        bool fixed = row_fixed(i);
        snprintf(line, sizeof line, fixed ? "  %s" : "< %s >", value);
        bool here = i == setup.row;
        grid_print(g, 2, y, tr(names[i]), st[here ? ST_TEXT : ST_DIM]);
        grid_print_n(g, 14, y, line, w - 16, st[here ? ST_SEL : ST_FRAME]);
        y++;
    }
    draw_notes(b, g, 2, y + 1, w - 4);
    grid_print_n(g, 2, SCREEN_ROWS - 4, tr(S_BT_LEGEND), w - 4, st[ST_FRAME]);
    if (!league_view_draw(g, w, 1, SCREEN_COLS - w, SCREEN_ROWS - 3)) {
        board_draw_preview(&setup.preview, g, w, 1, SCREEN_COLS - w, SCREEN_ROWS - 3);
    }
    split_show(g, &columns, 1, SCREEN_ROWS - 3);
}
