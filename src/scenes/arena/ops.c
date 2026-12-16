#include "scenes/arena/ops.h"

#include <stdio.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/ui.h"

typedef enum { VIEW_MAP, VIEW_API, VIEW_RESOURCES, VIEW_COUNT } BoardView;

typedef struct {
    bool placed;        /* the cursor started on the nest */
    int cur_x, cur_y;
    BoardView view;
    int log_scroll;
    int log_turn;       /* a new turn brings the log back to the bottom */
} OpsView;

static OpsView ops;

/* --- input ------------------------------------------------------------------ */

static void restart_match(ArenaSession *s, uint32_t seed)
{
    session_restart(s, seed);
    session_say(s, tr(S_AR_RESTARTED), seed);
    ops.log_scroll = 0;
}

static void turn_keys(ArenaSession *s, App *app)
{
    if (IsKeyPressed(KEY_SPACE) || key_enter()) {
        if (s->play.mode == MODE_MANUAL) {
            session_play_turn(s, app);
        } else {
            s->play.running = !s->play.running && s->match.arena.outcome == OUTCOME_RUNNING;
            s->play.clock = 0.0;
        }
    }
    if (IsKeyPressed(KEY_M)) {
        s->play.mode = (Autonomy)((s->play.mode + 1) % MODE_COUNT);
        s->play.running = false;
    }
    if (IsKeyPressed(KEY_V)) {
        ops.view = (BoardView)((ops.view + 1) % VIEW_COUNT);
    }
    if (IsKeyPressed(KEY_R)) {
        restart_match(s, s->match.seed);
    }
    if (IsKeyPressed(KEY_N)) {
        restart_match(s, s->match.seed + 1);
    }
    int ch;
    while ((ch = key_char()) != 0) {
        if (ch == '+' || ch == '=') {
            playback_faster(&s->play);
        } else if (ch == '-') {
            playback_slower(&s->play);
        }
    }
}

static void cursor_keys(const Arena *a)
{
    if (key_alt()) return; /* page keys */
    if (key_hit(KEY_LEFT) && ops.cur_x > 0) ops.cur_x--;
    if (key_hit(KEY_RIGHT) && ops.cur_x < a->w - 1) ops.cur_x++;
    if (key_hit(KEY_UP) && ops.cur_y > 0) ops.cur_y--;
    if (key_hit(KEY_DOWN) && ops.cur_y < a->h - 1) ops.cur_y++;
}

static void log_keys(int shown)
{
    int page = key_page();
    if (page < 0) {
        int oldest = shown > 0 ? shown - 1 : 0;
        ops.log_scroll = ops.log_scroll + 8 < shown ? ops.log_scroll + 8 : oldest;
    }
    if (page > 0) {
        ops.log_scroll = ops.log_scroll > 8 ? ops.log_scroll - 8 : 0;
    }
}

void ops_input(ArenaSession *s, App *app)
{
    turn_keys(s, app);
    cursor_keys(&s->match.arena);
    log_keys(match_events_kept(&s->match));
}

/* --- drawing ---------------------------------------------------------------- */

enum { BOARD_X = 0, BOARD_Y = 1, BOARD_W = 29, BOARD_H = 15, SIDE_X = 29, SIDE_W = 71 };

static void unit_label(const Unit *u, char *out, size_t size)
{
    snprintf(out, size, tr(u->side == SIDE_COLONY ? S_UNIT_RAT : S_UNIT_BUG), u->id);
}

typedef struct {
    uint32_t left, right;   /* two characters per cell keep the board square-ish */
    PaletteIndex color;
} CellLook;

/* What look() would tell the program. */
static CellLook look_api(const Arena *a, int x, int y)
{
    int v = a->seen[y][x];
    char num[16];
    snprintf(num, sizeof num, "%2d", v);
    PaletteIndex color = v == TILE_UNKNOWN || v == TILE_FLOOR ? PAL_DIM : v == TILE_WALL ? PAL_PHOSPHOR : PAL_AMBER;
    return (CellLook){(uint32_t)(unsigned char)num[0], (uint32_t)(unsigned char)num[1], color};
}

static CellLook look_unit(const Unit *u)
{
    if (u->side == SIDE_COLONY) {
        return (CellLook){'r', (uint32_t)('0' + u->id % 10), PAL_SIGNAL};
    }
    return (CellLook){0x0436, ' ', PAL_FAULT};
}

static CellLook look_tile(const Arena *a, int x, int y, bool amounts)
{
    if (!a->known[y][x]) {
        return (CellLook){0x2591, 0x2591, PAL_CIRCUIT};
    }
    switch (a->tile[y][x]) {
    case TILE_WALL:
        return (CellLook){0x2593, 0x2593, PAL_PHOSPHOR};
    case TILE_CRUMBS:
        return (CellLook){0x2666, amounts ? (uint32_t)('0' + a->amount[y][x] % 10) : ' ', PAL_AMBER};
    case TILE_NEST:
        return (CellLook){0x2302, amounts ? (uint32_t)('0' + a->stored % 10) : 0x2302, PAL_SIGNAL};
    default:
        return (CellLook){0xB7, ' ', a->visible[y][x] ? PAL_PHOSPHOR : PAL_DIM};
    }
}

/* The unit the operator can see at a cell, or NULL. */
static const Unit *shown_unit(const Arena *a, int x, int y)
{
    int u = arena_unit_at(a, x, y);
    if (u < 0 || (!a->visible[y][x] && a->units[u].side != SIDE_COLONY)) {
        return NULL;
    }
    return &a->units[u];
}

static void draw_cell(const Arena *a, Grid *g, int sx, int sy, int x, int y)
{
    const Unit *u = a->known[y][x] ? shown_unit(a, x, y) : NULL;
    CellLook look = ops.view == VIEW_API ? look_api(a, x, y)
                  : u != NULL ? look_unit(u)
                              : look_tile(a, x, y, ops.view == VIEW_RESOURCES);
    bool cursor = x == ops.cur_x && y == ops.cur_y;
    Style st = style_of(look.color, cursor ? PAL_CIRCUIT : PAL_BG, ATTR_NONE);
    grid_put(g, sx, sy, look.left, st);
    grid_put(g, sx + 1, sy, look.right, st);
}

static void draw_board(const Arena *a, Grid *g)
{
    const Style *st = arena_styles();
    const StrId views[] = {S_AR_VIEW_MAP, S_AR_VIEW_API, S_AR_VIEW_RES};
    char title[96];
    snprintf(title, sizeof title, tr(S_AR_WIN_BOARD), tr(views[ops.view]));
    grid_window(g, BOARD_X, BOARD_Y, BOARD_W, BOARD_H, title, BOX_SINGLE, st[ST_FRAME]);
    int cols = (BOARD_W - 2 - 3) / 2;
    int rows = BOARD_H - 3;
    int ox = ops.cur_x >= cols ? ops.cur_x - cols + 1 : 0;
    int oy = ops.cur_y >= rows ? ops.cur_y - rows + 1 : 0;
    for (int x = 0; x < cols && ox + x < a->w; x++) {
        char n[16];
        snprintf(n, sizeof n, "%d", (ox + x) % 10);  /* one digit per column keeps them apart */
        grid_print(g, BOARD_X + 4 + x * 2, BOARD_Y + 1, n, (ox + x) == ops.cur_x ? st[ST_TEXT] : st[ST_DIM]);
    }
    for (int y = 0; y < rows && oy + y < a->h; y++) {
        char n[16];
        snprintf(n, sizeof n, "%2d", oy + y);
        grid_print(g, BOARD_X + 1, BOARD_Y + 2 + y, n, (oy + y) == ops.cur_y ? st[ST_TEXT] : st[ST_DIM]);
        for (int x = 0; x < cols && ox + x < a->w; x++) {
            draw_cell(a, g, BOARD_X + 4 + x * 2, BOARD_Y + 2 + y, ox + x, oy + y);
        }
    }
}

static void tile_text(const Arena *a, int x, int y, char *out, size_t size)
{
    if (!a->known[y][x]) {
        snprintf(out, size, "%s", tr(S_AR_TILE_UNKNOWN));
        return;
    }
    switch (a->tile[y][x]) {
    case TILE_WALL: snprintf(out, size, "%s", tr(S_AR_TILE_WALL)); break;
    case TILE_CRUMBS: snprintf(out, size, tr(S_AR_TILE_CRUMBS), a->amount[y][x]); break;
    case TILE_NEST: snprintf(out, size, tr(S_AR_TILE_NEST), a->stored); break;
    default: snprintf(out, size, "%s", tr(S_AR_TILE_FLOOR)); break;
    }
}

static void draw_cell_info(const Arena *a, Grid *g)
{
    const Style *st = arena_styles();
    int y0 = BOARD_Y + BOARD_H;
    grid_window(g, BOARD_X, y0, BOARD_W, 6, tr(S_AR_WIN_CELL), BOX_SINGLE, st[ST_FRAME]);
    int x = ops.cur_x;
    int y = ops.cur_y;
    char line[128];
    snprintf(line, sizeof line, tr(S_AR_CELL_POS), x, y, x, y, a->seen[y][x]);
    grid_print_n(g, BOARD_X + 2, y0 + 1, line, BOARD_W - 4, st[ST_TEXT]);
    tile_text(a, x, y, line, sizeof line);
    grid_print_n(g, BOARD_X + 2, y0 + 2, line, BOARD_W - 4, st[ST_WARM]);
    const Unit *un = shown_unit(a, x, y);
    if (un != NULL) {
        char name[32];
        unit_label(un, name, sizeof name);
        snprintf(line, sizeof line, tr(S_AR_UNIT_LINE), name, un->hp, un->max_hp, un->cargo, un->cargo_max);
        grid_print_wrapped(g, BOARD_X + 2, y0 + 3, BOARD_W - 4, 2, line, st[ST_TEXT]);
    } else {
        grid_print_wrapped(g, BOARD_X + 2, y0 + 3, BOARD_W - 4, 2, tr(a->visible[y][x] ? S_AR_NOBODY : S_AR_HIDDEN), st[ST_DIM]);
    }
}

static void draw_control(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    int y0 = BOARD_Y + BOARD_H + 6;
    int h = SCREEN_ROWS - 2 - y0;
    grid_window(g, BOARD_X, y0, BOARD_W, h, tr(S_AR_WIN_CONTROL), BOX_SINGLE, st[ST_FRAME]);
    const StrId modes[] = {S_AR_MODE_MANUAL, S_AR_MODE_SEMI, S_AR_MODE_AUTO};
    int y = y0 + 1;
    y += grid_print_wrapped(g, BOARD_X + 2, y, BOARD_W - 4, 2, tr(modes[s->play.mode]), st[ST_TEXT]);
    char line[128];
    snprintf(line, sizeof line, tr(s->play.running ? S_AR_RUNNING : S_AR_PAUSED), playback_rate(&s->play));
    grid_print_n(g, BOARD_X + 2, y++, line, BOARD_W - 4, s->play.running ? st[ST_WARM] : st[ST_DIM]);
    if (s->bot.ok) {
        snprintf(line, sizeof line, tr(S_AR_BUILD_SHORT), s->build_number, s->bot.result.warning_count);
        grid_print_n(g, BOARD_X + 2, y++, line, BOARD_W - 4, s->bot.result.warning_count > 0 ? st[ST_WARM] : st[ST_DIM]);
    } else {
        grid_print_n(g, BOARD_X + 2, y++, tr(s->build_number == 0 ? S_AR_BUILD_NONE : S_AR_BUILD_FAIL),
                     BOARD_W - 4, s->build_number == 0 ? st[ST_DIM] : st[ST_FAULT]);
    }
    snprintf(line, sizeof line, "seed %u", s->match.seed);
    if (y < y0 + h - 1) {
        grid_print_n(g, BOARD_X + 2, y, line, BOARD_W - 4, st[ST_DIM]);
    }
}

/* What the rat did last: an action with its line, an error, or nothing. */
static void doing_text(const Unit *u, const BotReport *r, char *out, size_t size)
{
    if (!u->alive) {
        snprintf(out, size, "%s", tr(S_AR_FALLEN));
    } else if (r->failed) {
        snprintf(out, size, tr(S_AR_ERR_AT), r->error.line);
    } else {
        char act[32];
        arena_intent_text(&r->intent, act, sizeof act);
        if (r->intent.kind == ACT_NONE) {
            snprintf(out, size, "%s", act);
        } else {
            snprintf(out, size, "%s l.%d", act, r->intent.line);
        }
    }
}

static void draw_colony(const Match *m, Grid *g)
{
    const Style *st = arena_styles();
    int h = 9;
    char title[120];
    snprintf(title, sizeof title, tr(S_AR_WIN_COLONY), m->arena.turn, m->arena.max_turns, m->arena.stored, m->arena.goal,
             arena_colony_alive(&m->arena));
    grid_window(g, SIDE_X, BOARD_Y, SIDE_W, h, title, BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, SIDE_X + 2, BOARD_Y + 1, tr(S_AR_COL_HEADER), SIDE_W - 4, st[ST_DIM]);
    int y = BOARD_Y + 2;
    for (int i = 0; i < m->arena.unit_count && y < BOARD_Y + h - 1; i++) {
        const Unit *u = &m->arena.units[i];
        if (u->side != SIDE_COLONY) {
            continue;
        }
        const BotReport *r = &m->reports[i];
        char act[48];
        doing_text(u, r, act, sizeof act);
        char line[160];
        snprintf(line, sizeof line, "r%-5d %d/%-3d %d/%-4d (%2d,%2d)  %-18s %5d", u->id, u->hp, u->max_hp, u->cargo,
                 u->cargo_max, u->x, u->y, act, r->steps);
        Style row = !u->alive ? st[ST_DIM] : r->failed ? st[ST_FAULT] : st[ST_TEXT];
        grid_print_n(g, SIDE_X + 2, y++, line, SIDE_W - 4, row);
    }
}

static Style event_style(EventKind kind)
{
    const Style *st = arena_styles();
    switch (kind) {
    case EV_INVALID:
    case EV_SCRIPT_ERROR:
    case EV_DIED:
    case EV_BITE:
        return st[ST_FAULT];
    case EV_DELIVERED:
    case EV_OUTCOME:
        return st[ST_WARM];
    case EV_MOVED:
        return st[ST_DIM];
    default:
        return st[ST_TEXT];
    }
}

static void draw_events(const Match *m, Grid *g)
{
    const Style *st = arena_styles();
    int y0 = BOARD_Y + 9;
    int h = SCREEN_ROWS - 2 - y0;
    grid_window(g, SIDE_X, y0, SIDE_W, h, tr(S_AR_WIN_EVENTS), BOX_SINGLE, st[ST_FRAME]);
    int rows = h - 2;
    int kept = match_events_kept(m);
    /* newest at the bottom; PgUp scrolls back */
    int last = kept - 1 - ops.log_scroll;
    int first = last - rows + 1;
    if (first < 0) {
        first = 0;
    }
    int y = y0 + 1;
    for (int k = first; k <= last; k++) {
        const PastEvent *p = match_event(m, k);
        char text[220];
        char line[240];
        arena_event_text(&m->arena, &p->ev, text, sizeof text);
        snprintf(line, sizeof line, "%3d %s", p->turn, text);
        grid_print_n(g, SIDE_X + 2, y++, line, SIDE_W - 4, event_style(p->ev.kind));
    }
}

void ops_draw(ArenaSession *s, Grid *g)
{
    const Match *m = &s->match;
    if (!ops.placed) {
        ops.placed = true;
        ops.cur_x = m->arena.nest_x;
        ops.cur_y = m->arena.nest_y;
    }
    if (ops.log_turn != m->arena.turn) {
        ops.log_turn = m->arena.turn;
        ops.log_scroll = 0;
    }
    draw_board(&m->arena, g);
    draw_cell_info(&m->arena, g);
    draw_control(s, g);
    draw_colony(m, g);
    draw_events(m, g);
}
