#include "scenes/arena/graph.h"

#include "scenes/arena/ui.h"

static int columns_of(GraphBox box, int n)
{
    return n < box.w ? n : box.w;
}

int graph_column(GraphBox box, int n, int i)
{
    return n > 0 ? box.x + i * columns_of(box, n) / n : box.x;
}

static int average(const int *values, int from, int to)
{
    int sum = 0;
    for (int i = from; i < to; i++) {
        sum += values[i];
    }
    return (sum + to - from - 1) / (to - from); /* a little is not nothing */
}

static int largest(const int *values, int n)
{
    int top = 1;
    for (int i = 0; i < n; i++) {
        top = values[i] > top ? values[i] : top;
    }
    return top;
}

int graph_draw(Grid *g, GraphBox box, const int *values, int n, int most, PaletteIndex color)
{
    const int columns = columns_of(box, n);
    most = most > 0 ? most : largest(values, n);
    for (int c = 0; c < columns; c++) {
        const int value = average(values, c * n / columns, (c + 1) * n / columns);
        const int half = (value * box.h * 2 + most - 1) / most;
        for (int row = 0; row < box.h; row++) {
            const int left = half - row * 2;
            grid_put(g, box.x + c, box.y + box.h - 1 - row, left >= 2 ? 0x2588 : left == 1 ? 0x2584 : ' ', arena_ink(color));
        }
    }
    return columns;
}

void graph_rebuilds(Grid *g, GraphBox box, const Waste *w)
{
    for (int t = 2; t <= w->last; t++) {
        if (w->at[t].version != w->at[t - 1].version) {
            grid_put(g, graph_column(box, w->last, t - 1), box.y + box.h, '^', arena_ink(PAL_SIGNAL));
        }
    }
}

void graph_level(Grid *g, int x, int y, int w, int value, int most, PaletteIndex color)
{
    const int lit = most > 0 ? (value * w + most / 2) / most : 0;
    for (int i = 0; i < w; i++) {
        grid_put(g, x + i, y, i < lit ? 0x2588 : 0xB7, arena_ink(i < lit ? color : PAL_DIM));
    }
}
