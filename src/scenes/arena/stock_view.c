#include "scenes/arena/stock_view.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "core/i18n.h"
#include "term/utf8.h"

enum { PLANS_COLS = 67 }; /* what the battle panel holds in a line */

uint32_t stock_mark(Matter m)
{
    static const uint32_t marks[MAT_COUNT] = {0x2666 /* ♦ */, 0x2663 /* ♣ */, 0x2593 /* ▓ */, 0x2261 /* ≡ */};
    return m >= MAT_BYTES && m < MAT_COUNT ? marks[m] : '?';
}

void stock_line(const Arena *a, char *out, size_t size)
{
    const Colony *c = &a->colony[SIDE_COLONY];
    snprintf(out, size, tr(S_BT_STATE_1), c->stored, c->goods[MAT_WOOD - 1], c->goods[MAT_STONE - 1], c->goods[MAT_SCRAP - 1],
             arena_score(a, SIDE_COLONY), c->nest_hp > 0 ? c->nest_hp : 0, NEST_HP);
}

/* Adds one more part, after a dot if there is something before it. Parts
 * come from the most urgent on: one that does not fit the panel is left out. */
static void add(char *out, size_t size, const char *fmt, ...)
{
    char part[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(part, sizeof part, fmt, ap);
    va_end(ap);
    const char *dot = out[0] != 0 ? " · " : "";
    if (utf8_length(out) + utf8_length(dot) + utf8_length(part) <= PLANS_COLS) {
        const size_t used = strlen(out);
        snprintf(out + used, size - used, "%s%s", dot, part);
    }
}

bool stock_plans(const Arena *a, char *out, size_t size)
{
    const Colony *c = &a->colony[SIDE_COLONY];
    const int mine = arena_monument_left(a, SIDE_COLONY);
    const int theirs = arena_monument_left(a, SIDE_RIVAL);
    out[0] = 0;
    if (theirs >= 0) {
        add(out, size, tr(S_ST_FOE_MONUMENT), theirs);
    }
    if (mine >= 0) {
        add(out, size, tr(S_ST_MONUMENT), mine);
    }
    if (c->job.item != ITEM_NONE) {
        add(out, size, tr(S_ST_JOB), item_name(c->job.item), pile_name(craft_pile(&c->job)), c->job.work);
    } else if (arena_count(a, SIDE_COLONY, BUILD_WORKSHOP) > 0) {
        add(out, size, "%s", tr(S_ST_IDLE));
    }
    if (c->stats.mastered != 0) {
        add(out, size, tr(S_ST_MASTERED), arena_mastered(a, SIDE_COLONY), MASTERY_FINE);
    }
    if (c->vocation != VOCATION_NONE) {
        add(out, size, tr(S_VT_OF), vocation_name(c->vocation));
    } else if (a->turn <= VOCATION_UNTIL) {
        add(out, size, "%s", vocation_trait(VOCATION_NONE));
    }
    return theirs >= 0;
}

void stock_wears(const Unit *u, char *out, size_t size)
{
    if (u->item != ITEM_NONE) {
        snprintf(out, size, tr(S_ST_WEARS), item_name(u->item), item_effect(u->item, u->quality));
    } else {
        snprintf(out, size, "%s", class_trait(u->kind));
    }
}
