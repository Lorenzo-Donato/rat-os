#include <string.h>

#include "scenes/scenes.h"

/* "RatOS" in pixels; each cell shows two stacked pixels. */
static const char *const logo[] = {
    "..............................................",
    "######...........##.......#####.....######....",
    "##...##..........##......##...##...##.........",
    "##...##..#####..######...##...##...##.........",
    "######.......##..##......##...##....#####.....",
    "##.##....######..##......##...##.........##...",
    "##..##..##...##..##..##..##...##.........##...",
    "##...##..######...####....#####....######.....",
};

/* A side-view rat for the BIOS corner, facing right. */
static const char *const rat_badge[] = {
    "....................##....",
    "..........######...####...",
    "........###########.####..",
    "......###################.",
    "....###################...",
    "...##################.....",
    "..###.##.......##..##.....",
    "..#.......................",
    ".#........................",
    "#.........................",
};

void art_logo(Grid *grid, int x, int y, Style style)
{
    grid_pixels(grid, x, y, logo, (int)(sizeof logo / sizeof logo[0]), style);
}

int art_logo_width(void)
{
    return (int)strlen(logo[0]);
}

void art_rat_badge(Grid *grid, int x, int y, Style style)
{
    grid_pixels(grid, x, y, rat_badge, (int)(sizeof rat_badge / sizeof rat_badge[0]), style);
}

void art_rat_walk(Grid *grid, int x, int y, int frame, bool facing_left, Style body, Style detail)
{
    static const char *const right[2][2] = {
        {"~~(__^°>", "   ' '  "},
        {"~-(__^°>", "  '   ' "},
    };
    static const char *const left[2][2] = {
        {"<°^__)~~", "  ' '   "},
        {"<°^__)-~", " '   '  "},
    };
    const char *const *art = facing_left ? left[frame & 1] : right[frame & 1];
    grid_print(grid, x, y, art[0], body);
    /* feet only: the spaces between them must not erase the floor */
    for (int i = 0; art[1][i] != 0; i++) {
        if (art[1][i] != ' ') {
            grid_put(grid, x + i, y + 1, (uint32_t)art[1][i], detail);
        }
    }
    grid_put(grid, facing_left ? x + 1 : x + 6, y, 0x00B0, detail); /* the eye catches the light */
}

int art_rat_walk_width(void)
{
    return 8;
}
