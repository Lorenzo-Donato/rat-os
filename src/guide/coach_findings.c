/* What the turns of a match show. Each finding has a count, a line or a
 * turn behind it, and none is said without. */
#include <stdio.h>
#include <string.h>

#include "core/i18n.h"
#include "guide/coach_parts.h"
#include "arena/colony.h"

enum {
    SITES_SHOWN = 3,
    WORTH_SAYING = 2,    /* the same mistake from the same line */
    OFTEN_BACK = 3,      /* steps undone */
    LONG_ENOUGH = 20,    /* turns before a rat or a match can be judged */
    BUSY_ENOUGH = 30,    /* out of a hundred turns */
    IDLE_STOCK = 12,     /* bytes: twice a worker */
    IDLE_TURNS = 15,
};

/* The reason behind each kind of mistake, by the id of a Why. */
static const char *why_of(int cause)
{
    switch (cause) {
    case REFUSE_WALL: case REFUSE_EDGE: case REFUSE_BAD_DIR: return "coordenadas";
    case REFUSE_INTO_THING: case REFUSE_NOT_NEST: case REFUSE_NOT_DEPOSIT: case REFUSE_NO_TARGET: return "aolado";
    case REFUSE_CARGO_FULL: case REFUSE_CARGO_EMPTY: case REFUSE_TIRED: case SPARE_EMPTY: return "viagem";
    case REFUSE_POOR: case REFUSE_CROWDED: return "investir";
    case LOST_RACE: case LOST_SWAP: case LOST_QUEUE: case LOST_WORKING: case LOST_RESTING: return "revezar";
    default: return NULL;
    }
}

static void place(const WasteSite *s, char *out, size_t size)
{
    if (s->path[0] == 0) {
        snprintf(out, size, "%s", tr(S_MN_F_OUTSIDE));
    } else {
        snprintf(out, size, tr(S_MN_F_VALUES), s->path, s->line, s->code);
    }
    const size_t used = strlen(out);
    if (s->seen[0] != 0 && used < size) {
        snprintf(out + used, size - used, "  (%s)", s->seen);
    }
}

/* --- what went well ---------------------------------------------------------------- */

static void good_news(const MatchCase *c, FindingList *l)
{
    const Match *m = c->match;
    const Arena *a = &m->arena;
    const ColonyStats *now = &a->colony[SIDE_COLONY].stats;
    const ColonyStats *old = &m->previous.stats;
    const bool won = a->outcome == OUTCOME_WON;
    if (won) {
        char how[240];
        const WasteSum sum = c->waste != NULL ? waste_sum(c->waste, 1, c->waste->last) : (WasteSum){0};
        snprintf(how, sizeof how, tr(S_MN_G_WON_HOW), 100 - waste_percent(sum));
        coach_explain(coach_found(l, FOUND_GOOD, tr(S_MN_G_WON), a->turn), "", how, NULL);
    }
    if (!m->previous.valid || m->previous.turn == 0 || a->outcome == OUTCOME_RUNNING) {
        return; /* half a match does not compare with a whole one */
    }
    const int lost = now->refused + now->blocked;
    const int before = old->refused + old->blocked;
    if (lost < before && (won || a->turn >= m->previous.turn)) { /* a shorter match loses less by itself */
        coach_explain(coach_found(l, FOUND_GOOD, tr(S_MN_G_LESS_WASTE), lost, before), "", tr(S_MN_G_NEXT), NULL);
    }
    if (now->gathered > old->gathered) {
        coach_explain(coach_found(l, FOUND_GOOD, tr(S_MN_G_MORE), now->gathered, old->gathered), "", tr(S_MN_G_NEXT), NULL);
    }
}

/* --- the outcome -------------------------------------------------------------------- */

static void how_it_ended(const Arena *a, FindingList *l)
{
    if (a->goal_kind == GOAL_RIVAL) {
        return; /* the story of the battle says it */
    }
    if (a->outcome == OUTCOME_LOST_TIME) {
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_TIME), a->turn, arena_progress(a), a->goal), tr(S_MN_F_TIME_EFFECT),
                      tr(S_MN_F_TIME_HOW), "viagem");
    } else if (a->outcome != OUTCOME_RUNNING && a->outcome != OUTCOME_WON) {
        coach_explain(coach_found(l, FOUND_FACT, "%s", tr(S_MN_F_EATEN)), tr(S_MN_F_LOST_EFFECT), tr(S_MN_F_LOST_HOW), "direcoes");
    }
}

static void lead_lost(const MatchCase *c, FindingList *l)
{
    const int turn = c->story != NULL ? chronicle_turning(c->story) : 0;
    if (c->match->arena.outcome != OUTCOME_RUNNING && turn > 0) {
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_RIVAL), turn), "", tr(S_MN_F_RIVAL_HOW), NULL);
    }
}

/* --- lost turns ---------------------------------------------------------------------- */

static void broken_program(const MatchCase *c, const WasteRow *rows, int count, FindingList *l)
{
    for (int i = 0; i < count; i++) {
        const WasteSite *s = &c->waste->sites[rows[i].site];
        if (s->cause == SPARE_FAULT) {
            Finding *f = coach_found(l, FOUND_FACT, tr(S_MN_F_FAULT), rows[i].count);
            coach_explain(f, tr(S_MN_F_FAULT_EFFECT), tr(S_MN_F_FAULT_HOW), NULL);
            if (f != NULL) place(s, f->where, sizeof f->where);
        } else if (s->cause == SPARE_STEPS) {
            Finding *f = coach_found(l, FOUND_FACT, tr(S_MN_F_THINK), rows[i].count);
            coach_explain(f, tr(S_MN_F_THINK_EFFECT), tr(S_MN_F_THINK_HOW), "quadratico");
            if (f != NULL) place(s, f->where, sizeof f->where);
        }
    }
}

static void lost_sites(const MatchCase *c, const WasteRow *rows, int count, FindingList *l)
{
    char effect[200];
    const WasteSum sum = waste_sum(c->waste, 1, c->waste->last);
    int shown = 0;
    snprintf(effect, sizeof effect, tr(S_MN_F_SITE_EFFECT), sum.lost, sum.rats);
    for (int i = 0; i < count && shown < SITES_SHOWN; i++) {
        const WasteSite *s = &c->waste->sites[rows[i].site];
        if (!waste_counts(s->cause) || rows[i].count < WORTH_SAYING) {
            continue;
        }
        Finding *f = rows[i].rats > 1
            ? coach_found(l, FOUND_FACT, tr(S_MN_F_SITE), waste_name(s->cause), rows[i].count, rows[i].rats, rows[i].turn)
            : coach_found(l, FOUND_FACT, tr(S_MN_F_SITE_ONE), waste_name(s->cause), rows[i].count, rows[i].turn);
        coach_explain(f, effect, waste_question(s->cause), why_of(s->cause));
        if (f != NULL) place(s, f->where, sizeof f->where);
        shown++;
    }
}

static void steps_back(const MatchCase *c, const WasteRow *rows, int count, FindingList *l)
{
    int back = 0;
    const WasteSite *worst = NULL;
    for (int i = 0; i < count; i++) {
        const WasteSite *s = &c->waste->sites[rows[i].site];
        if (s->cause == SPARE_BACK) {
            back += rows[i].count;
            worst = worst != NULL ? worst : s;
        }
    }
    if (back < OFTEN_BACK) {
        return;
    }
    Finding *f = coach_found(l, FOUND_FACT, tr(S_MN_F_BACK), back);
    coach_explain(f, tr(S_MN_F_BACK_EFFECT), "", NULL);
    if (f != NULL) place(worst, f->where, sizeof f->where);
    coach_explain(coach_found(l, FOUND_GUESS, "%s", tr(S_MN_F_BACK_GUESS)), "", tr(S_MN_F_BACK_HOW), "sesenao");
}

/* Walls hit since the map closed a way. */
static void closed_ways(const MatchCase *c, FindingList *l)
{
    int walls = 0;
    bool closed = false;
    int turn = 0;
    if (c->story == NULL) {
        return;
    }
    for (int i = 0; i < c->waste->note_count; i++) {
        const WasteNote *n = &c->waste->notes[i];
        for (; turn <= n->turn && turn <= c->story->last; turn++) {
            closed = closed || c->story->at[turn].round == ROUND_CAVE_IN;
        }
        walls += closed && c->waste->sites[n->site].cause == REFUSE_WALL;
    }
    if (walls >= WORTH_SAYING) {
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_WALLS), walls), "", "", NULL);
        coach_explain(coach_found(l, FOUND_GUESS, "%s", tr(S_MN_F_WALLS_EFFECT)), "", tr(S_MN_F_WALLS_HOW), "coordenadas");
    }
}

static void lost_turns(const MatchCase *c, FindingList *l)
{
    static WasteRow rows[WASTE_SITES];
    if (c->waste == NULL) {
        return;
    }
    const int count = waste_rows(c->waste, 1, c->waste->last, rows);
    broken_program(c, rows, count, l);
    lost_sites(c, rows, count, l);
    steps_back(c, rows, count, l);
    closed_ways(c, l);
}

/* --- work not done ------------------------------------------------------------------- */

static bool counts_bytes(const Arena *a)
{
    return a->goal_kind == GOAL_STORE || a->goal_kind == GOAL_RIVAL;
}

static void food(const MatchCase *c, FindingList *l)
{
    const Arena *a = &c->match->arena;
    int gathered = 0, delivered = 0;
    if (c->ledger == NULL || !counts_bytes(a) || a->turn < LONG_ENOUGH) {
        return;
    }
    for (int i = 0; i < c->ledger->rat_count; i++) {
        gathered += c->ledger->rats[i].gathered;
        delivered += c->ledger->rats[i].delivered;
    }
    if (gathered == 0) {
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_NO_GATHER), a->turn), tr(S_MN_F_NO_GATHER_EFFECT),
                      tr(S_MN_F_NO_GATHER_HOW), "aolado");
    } else if (delivered == 0) {
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_NO_DROP), gathered, delivered), tr(S_MN_F_NO_DROP_EFFECT),
                      tr(S_MN_F_NO_DROP_HOW), "comparar");
    }
}

/* The rat that did least, if it had time to do more. */
static void idle_rat(const Ledger *ledger, FindingList *l)
{
    const RatTally *worst = NULL;
    for (int i = 0; ledger != NULL && i < ledger->rat_count; i++) {
        const RatTally *r = &ledger->rats[i];
        if (r->turns >= LONG_ENOUGH && ledger_busy(r) < BUSY_ENOUGH && (worst == NULL || ledger_busy(r) < ledger_busy(worst))) {
            worst = r;
        }
    }
    if (worst != NULL) {
        const int idle = worst->did[DID_REST] + worst->did[DID_NOTHING];
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_IDLE_RAT), worst->id, idle, worst->turns), tr(S_MN_F_IDLE_EFFECT),
                      tr(S_MN_F_IDLE_HOW), "revezar");
    }
}

static void idle_stock(const MatchCase *c, FindingList *l)
{
    const Arena *a = &c->match->arena;
    int turns = 0;
    if (c->ledger == NULL || a->goal_kind != GOAL_RIVAL || a->run) {
        return;
    }
    const int room = arena_population_max(a, SIDE_COLONY);
    for (int t = 1; t <= c->ledger->last; t++) {
        turns += c->ledger->at[t].stored >= IDLE_STOCK && c->ledger->at[t].rats < room;
    }
    if (turns >= IDLE_TURNS) {
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_STOCK), turns, IDLE_STOCK), tr(S_MN_F_STOCK_EFFECT),
                      tr(S_MN_F_STOCK_HOW), "investir");
    }
}

static void lost_rats(const Arena *a, FindingList *l)
{
    const ColonyStats *s = &a->colony[SIDE_COLONY].stats;
    if (s->lost > 0 && s->lost > s->beaten) {
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_LOST), s->lost, s->beaten), tr(S_MN_F_LOST_EFFECT),
                      tr(S_MN_F_LOST_HOW), "direcoes");
    }
}

int coach_match_findings(const MatchCase *c, Finding out[COACH_FINDINGS])
{
    FindingList l = {out, 0};
    const Arena *a = &c->match->arena;
    if (a->turn == 0) {
        return 0;
    }
    good_news(c, &l);
    how_it_ended(a, &l);
    lead_lost(c, &l);
    food(c, &l);
    lost_turns(c, &l);
    idle_rat(c->ledger, &l);
    idle_stock(c, &l);
    lost_rats(a, &l);
    return l.count;
}
