#include "scenes/split.h"

#include <stddef.h>

#include "raylib.h"

static int want_cursor = MOUSE_CURSOR_DEFAULT;
static int applied_cursor = MOUSE_CURSOR_DEFAULT;
static bool any_dragging = false;

static int clamp_int(int v, int lo, int hi)
{
    if (hi < lo) return lo;
    return v < lo ? lo : v > hi ? hi : v;
}

void split_frame_begin(void)
{
    want_cursor = MOUSE_CURSOR_DEFAULT;
    any_dragging = false;
}

void split_frame_end(bool scripted)
{
    if (scripted) {
        return;
    }
    if (want_cursor != applied_cursor) {
        SetMouseCursor(want_cursor);
        applied_cursor = want_cursor;
    }
}

bool split_is_dragging(void)
{
    return any_dragging;
}

int split_resolve(const SplitDrag *d, int fallback, int min_size, int max_size)
{
    int v = (d != NULL && d->size > 0) ? d->size : fallback;
    return clamp_int(v, min_size, max_size);
}

bool split_v_update(SplitDrag *d, const GridPointer *p, int total_cols,
                    int border_x, int y0, int y1,
                    int min_size, int max_size, bool from_right)
{
    if (d == NULL || p == NULL) return false;
    bool in_y = p->y >= y0 && p->y <= y1;
    bool near_x = p->x >= border_x - 1 && p->x <= border_x + 1;
    d->hovered = (p->x >= 0 && in_y && near_x);

    if (d->hovered && p->pressed) {
        d->dragging = true;
    }
    if (d->dragging && !p->down) {
        d->dragging = false;
    }
    if (d->dragging) {
        int raw = from_right ? (total_cols - p->x) : p->x;
        d->size = clamp_int(raw, min_size, max_size);
        want_cursor = MOUSE_CURSOR_RESIZE_EW;
        any_dragging = true;
        return true;
    }
    if (d->hovered) {
        want_cursor = MOUSE_CURSOR_RESIZE_EW;
    }
    return false;
}

bool split_h_update(SplitDrag *d, const GridPointer *p, int total_rows,
                    int border_y, int x0, int x1,
                    int min_size, int max_size, bool from_bottom)
{
    if (d == NULL || p == NULL) return false;
    bool in_x = p->x >= x0 && p->x <= x1;
    bool near_y = p->y >= border_y - 1 && p->y <= border_y + 1;
    d->hovered = (p->y >= 0 && in_x && near_y);

    if (d->hovered && p->pressed) {
        d->dragging = true;
    }
    if (d->dragging && !p->down) {
        d->dragging = false;
    }
    if (d->dragging) {
        int raw = from_bottom ? (total_rows - p->y) : p->y;
        d->size = clamp_int(raw, min_size, max_size);
        want_cursor = MOUSE_CURSOR_RESIZE_NS;
        any_dragging = true;
        return true;
    }
    if (d->hovered) {
        want_cursor = MOUSE_CURSOR_RESIZE_NS;
    }
    return false;
}

void split_v_draw(const SplitDrag *d, Grid *g, int border_x, int y0, int y1)
{
    if (d == NULL || (!d->hovered && !d->dragging)) return;
    if (border_x < 0 || border_x >= g->cols) return;
    Style st = style_of(d->dragging ? PAL_SIGNAL : PAL_AMBER, PAL_BG, ATTR_NONE);
    int mid = (y0 + y1) / 2;
    for (int y = y0 + 1; y < y1; y++) {
        uint32_t ch = (y >= mid - 1 && y <= mid + 1) ? 0x2551 /* ║ */ : 0x2502 /* │ */;
        grid_put(g, border_x, y, ch, st);
    }
}

void split_h_draw(const SplitDrag *d, Grid *g, int border_y, int x0, int x1)
{
    if (d == NULL || (!d->hovered && !d->dragging)) return;
    if (border_y < 0 || border_y >= g->rows) return;
    Style st = style_of(d->dragging ? PAL_SIGNAL : PAL_AMBER, PAL_BG, ATTR_NONE);
    int mid = (x0 + x1) / 2;
    for (int x = x0 + 1; x < x1; x++) {
        uint32_t ch = (x >= mid - 2 && x <= mid + 2) ? 0x2550 /* ═ */ : 0x2500 /* ─ */;
        grid_put(g, x, border_y, ch, st);
    }
}
