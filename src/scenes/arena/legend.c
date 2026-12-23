#include "scenes/arena/legend.h"

#include "core/i18n.h"
#include "scenes/arena/board.h"
#include "scenes/arena/picture.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"

enum { LEGEND_W = 66, COLUMN_W = 30, HALF_W = 15 };

static void put_look(Grid *g, int x, int y, uint32_t left, uint32_t right, Style look)
{
    grid_put(g, x, y, left, look);
    grid_put(g, x + 1, y, right, look);
}

static void entry(Grid *g, int x, int y, int w, uint32_t left, uint32_t right, Style look, const char *text)
{
    put_look(g, x, y, left, right, look);
    grid_print_n(g, x + 3, y, text, w - 3, arena_styles()[ST_TEXT]);
}

static int heading(Grid *g, int x, int y, StrId text)
{
    grid_print_n(g, x, y, tr(text), COLUMN_W, arena_styles()[ST_WARM]);
    return y + 1;
}

/* Rats come from the board's own drawing, so they cannot look different. */
static void rat(Grid *g, int x, int y, Kind kind, Side side, bool followed, const char *text)
{
    const Unit u = {.side = side, .kind = kind, .id = 1};
    const CellLook c = picture_unit(&u, followed, false);
    entry(g, x, y, HALF_W, c.left, c.right, c.style, text);
}

static void draw_map(Grid *g, int x, int y)
{
    const Style onto = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    const struct {
        uint32_t left, right;
        Style look;
        StrId text;
    } map[] = {
        {0xB7, ' ', arena_ink(PAL_PHOSPHOR), S_SY_FLOOR},
        {0xB7, ' ', arena_ink(PAL_DIM), S_SY_FLOOR_FAR},
        {0x2591, 0x2591, arena_ink(PAL_CIRCUIT), S_SY_FOG},
        {0x2593, 0x2593, arena_ink(PAL_PHOSPHOR), S_SY_WALL},
        {'>', '<', arena_ink(PAL_AMBER), S_SY_TARGET},
        {0x2302, 0x2302, arena_ink(PAL_SIGNAL), S_SY_NEST},
        {0x2302, 0x2302, arena_ink(PAL_FAULT), S_SY_RIVAL_NEST},
        {stock_mark(MAT_BYTES), ' ', arena_ink(PAL_AMBER), S_SY_BYTES},
        {stock_mark(MAT_WOOD), ' ', arena_ink(PAL_SIGNAL), S_SY_WOOD},
        {stock_mark(MAT_SCRAP), ' ', arena_ink(PAL_AMBER), S_SY_SCRAP},
        {stock_mark(MAT_STONE), ' ', arena_ink(PAL_SIGNAL), S_SY_STONE},
        {0xA4, '2', onto, S_SY_FIND},
        {'%', '&', style_of(PAL_FAULT, PAL_CIRCUIT, ATTR_NONE), S_SY_CORRUPT},
    }, turn[] = {
        {0x2192, ' ', arena_ink(PAL_SIGNAL), S_SY_CAME},
        {'r', '!', arena_stamp(PAL_FAULT), S_SY_REFUSED},
        {'+', '3', arena_stamp(PAL_AMBER), S_SY_GAIN},
        {'-', '1', arena_stamp(PAL_FAULT), S_SY_DAMAGE},
        {0x2020, '.', arena_ink(PAL_FAULT), S_SY_FALLEN},
        {0x2591, ' ', arena_ink(PAL_FAULT), S_SY_RUIN},
        {'r', 0x2248, arena_stamp(PAL_AMBER), S_SY_HOT},
        {0x2588, 0xB7, arena_ink(PAL_AMBER), S_SY_HEAT},
        {0x2502, ' ', arena_ink(PAL_PHOSPHOR), S_SY_RAN},
        {0x25B8, ' ', arena_ink(PAL_SIGNAL), S_SY_ACTED},
    };
    y = heading(g, x, y, S_SY_MAP);
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) {
        entry(g, x, y++, COLUMN_W, map[i].left, map[i].right, map[i].look, tr(map[i].text));
    }
    y = heading(g, x, y, S_SY_TURN);
    for (size_t i = 0; i < sizeof turn / sizeof turn[0]; i++) {
        entry(g, x, y++, COLUMN_W, turn[i].left, turn[i].right, turn[i].look, tr(turn[i].text));
    }
}

static void draw_things(Grid *g, int x, int y)
{
    const Style mine = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    int n = 0;
    y = heading(g, x, y, S_SY_RATS);
    for (Kind k = UNIT_WORKER; k < KIND_END; k++, n++) {
        rat(g, x + n % 2 * HALF_W, y + n / 2, k, SIDE_COLONY, false, kind_name(k));
    }
    rat(g, x + n % 2 * HALF_W, y + n / 2, KIND_NONE, SIDE_BUGS, false, tr(S_SY_BUG));
    y = heading(g, x, y + n / 2 + 1, S_SY_WORKS);
    n = 0;
    for (Kind k = BUILD_STORE; k < BUILD_END; k++, n++) {
        const uint32_t letter = (uint32_t)kind_letter(k);
        entry(g, x + n % 2 * HALF_W, y + n / 2, HALF_W, letter, k == BUILD_FENCE || k == BUILD_PIPE ? letter : '1', mine, kind_name(k));
    }
    y += (n + 1) / 2;
    entry(g, x, y++, COLUMN_W, 'F', 0x2592, style_of(PAL_DIM, PAL_CIRCUIT, ATTR_NONE), tr(S_SY_SITE));
    entry(g, x, y++, COLUMN_W, '?', ' ', arena_ink(PAL_DIM), tr(S_SY_UNSEEN));
    y = heading(g, x, y, S_SY_COLORS);
    rat(g, x, y, UNIT_WORKER, SIDE_COLONY, false, tr(S_SY_MINE));
    rat(g, x + HALF_W, y++, UNIT_WORKER, SIDE_COLONY, true, tr(S_SY_FOLLOWED));
    rat(g, x, y, UNIT_WORKER, SIDE_RIVAL, false, tr(S_SY_RIVAL));
    entry(g, x + HALF_W, y++, HALF_W, 0xB7, ' ', style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE), tr(S_SY_CURSOR));
    y = heading(g, x, y, S_SY_TASK);
    entry(g, x, y, HALF_W, '0', '7', mine, tr(S_SY_MARK));
    entry(g, x + HALF_W, y++, HALF_W, '0', '7', arena_stamp(PAL_AMBER), tr(S_SY_MARK_LIT));
    entry(g, x, y, HALF_W, '[', ']', arena_ink(PAL_FAULT), tr(S_SY_MARK_RIVAL));
    entry(g, x + HALF_W, y, HALF_W, 0x25BC, ' ', arena_ink(PAL_FAULT), tr(S_SY_RAIN));
}

void legend_draw(Grid *g)
{
    const int x = g->cols - LEGEND_W;
    grid_window(g, x, BOARD_Y, LEGEND_W, g->rows - 2 - BOARD_Y, tr(S_SY_TITLE), BOX_SINGLE, arena_styles()[ST_WARM]);
    draw_map(g, x + 2, BOARD_Y + 1);
    draw_things(g, x + 2 + COLUMN_W + 2, BOARD_Y + 1);
}
