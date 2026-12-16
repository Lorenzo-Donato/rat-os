#include "arena/rules.h"

#include <string.h>

/* Contracts: one problem for each round, the same for both colonies. A
 * list of numbers and a question that a fitting data structure answers
 * in few steps. Only the answer and the steps are judged, never how it
 * was written: a shortcut that works is worth the same. */

enum { FINE = 2, CHARGE_PAY = 2 };

static uint32_t mix(uint32_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 17;
    *x ^= *x << 5;
    return *x;
}

static int below(uint32_t *rng, int n)
{
    return (int)(mix(rng) % (uint32_t)n);
}

/* k opens a valve of size k and -k closes one. The last opened must be
 * the first closed. Answer: where the first wrong one is, -1 if none is. */
static void make_valves(Contract *c, uint32_t *rng)
{
    int32_t open[CONTRACT_ITEMS];
    int depth = 0;
    for (int i = 0; i < c->count; i++) {
        int left = c->count - i;
        bool close = depth > 0 && (depth >= left || below(rng, 2) == 0);
        if (close) {
            c->item[i] = -open[--depth];
        } else {
            open[depth] = 1 + below(rng, 3);
            c->item[i] = open[depth++];
        }
    }
    c->answer = -1;
    if (below(rng, 4) != 0) { /* most have one wrong */
        int at = c->count / 3 + below(rng, c->count / 2);
        while (c->item[at] > 0) {
            at++; /* the last one always closes */
        }
        c->item[at] = -(-c->item[at] % 3 + 1);
        c->answer = at;
    }
}

/* Each wants so many bytes. One is served at a time, one byte, and goes
 * to the end of the line if it wants more. Answer: who leaves last. */
static void make_counter(Contract *c, uint32_t *rng)
{
    int last = 0;
    for (int i = 0; i < c->count; i++) {
        c->item[i] = 1 + below(rng, 6);
        last = c->item[i] >= c->item[last] ? i : last;
    }
    c->answer = last;
}

/* Every label is different but one. Answer: that label. */
static void make_labels(Contract *c, uint32_t *rng)
{
    for (int i = 0; i < c->count; i++) {
        bool again;
        do {
            c->item[i] = 1000 + below(rng, 99000);
            again = false;
            for (int k = 0; k < i; k++) {
                again = again || c->item[k] == c->item[i];
            }
        } while (again);
    }
    int from = below(rng, c->count / 2);
    int to = c->count / 2 + below(rng, c->count / 2);
    c->item[to] = c->item[from];
    c->answer = c->item[from];
}

/* Pipe i empties into pipe item[i], and -1 is the nest. Water comes in at
 * pipe 0. Answer: how many pipes it goes through, or -1 if it runs in a
 * circle and never gets there. */
static void make_pipeline(Contract *c, uint32_t *rng)
{
    int order[CONTRACT_ITEMS];
    for (int i = 0; i < c->count; i++) {
        order[i] = i;
        c->item[i] = below(rng, c->count); /* the ones left out lead anywhere */
    }
    for (int i = c->count - 1; i > 1; i--) { /* pipe 0 stays first */
        int k = 1 + below(rng, i);
        int t = order[i];
        order[i] = order[k];
        order[k] = t;
    }
    int length = c->count / 2 + below(rng, c->count / 2);
    for (int i = 0; i < length; i++) {
        c->item[order[i]] = i + 1 < length ? order[i + 1] : -1;
    }
    c->answer = length;
    if (below(rng, 3) == 0) {
        c->item[order[length - 1]] = order[below(rng, length)];
        c->answer = -1;
    }
}

/* Tunnel i comes out of tunnel item[i], always an earlier one; the first
 * comes out of the nest, -1. Answer: how many levels there are. */
static void make_tunnels(Contract *c, uint32_t *rng)
{
    int depth[CONTRACT_ITEMS];
    c->item[0] = -1;
    depth[0] = 1;
    c->answer = 1;
    for (int i = 1; i < c->count; i++) {
        int back = 1 + below(rng, i < 4 ? i : 4); /* near ones: deep trees */
        c->item[i] = i - back;
        depth[i] = depth[i - back] + 1;
        c->answer = depth[i] > c->answer ? depth[i] : c->answer;
    }
}

/* Answer: the key-th largest, counting repeated ones. */
static void make_triage(Contract *c, uint32_t *rng)
{
    for (int i = 0; i < c->count; i++) {
        c->item[i] = 1 + below(rng, 99);
    }
    c->key = 3 + below(rng, 6);
    for (int i = 0; i < c->count; i++) {
        int above = 0;
        int same = 0;
        for (int k = 0; k < c->count; k++) {
            above += c->item[k] > c->item[i];
            same += c->item[k] == c->item[i];
        }
        if (above < c->key && above + same >= c->key) {
            c->answer = c->item[i];
        }
    }
}

void contract_make(uint32_t seed, int round, Contract *out)
{
    static void (*const make[CONTRACT_KINDS])(Contract *, uint32_t *) = {
        NULL, make_valves, make_counter, make_labels, make_pipeline, make_tunnels, make_triage,
    };
    /* measured: above what the fitting structure takes, below what going
     * over the list again and again does */
    static const int par[CONTRACT_KINDS] = {0, 220, 860, 480, 320, 270, 560};
    uint32_t rng = (seed ^ 0xA5F1523Du) * 2654435761u + (uint32_t)round * 40503u;
    rng = rng != 0 ? rng : 1u;
    for (int i = 0; i < 8; i++) {
        mix(&rng);
    }
    memset(out, 0, sizeof *out);
    /* every six rounds, each kind once, starting anywhere */
    out->kind = (ContractKind)(1 + (seed % 6u + (uint32_t)round * 5u) % (CONTRACT_KINDS - 1));
    out->count = 24 + 2 * below(&rng, 5);
    out->par = par[out->kind];
    make[out->kind](out, &rng);
}

int contract_pay(const Arena *a, bool fast)
{
    return (a->w <= 12 ? 3 : a->w <= 32 ? 8 : 14) * (fast ? 2 : 1);
}

static void settle(Arena *a, Side side, const ColonyOrder *o, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    const bool right = o->answer == a->contract.answer;
    const bool fast = right && o->answer_steps <= a->contract.par;
    const int pay = right ? contract_pay(a, fast) : 0;
    c->answered = true;
    if (right) {
        c->stored += pay;
        c->stats.answers++;
        c->stats.fast += fast;
        charge_add(a, side, fast ? 2 * CHARGE_PAY : CHARGE_PAY);
        repertoire_add(a, side, REPERTOIRE_CONTRACT + (int)a->contract.kind);
    } else {
        c->stored -= c->stored < FINE ? c->stored : FINE;
    }
    arena_emit(log, (ArenaEvent){.kind = EV_CONTRACT, .unit = -1, .other = fast, .x = c->nest_x, .y = c->nest_y,
                                 .value = pay, .line = o->line, .side = side});
}

void contracts_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log)
{
    for (int c = 0; c < COLONIES; c++) {
        if (orders[c].answered && a->contract.kind != CONTRACT_NONE && !a->colony[c].answered) {
            settle(a, (Side)c, &orders[c], log);
        }
    }
}
