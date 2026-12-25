#include "scenes/arena/report.h"

#include <stdio.h>

#include "battle/battles.h"
#include "core/i18n.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/ui.h"
#include "scenes/arena/waste_view.h"
#include "story/story.h"
#include "term/split.h"

typedef struct {
    StrId name;
    int value[3];       /* the player, the rival, the player's match before */
    int better;         /* 1: more is better; -1: less is; 0: just a fact */
} Row;

static Row row_of(StrId name, int mine, int theirs, int before, int better)
{
    return (Row){name, {mine, theirs, before}, better};
}

static int materials(const ColonyStats *s)
{
    return s->hauled[MAT_WOOD] + s->hauled[MAT_STONE] + s->hauled[MAT_SCRAP];
}

static int fill(const Match *m, Row rows[])
{
    const Arena *a = &m->arena;
    const ColonyStats *me = &a->colony[SIDE_COLONY].stats;
    const ColonyStats *it = &a->colony[SIDE_RIVAL].stats;
    const ColonyStats *old = &m->previous.stats;
    int n = 0;
    rows[n++] = row_of(S_RP_SCORE, arena_score(a, SIDE_COLONY), arena_score(a, SIDE_RIVAL), m->previous.score, 1);
    rows[n++] = row_of(S_RP_GATHERED, me->gathered, it->gathered, old->gathered, 1);
    rows[n++] = row_of(S_RP_HAULED, materials(me), materials(it), materials(old), 1);
    rows[n++] = row_of(S_RP_PRODUCED, me->produced, it->produced, old->produced, 1);
    rows[n++] = row_of(S_RP_SPENT, me->spent, it->spent, old->spent, 0);
    rows[n++] = row_of(S_RP_BEATEN, me->beaten, it->beaten, old->beaten, 1);
    rows[n++] = row_of(S_RP_LOST, me->lost, it->lost, old->lost, -1);
    rows[n++] = row_of(S_RP_WALKED, me->walked, it->walked, old->walked, 0);
    rows[n++] = row_of(S_RP_WASTED, me->refused + me->blocked, it->refused + it->blocked, old->refused + old->blocked, -1);
    rows[n++] = row_of(S_RP_FAULTS, me->faults, it->faults, old->faults, -1);
    rows[n++] = row_of(S_RP_HEAT, me->overheated, it->overheated, old->overheated, -1);
    rows[n++] = row_of(S_RP_FINE, me->fine, it->fine, old->fine, 1);
    rows[n++] = row_of(S_RP_REPERTOIRE, arena_repertoire(me), arena_repertoire(it), arena_repertoire(old), 1);
    rows[n++] = row_of(S_RP_COST, battle_cost(me), battle_cost(it), battle_cost(old), -1);
    return n;
}

/* What to look at first: the widest gap against the rival. */
static StrId advice(const Match *m)
{
    const ColonyStats *me = &m->arena.colony[SIDE_COLONY].stats;
    const ColonyStats *it = &m->arena.colony[SIDE_RIVAL].stats;
    int actions = me->walked + me->refused + me->blocked + 1;
    if (m->arena.outcome == OUTCOME_DRAW) return S_RP_TIP_DRAW;
    if (m->arena.way == WAY_ECONOMY) return m->arena.field.enabled < 4 ? S_RP_OLD_ECONOMY : S_RP_TIP_ECONOMY;
    if (m->arena.way == WAY_TERRITORY) {
        return m->arena.field.enabled < 4 ? S_RP_OLD_TERRITORY : arena_closing(&m->arena) ? S_RP_TIP_CLOSING : S_RP_TIP_TERRITORY;
    }
    if (me->faults > 0) return S_RP_TIP_FAULTS;
    if (m->arena.run && m->arena.outcome != OUTCOME_WON && m->arena.colony[SIDE_COLONY].run.seals < 3) return S_RP_TIP_SEALS;
    if (m->arena.outcome != OUTCOME_WON && m->arena.way == WAY_MONUMENT) return S_RP_TIP_MONUMENT;
    if (m->arena.outcome != OUTCOME_WON && m->arena.way == WAY_KNOWLEDGE) return S_RP_TIP_KNOWLEDGE;
    if (m->arena.outcome != OUTCOME_WON && m->arena.way == WAY_FORCE) {
        return m->arena.colony[SIDE_COLONY].nest_hp <= 0 ? S_RP_TIP_FORCE : S_RP_TIP_UNIT;
    }
    if (me->overheated > 2) return S_RP_TIP_HEAT;
    if (m->arena.colony[SIDE_COLONY].stored >= 24) return S_RP_TIP_IDLE; /* a farm and more */
    if (me->refused * 8 > actions) return S_RP_TIP_REFUSED;
    if (me->blocked * 4 > actions) return S_RP_TIP_BLOCKED;
    if (me->produced * 2 < it->produced) return S_RP_TIP_FARMS;
    if (materials(me) * 2 < materials(it)) return S_RP_TIP_HAULED;
    if (me->lost > it->lost + 2) return S_RP_TIP_LOSSES;
    if (arena_repertoire(me) < arena_repertoire(it)) return S_RP_TIP_REPERTOIRE;
    return S_RP_TIP_COST;
}

static void result_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const BattleFeedback *f = &s->story.at[s->story.last].feedback;
    bool won = a->outcome == OUTCOME_WON, draw = a->outcome == OUTCOME_DRAW;
    Style accent = st[won ? ST_WARM : draw ? ST_TEXT : ST_FAULT];
    char line[256];
    grid_window(g, x, y, w, h, won ? "[+]" : draw ? "[=]" : "[X]", BOX_SINGLE, accent);
    if (w >= 44) { /* beside the title */
        grid_print_n(g, x + w - 36, y, tr(S_RP_REVIEW), 34, st[ST_DIM]);
    }
    grid_clip(g, x, y, w, h);
    feedback_result(a, line, sizeof line);
    grid_print_n(g, x + 2, y + 1, line, w - 4, accent);
    snprintf(line, sizeof line, tr(S_RP_WORKS), f->built, f->repaired, f->reinforced, f->ruined);
    grid_print_n(g, x + 2, y + 2, line, w - 4, st[ST_TEXT]);
    if (f->turn) {
        snprintf(line, sizeof line, tr(S_RP_MOMENT), f->turn);
        grid_print_n(g, x + 2, y + 3, line, 18, st[ST_DIM]);
        arena_event_text(a, &f->highlight, line, sizeof line);
        grid_print_wrapped(g, x + 20, y + 3, w - 22, 2, line, arena_event_style(f->highlight.kind));
    }
}

static void table_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Match *m = &s->match;
    Row rows[16];
    char line[160];
    int count = fill(m, rows);
    snprintf(line, sizeof line, "%s", tr(S_RP_TITLE));
    if (m->arena.field.enabled) {
        const FieldStats *f = &m->arena.field.side[SIDE_COLONY];
        char totals[96];
        snprintf(totals, sizeof totals, tr(S_RP_FIELD), f->damage, f->placed, f->disarmed);
        snprintf(line, sizeof line, "%s · %s", tr(S_RP_TITLE), totals);
    }
    grid_pane(g, x, y, w, h, line, BOX_SINGLE, st[ST_WARM]);
    snprintf(line, sizeof line, "%26s %9s %9s", tr(S_RP_YOU), tr(S_RP_RIVAL), tr(S_RP_BEFORE));
    grid_print_n(g, x + 2, y + 1, line, w - 4, st[ST_DIM]);
    const int under = h - 5 - run_report_draw(s, g, x + 2, y + h - 5, w - 4, 2);
    for (int i = 0; i < count && i < under; i++) {
        const Row *r = &rows[i];
        char value[16];
        int lead = r->value[0] < 0 || r->value[1] < 0 ? 0 : (r->value[0] - r->value[1]) * r->better;
        grid_print_n(g, x + 2, y + 2 + i, tr(r->name), 22, st[ST_TEXT]);
        snprintf(line, sizeof line, "%8s", battle_metric(r->value[0], value));
        grid_print(g, x + 20, y + 2 + i, line, st[lead < 0 ? ST_FAULT : lead > 0 ? ST_WARM : ST_TEXT]);
        snprintf(line, sizeof line, "%9s", battle_metric(r->value[1], value));
        grid_print(g, x + 29, y + 2 + i, line, st[ST_TEXT]);
        snprintf(line, sizeof line, "%9s", battle_metric(r->value[2], value));
        grid_print(g, x + 39, y + 2 + i, m->previous.valid ? line : "        -", st[ST_DIM]);
    }
    Callback unheard = CB_COUNT;
    int times;
    if (session_solo(s) && reactions_worst(&s->told, 1, m->arena.turn, &unheard, &times)) {
        snprintf(line, sizeof line, tr(S_AU_WORST), bot_callback_name(unheard), times);
        grid_print_wrapped(g, x + 2, y + h - 3, w - 4, 2, line, st[ST_WARM]);
        return;
    }
    if (story_active() >= 0) {
        const StoryDrama *dr = story_drama_at(story_active());
        bool won = m->arena.outcome == OUTCOME_WON;
        grid_print_wrapped(g, x + 2, y + h - 3, w - 4, 2,
                           won ? dr->win_next[i18n_lang()] : dr->fail_next[i18n_lang()],
                           st[won ? ST_WARM : ST_FAULT]);
        return;
    }
    const StrId tip = advice(m);
    const bool lost = (tip == S_RP_TIP_REFUSED || tip == S_RP_TIP_BLOCKED) && waste_worst(s, 1, s->waste.last, line, sizeof line);
    grid_print_wrapped(g, x + 2, y + h - 3, w - 4, 2, lost ? line : tr(tip), st[ST_WARM]);
}

void report_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    static Split split;
    const SplitRow lines = split_lines(&split, y, h, 0, 2, (SplitPane[]){{6, 4}, {0, 10}});
    result_draw(s, g, x, y, w, lines.size[0]);
    table_draw(s, g, x, lines.at[1], w, lines.size[1]);
    split_show(g, &lines, x, x + w - 1);
}
