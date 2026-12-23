#include "term/split.h"

#include <math.h>
#include <stdlib.h>

enum { MOST_SHOWN = 8 };

#define TWO_CLICKS 0.35 /* seconds */

/* A row of panes on the screen, and the cells its dividers cross. */
typedef struct {
    SplitRow row;
    int first, last;
} Shown;

/* A divider: the one after a pane. */
typedef struct {
    const Split *split; /* NULL: none */
    int pane;
    int offset;         /* from the divider to the pointer */
} Grip;

/* One divider of each direction may be held: at a crossing, both are. */
enum { UPRIGHT, LEVEL, WAYS };

static Shown shown[MOST_SHOWN];
static int shown_count;
static Grip held[WAYS];
static Grip hovered[WAYS];
static bool by_right;
static double clicked_at = -1.0;
static Grip clicked[WAYS];

static int clamp(int v, int lo, int hi)
{
    v = v > hi ? hi : v;
    return v < lo ? lo : v;
}

/* --- layout ------------------------------------------------------------------- */

static SplitRow lay_out(Split *s, bool upright, int from, int length, int gap, int panes, const SplitPane *pane)
{
    SplitRow r = {.split = s, .upright = upright, .panes = panes, .from = from, .length = length, .gap = gap};
    int wanted = 0;
    int after = 0; /* the least that the panes still to place take */
    for (int i = 0; i < panes; i++) {
        r.least[i] = pane[i].least;
        wanted += pane[i].want;
        after += pane[i].least + (i > 0 ? gap : 0);
    }
    const int left = length - gap * (panes - 1) - wanted;
    const int end = from + length;
    int at = from;
    for (int i = 0; i < panes; i++) {
        after -= pane[i].least + (i > 0 ? gap : 0);
        int size = pane[i].want > 0 ? pane[i].want : left;
        if (s->panes == panes && i < panes - 1) {
            size = from + (int)lround(s->end[i] * length) - at;
        }
        const int most = end - at - after - (i < panes - 1 ? gap : 0);
        r.at[i] = at;
        r.size[i] = i == panes - 1 ? end - at : clamp(size, pane[i].least, most);
        at += r.size[i] + gap;
    }
    return r;
}

SplitRow split_columns(Split *s, int x, int w, int gap, int panes, const SplitPane *pane)
{
    return lay_out(s, true, x, w, gap, panes, pane);
}

SplitRow split_lines(Split *s, int y, int h, int gap, int panes, const SplitPane *pane)
{
    return lay_out(s, false, y, h, gap, panes, pane);
}

/* The first cell after a pane. */
static int end_of(const SplitRow *r, int pane)
{
    return r->at[pane] + r->size[pane];
}

/* The divider goes to a cell, or as near as its two neighbors allow. The
 * others are written down where they are, so that they stay there. */
static void move_divider(const SplitRow *r, int pane, int to)
{
    const int lo = r->at[pane] + r->least[pane];
    const int hi = end_of(r, pane + 1) - r->least[pane + 1] - r->gap;
    to = clamp(to, lo, hi);
    if (to == end_of(r, pane)) {
        return;
    }
    Split *s = r->split;
    s->panes = r->panes;
    for (int i = 0; i < r->panes - 1; i++) {
        s->end[i] = (double)((i == pane ? to : end_of(r, i)) - r->from) / r->length;
    }
}

/* --- drawing ------------------------------------------------------------------- */

static bool same(const Grip *g, const SplitRow *r, int pane)
{
    return g->split == r->split && g->pane == pane;
}

static bool is_line(const Cell *c)
{
    return c != NULL && c->cp >= 0x2500 && c->cp < 0x2580;
}

/* The borders on both sides change color, with a handle in the middle. */
static void light(Grid *g, const Shown *d, int pane, PaletteIndex color)
{
    const SplitRow *r = &d->row;
    const int end = end_of(r, pane);
    const int middle = (d->first + d->last) / 2;
    const int reach = r->upright ? 1 : 2;
    const int handle = r->upright || r->gap > 0 ? end : end - 1;
    for (int across = end - 1; across <= end + r->gap; across++) {
        for (int along = d->first; along <= d->last; along++) {
            const int x = r->upright ? across : along;
            const int y = r->upright ? along : across;
            Cell *c = grid_at(g, x, y);
            const bool empty = r->gap > 0 && across >= end && across < end + r->gap;
            if (c == NULL || (!empty && !is_line(c))) {
                continue; /* a title stays readable */
            }
            c->style.fg = (uint8_t)color;
            if (across == handle && abs(along - middle) <= reach) {
                c->cp = r->upright ? 0x2551 /* ║ */ : 0x2550 /* ═ */;
            }
        }
    }
}

void split_begin(void)
{
    shown_count = 0;
}

void split_show(Grid *g, const SplitRow *row, int first, int last)
{
    grid_unclip(g);
    if (shown_count == MOST_SHOWN) {
        return;
    }
    Shown *d = &shown[shown_count++];
    *d = (Shown){*row, first, last};
    const int way = row->upright ? UPRIGHT : LEVEL;
    for (int i = 0; i < row->panes - 1; i++) {
        if (same(&held[way], row, i)) {
            light(g, d, i, PAL_SIGNAL);
        } else if (same(&hovered[way], row, i)) {
            light(g, d, i, PAL_AMBER);
        }
    }
}

/* --- the mouse ----------------------------------------------------------------- */

static const Shown *find(const Grip *g)
{
    for (int i = 0; i < shown_count; i++) {
        if (shown[i].row.split == g->split && g->pane < shown[i].row.panes - 1) {
            return &shown[i];
        }
    }
    return NULL;
}

/* The divider of a direction nearest to the pointer; near: only if the
 * pointer is on it, or on the border beside it. */
static Grip nearest(const GridPointer *p, int way, bool near)
{
    Grip best = {0};
    int least = 1 << 20;
    for (int k = 0; k < shown_count; k++) {
        const SplitRow *r = &shown[k].row;
        const int along = r->upright ? p->near_y : p->near_x;
        const int across = r->upright ? p->near_x : p->near_y;
        if (r->upright != (way == UPRIGHT) || along < shown[k].first || along > shown[k].last) {
            continue;
        }
        for (int i = 0; i < r->panes - 1; i++) {
            const int offset = across - end_of(r, i);
            const bool on = offset >= -1 && offset <= r->gap;
            const int far = offset < 0 ? -offset : offset + 1; /* both borders are as near */
            if ((on || !near) && far < least) {
                least = far;
                best = (Grip){r->split, i, offset};
            }
        }
    }
    return best;
}

static void put_back(void)
{
    for (int way = 0; way < WAYS; way++) {
        const Shown *d = held[way].split != NULL ? find(&held[way]) : NULL;
        if (d != NULL) {
            d->row.split->panes = 0;
        }
    }
    split_release();
}

/* The second click on the same divider, soon after the first. */
static bool clicked_again(double now)
{
    bool again = now - clicked_at < TWO_CLICKS;
    for (int way = 0; way < WAYS; way++) {
        again = again && clicked[way].split == held[way].split && clicked[way].pane == held[way].pane;
        clicked[way] = held[way];
    }
    clicked_at = again ? -1.0 : now;
    return again;
}

static void drag(const GridPointer *p)
{
    for (int way = 0; way < WAYS; way++) {
        const Shown *d = held[way].split != NULL ? find(&held[way]) : NULL;
        if (d == NULL) {
            held[way].split = hovered[way].split = NULL; /* the screen changed under the mouse */
        } else {
            move_divider(&d->row, held[way].pane, (way == UPRIGHT ? p->near_x : p->near_y) - held[way].offset);
        }
    }
}

static bool holding(void)
{
    return held[UPRIGHT].split != NULL || held[LEVEL].split != NULL;
}

void split_release(void)
{
    for (int way = 0; way < WAYS; way++) {
        held[way].split = NULL;
        hovered[way].split = NULL;
    }
}

/* What the pointer is over, or takes hold of. */
static void look(const GridPointer *p)
{
    split_release();
    by_right = p->right_pressed && !p->held;
    if (p->x < 0 || (p->held && !p->pressed) || (p->right && !by_right)) {
        return; /* outside, or in the middle of something of the scene's */
    }
    for (int way = 0; way < WAYS; way++) {
        if (by_right) {
            held[way] = nearest(p, way, false);
        } else {
            hovered[way] = nearest(p, way, true);
            held[way] = p->pressed ? hovered[way] : held[way];
        }
    }
}

void split_input(GridPointer *p, double now)
{
    if (holding() && (by_right ? p->right : p->held)) {
        drag(p);
    } else {
        look(p);
    }
    if (!holding()) {
        return;
    }
    if (p->pressed && !by_right && clicked_again(now)) {
        put_back();
    }
    p->x = p->y = -1;
    p->pressed = p->down = false;
    p->wheel = 0;
}

SplitHold split_hold(void)
{
    const Grip *g = holding() ? held : hovered;
    const int sideways = g[UPRIGHT].split != NULL ? SPLIT_SIDEWAYS : SPLIT_NONE;
    const int updown = g[LEVEL].split != NULL ? SPLIT_UPDOWN : SPLIT_NONE;
    return (SplitHold)(sideways | updown);
}
