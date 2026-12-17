#include "arena/rules.h"

#include <string.h>

/* Breadth first, from the goal back, so the first step is read off the
 * distances around the rat. Unknown cells count as floor: a rat that only
 * crossed what it knows would never explore. */
static int first_step(const Arena *a, Side side, int x, int y, int tx, int ty, int steps, bool around)
{
    static int16_t dist[ARENA_MAX_H][ARENA_MAX_W];
    static int16_t queue[ARENA_MAX_W * ARENA_MAX_H];
    const Colony *c = &a->colony[side];
    if (!arena_in_bounds(a, tx, ty) || (x == tx && y == ty)) {
        return -1;
    }
    memset(dist, -1, sizeof dist);
    int head = 0;
    int tail = 0;
    dist[ty][tx] = 0;
    queue[tail++] = (int16_t)(ty * a->w + tx);
    while (head < tail && dist[y][x] < 0) {
        int cx = queue[head] % a->w;
        int cy = queue[head++] / a->w;
        if (dist[cy][cx] >= steps) {
            return -1;
        }
        for (int d = 0; d < DIR_COUNT; d++) {
            int nx = cx + dir_dx(d);
            int ny = cy + dir_dy(d);
            if (!arena_in_bounds(a, nx, ny) || dist[ny][nx] >= 0) {
                continue;
            }
            int tile = c->seen[ny][nx];
            bool taken = around && c->visible[ny][nx] && arena_unit_at(a, nx, ny) >= 0 && !(nx == x && ny == y);
            if ((tile == TILE_FLOOR || tile == TILE_UNKNOWN) && !taken) {
                dist[ny][nx] = (int16_t)(dist[cy][cx] + 1);
                queue[tail++] = (int16_t)(ny * a->w + nx);
            }
        }
    }
    /* equal ways: each colony prefers the mirror of the other's */
    const int first = side == SIDE_RIVAL ? DIR_SOUTH : DIR_NORTH;
    for (int k = 0; k < DIR_COUNT && dist[y][x] > 0; k++) {
        int d = (first + k) % DIR_COUNT;
        int nx = x + dir_dx(d);
        int ny = y + dir_dy(d);
        if (arena_in_bounds(a, nx, ny) && dist[ny][nx] == dist[y][x] - 1 && dist[ny][nx] >= 0) {
            return d;
        }
    }
    return -1;
}

int arena_route(const Arena *a, Side side, int x, int y, int tx, int ty)
{
    return first_step(a, side, x, y, tx, ty, ARENA_MAX_W * ARENA_MAX_H, true);
}

int arena_toward(const Arena *a, Side side, int x, int y, int tx, int ty)
{
    return first_step(a, side, x, y, tx, ty, TOWARD_STEPS, false);
}
