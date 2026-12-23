#include "term/split.h"

#include "test.h"

/* The mouse on dividers, frame by frame, as main.c does it: the pointer
 * goes to what the last frame showed, and the screen is laid out again. */

enum { W = 100, H = 30 };

static Grid g;
static Split columns, lines;
static SplitRow across, down;
static double now;

/* Two columns; the right one has three panes, one over the other. */
static void draw_frame(void)
{
    split_begin();
    grid_clear(&g, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    across = split_columns(&columns, 0, W, 0, 2, (SplitPane[]){{30, 20}, {0, 40}});
    down = split_lines(&lines, 0, H, 0, 3, (SplitPane[]){{10, 4}, {10, 4}, {0, 4}});
    grid_window(&g, 0, 0, across.size[0], H, "a", BOX_SINGLE, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    for (int i = 0; i < 3; i++) {
        grid_window(&g, across.at[1], down.at[i], across.size[1], down.size[i], "b", BOX_SINGLE, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    }
    split_show(&g, &across, 0, H - 1);
    split_show(&g, &down, across.at[1], W - 1);
}

/* One frame with the mouse at a cell, which may be outside the grid.
 * Returns the pointer that the scene gets. */
static GridPointer frame(int x, int y, bool left, bool right)
{
    static bool was_left, was_right;
    const bool inside = x >= 0 && x < W && y >= 0 && y < H;
    GridPointer p = {.x = inside ? x : -1, .y = inside ? y : -1, .held = left, .right = right};
    p.near_x = x < 0 ? 0 : x < W ? x : W - 1;
    p.near_y = y < 0 ? 0 : y < H ? y : H - 1;
    p.down = inside && left;
    p.pressed = p.down && !was_left;
    p.right_pressed = inside && right && !was_right;
    was_left = left;
    was_right = right;
    now += 1.0;
    split_input(&p, now);
    draw_frame();
    return p;
}

static void start(void)
{
    frame(60, 5, false, false);
    columns = lines = (Split){0};
    draw_frame();
}

static void test_layout(void)
{
    start();
    CHECK(across.size[0] == 30 && across.at[1] == 30 && across.size[1] == 70);
    CHECK(down.at[1] == 10 && down.at[2] == 20 && down.size[2] == 10);
    /* a gap belongs to nobody, and the pane without a wish may come first */
    Split s = {0};
    SplitRow r = split_columns(&s, 0, 100, 1, 2, (SplitPane[]){{0, 39}, {37, 31}});
    CHECK(r.size[0] == 62 && r.at[1] == 63 && r.size[1] == 37);
    /* wishes give way to the least of the others */
    r = split_columns(&s, 0, 80, 0, 2, (SplitPane[]){{70, 20}, {0, 36}});
    CHECK(r.size[0] == 44 && r.size[1] == 36);
}

static void test_drag(void)
{
    start();
    /* either border takes the divider, and holding it moves nothing */
    for (int x = 29; x <= 30; x++) {
        GridPointer p = frame(x, 5, true, false);
        CHECK(p.x == -1 && !p.pressed && !p.down);
        CHECK(across.size[0] == 30 && columns.panes == 0);
        p = frame(x, 5, false, false);
        CHECK(p.x == x);
    }
    frame(29, 5, true, false);
    frame(49, 5, true, false);
    CHECK(across.size[0] == 50 && across.size[1] == 50);
    CHECK(split_hold() == SPLIT_SIDEWAYS);
    /* out of the picture it goes on, to the least of the neighbor */
    frame(300, -7, true, false);
    CHECK(across.size[1] == 40);
    frame(-20, 5, true, false);
    CHECK(across.size[0] == 20);
    /* and comes back with the mouse */
    frame(39, 5, true, false);
    CHECK(across.size[0] == 40);
    frame(39, 5, false, false);
    frame(70, 5, false, false);
    CHECK(across.size[0] == 40 && split_hold() == SPLIT_NONE);
}

static void test_neighbors(void)
{
    start();
    /* the divider between the first two leaves the third alone */
    frame(60, 10, true, false);
    CHECK(split_hold() == SPLIT_UPDOWN);
    frame(60, 13, true, false);
    CHECK(down.size[0] == 13 && down.size[1] == 7 && down.at[2] == 20);
    frame(60, 25, true, false);
    CHECK(down.size[1] == 4 && down.at[2] == 20 && down.size[2] == 10);
    frame(60, 25, false, false);
    /* on the left there is no such divider */
    GridPointer p = frame(10, 16, true, false);
    CHECK(p.pressed && p.x == 10);
    frame(10, 16, false, false);
}

static void test_crossing(void)
{
    start();
    frame(30, 10, true, false);
    CHECK(split_hold() == SPLIT_BOTH);
    frame(35, 12, true, false);
    CHECK(across.size[0] == 35 && down.size[0] == 12);
    frame(35, 12, false, false);
}

static void test_right_button(void)
{
    start();
    /* from the middle of a pane, the nearest divider of each direction */
    GridPointer p = frame(60, 18, false, true);
    CHECK(p.x == -1);
    CHECK(across.size[0] == 30 && down.at[2] == 20);
    frame(55, 21, false, true);
    CHECK(across.size[0] == 25 && down.at[2] == 23 && down.at[1] == 10);
    frame(55, 21, false, false);
    frame(50, 25, false, false);
    CHECK(across.size[0] == 25 && down.at[2] == 23);
}

static void test_scene_first(void)
{
    start();
    /* what began in a scene, such as marking text, does not take a divider */
    GridPointer p = frame(20, 5, true, false);
    CHECK(p.pressed);
    p = frame(30, 5, true, false);
    CHECK(p.down && p.x == 30 && split_hold() == SPLIT_NONE);
    frame(45, 5, true, false);
    CHECK(across.size[0] == 30);
    frame(45, 5, false, false);
    /* a cell off the border is the scene's */
    p = frame(31, 5, true, false);
    CHECK(p.pressed && p.x == 31);
    frame(31, 5, false, false);
}

static void test_two_clicks(void)
{
    start();
    frame(30, 5, true, false);
    frame(44, 5, true, false);
    frame(44, 5, false, false);
    CHECK(across.size[0] == 44);
    frame(44, 5, true, false); /* a second later: only a click */
    frame(44, 5, false, false);
    CHECK(across.size[0] == 44);
    now -= 1.8;                /* the next comes a fifth of a second after it */
    frame(44, 5, true, false);
    CHECK(across.size[0] == 30);
    frame(60, 5, true, false); /* and holds nothing */
    CHECK(across.size[0] == 30);
    frame(60, 5, false, false);
}

static void test_shares(void)
{
    /* a larger window keeps the shares; the same one, the very cells */
    for (int to = 20; to <= 60; to++) {
        start();
        frame(30, 5, true, false);
        frame(to, 5, true, false);
        frame(to, 5, false, false);
        CHECK(across.size[0] == to);
    }
    SplitRow wide = split_columns(&columns, 0, 2 * W, 0, 2, (SplitPane[]){{30, 20}, {0, 40}});
    CHECK(wide.size[0] == 120);
}

static void test_gone(void)
{
    start();
    frame(30, 5, true, false);
    split_begin(); /* another screen, without dividers */
    GridPointer p = {.x = 50, .y = 5, .near_x = 50, .near_y = 5, .held = true, .down = true};
    split_input(&p, now);
    CHECK(split_hold() == SPLIT_NONE && columns.panes == 0 && p.x == 50);
    draw_frame();
    frame(50, 5, false, false);
}

static void test_light(void)
{
    start();
    CHECK(grid_at(&g, 30, 5)->style.fg == PAL_PHOSPHOR);
    frame(30, 5, false, false);
    CHECK(grid_at(&g, 29, 5)->style.fg == PAL_AMBER && grid_at(&g, 30, 5)->style.fg == PAL_AMBER);
    frame(60, 10, false, false);
    CHECK(grid_at(&g, 60, 9)->style.fg == PAL_AMBER);
    CHECK(grid_at(&g, 33, 10)->cp == 'b'); /* the title stays */
}

static void test_pane(void)
{
    const Style st = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    grid_clear(&g, st);
    grid_pane(&g, 2, 2, 10, 4, "", BOX_SINGLE, st);
    grid_print(&g, 4, 3, "longer than the pane", st);
    grid_print(&g, 4, 5, "below", st);
    CHECK(grid_at(&g, 10, 3)->cp == ' ' && grid_at(&g, 9, 3)->cp == 'r');
    CHECK(grid_at(&g, 11, 3)->cp == 0x2502 && grid_at(&g, 12, 3)->cp == ' ');
    CHECK(grid_at(&g, 4, 5)->cp == 0x2500);
    grid_window(&g, 20, 2, 10, 4, "", BOX_SINGLE, st); /* ends it */
    CHECK(grid_at(&g, 20, 2)->cp == 0x250C);
    grid_pane(&g, 2, 2, 10, 4, "", BOX_SINGLE, st);
    grid_unclip(&g);
    grid_put(&g, 0, 0, 'x', st);
    CHECK(grid_at(&g, 0, 0)->cp == 'x');
}

void test_split(void)
{
    if (!grid_init(&g, W, H)) {
        CHECK(false);
        return;
    }
    draw_frame();
    test_layout();
    test_drag();
    test_neighbors();
    test_crossing();
    test_right_button();
    test_scene_first();
    test_two_clicks();
    test_shares();
    test_gone();
    test_light();
    test_pane();
    split_begin();
    split_release();
    grid_free(&g);
}
