#include "scenes/arena/monitor_tabs.h"

#include <stdio.h>
#include <stdlib.h>

#include "app/keys.h"
#include "arena/run.h"
#include "core/i18n.h"
#include "scenes/arena/board.h"
#include "scenes/arena/ui.h"

/* Tab 4: the map by danger, who is in sight, and what must stand. Of the
 * rival there is only what the colony sees now. */

static BoardView view = VIEW_THREAT;

/* The panes, as the player left them. */
static struct {
    int info_x, info_w, home_h;
} at;

void tactics_input(ArenaSession *s, App *app)
{
    (void)app;
    if (key_hit(KEY_UP)) s->rat = troops_neighbor(s, s->rat, -1);
    if (key_hit(KEY_DOWN)) s->rat = troops_neighbor(s, s->rat, 1);
    if (IsKeyPressed(KEY_V) && !key_ctrl()) view = (BoardView)((view + 1) % VIEW_COUNT);
}

static int far_from(const Colony *c, int x, int y)
{
    return abs(c->nest_x - x) + abs(c->nest_y - y);
}

static bool in_sight(const ArenaSession *s, int x, int y)
{
    return session_over(s) || s->match.arena.colony[SIDE_COLONY].visible[y][x];
}

static void draw_home(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    const Colony *foe = &a->colony[SIDE_RIVAL];
    const int x = at.info_x + 2;
    const int w = at.info_w - 4;
    char line[200];
    grid_pane(g, at.info_x, TAB_Y, at.info_w, at.home_h, tr(S_MO_WIN_STAND), BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_MO_NEST), c->nest_hp > 0 ? c->nest_hp : 0, NEST_HP);
    grid_print_n(g, x, TAB_Y + 1, line, w, st[c->nest_hp * 2 < NEST_HP ? ST_FAULT : ST_TEXT]);
    if (in_sight(s, foe->nest_x, foe->nest_y)) {
        snprintf(line, sizeof line, tr(S_MO_FOE_NEST), foe->nest_hp > 0 ? foe->nest_hp : 0, NEST_HP, foe->nest_x, foe->nest_y);
    } else {
        snprintf(line, sizeof line, "%s", tr(S_MO_FOE_NEST_HIDDEN));
    }
    grid_print_n(g, x, TAB_Y + 2, line, w, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_MO_FOUGHT), c->stats.lost, c->stats.beaten);
    grid_print_n(g, x, TAB_Y + 3, line, w, st[ST_TEXT]);
    int n = snprintf(line, sizeof line, "%s", tr(S_MO_TROOP_KINDS));
    for (int k = UNIT_WORKER; k < KIND_END && n < (int)sizeof line - 30; k++) {
        const int count = arena_count(a, SIDE_COLONY, (Kind)k);
        n += count > 0 ? snprintf(line + n, sizeof line - (size_t)n, " %s %d", kind_name((Kind)k), count) : 0;
    }
    grid_print_wrapped(g, x, TAB_Y + 4, w, 2, line, st[ST_TEXT]);
}

/* The enemies in sight, the nearest to the nest first. */
static int draw_enemies(const ArenaSession *s, Grid *g, int y, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    int row = y + 2;
    int seen = 0;
    char line[120];
    grid_pane(g, at.info_x, y, at.info_w, h, tr(S_MO_WIN_ENEMIES), BOX_SINGLE, st[ST_FRAME]);
    for (int dist = 0; dist < ARENA_MAX_W + ARENA_MAX_H; dist++) {
        for (int i = 0; i < a->unit_count; i++) {
            const Unit *u = &a->units[i];
            if (u->side == SIDE_COLONY || !u->alive || !in_sight(s, u->x, u->y) || far_from(c, u->x, u->y) != dist) {
                continue;
            }
            seen++;
            if (row < y + h - 1) {
                grid_print_n(g, at.info_x + 2, row, u->side != SIDE_BUGS ? kind_name(u->kind) :
                             a->field.enabled ? species_name((Species)a->field.bug[i].species) : tr(S_MO_BUG), 11, st[ST_FAULT]);
                snprintf(line, sizeof line, "%4d  (%2d,%2d)  %2d/%-2d  %5d", u->id, u->x, u->y, u->hp, u->max_hp, dist);
                grid_print_n(g, at.info_x + 14, row++, line, at.info_w - 16, st[dist <= 4 ? ST_FAULT : ST_TEXT]);
            }
        }
    }
    for (int i = 0; a->field.enabled && i < a->spawn_count && row < y + h - 1; i++) {
        const bool live = in_sight(s, a->spawn_x[i], a->spawn_y[i]);
        if (!live && a->turn > MATCH_MAX_TURNS) continue;
        const struct HiveObservation last = live ?
            (struct HiveObservation){a->turn, a->field.hive[i].level + 1, a->field.hive[i].biomass, a->evolution.genes[i]} :
            s->match.hives[a->turn][i];
        if (!last.level) continue;
        snprintf(line, sizeof line, tr(S_MO_HIVE), last.level, a->spawn_x[i], a->spawn_y[i], last.biomass, last.turn, last.genes);
        grid_print_n(g, at.info_x + 2, row++, line, at.info_w - 4, st[live ? ST_WARM : ST_DIM]);
        seen++;
    }
    if (seen == 0) {
        grid_print_wrapped(g, at.info_x + 2, y + 1, at.info_w - 4, 2, tr(S_MO_NO_ENEMY), st[ST_DIM]);
    } else {
        grid_print_n(g, at.info_x + 2, y + 1, tr(S_MO_ENEMIES_HEAD), at.info_w - 4, st[ST_DIM]);
    }
    return seen;
}

static void draw_works(const ArenaSession *s, Grid *g, int y, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    int row = y + 2;
    char line[120];
    grid_pane(g, at.info_x, y, at.info_w, h, tr(S_MO_WIN_WORKS), BOX_SINGLE, st[ST_FRAME]);
    for (int i = 0; i < a->building_count && row < y + h - 1; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind == KIND_NONE || b->side != SIDE_COLONY) {
            continue;
        }
        const int integrity = arena_integrity(a, b);
        grid_print_n(g, at.info_x + 2, row, kind_name(b->kind), 11, st[ST_WARM]);
        if (b->work > 0) {
            snprintf(line, sizeof line, tr(S_MO_WORK_LEFT), b->level, b->x, b->y, b->work);
        } else {
            snprintf(line, sizeof line, "%4d  (%2d,%2d)  %2d     %5d", b->level, b->x, b->y, b->hp, far_from(c, b->x, b->y));
        }
        grid_print_n(g, at.info_x + 14, row++, line, at.info_w - 16, st[b->work == 0 && integrity <= 25 ? ST_FAULT : ST_TEXT]);
    }
    grid_print_n(g, at.info_x + 2, y + 1, tr(row == y + 2 ? S_MO_NO_WORKS : S_MO_WORKS_HEAD), at.info_w - 4, st[ST_DIM]);
}

void tactics_draw(ArenaSession *s, Grid *g)
{
    static Split columns_split, info_split;
    const BoardLook look = {view, ZOOM_NEAR, false, 0, 0};
    const SplitRow columns = split_columns(&columns_split, 0, g->cols, 0, 2, (SplitPane[]){{0, 20}, {48, 24}});
    const SplitRow info = split_lines(&info_split, TAB_Y, tab_height(g), 0, 3, (SplitPane[]){{7, 4}, {tab_share(g, 9), 4}, {0, 4}});
    at.info_x = columns.at[1];
    at.info_w = columns.size[1];
    at.home_h = info.size[0];
    board_draw_in(s, g, &look, 0, TAB_Y, columns.size[0], tab_height(g));
    draw_home(s, g);
    draw_enemies(s, g, info.at[1], info.size[1]);
    draw_works(s, g, info.at[2], info.size[2]);
    split_show(g, &columns, TAB_Y, TAB_Y + tab_height(g) - 1);
    split_show(g, &info, at.info_x, g->cols - 1);
}
