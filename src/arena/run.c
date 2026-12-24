#include "arena/rules.h"

#include <string.h>

/* The rounds of a run: what is drawn when each begins, and the cards a
 * colony chooses from. Everything comes out of luck, a generator of its
 * own, so the same map can be played many times and never be the same
 * run. */

uint32_t run_random(Arena *a)
{
    uint32_t x = a->luck;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    a->luck = x;
    return x >> 8;
}

#define SEED_MIX 2654435761u
#define LUCK_MIX 2246822519u

uint32_t run_same_luck(uint32_t luck, uint32_t seed, uint32_t other)
{
    uint32_t undo = LUCK_MIX; /* its inverse: each step doubles the bits that are right */
    for (int i = 0; i < 5; i++) {
        undo *= 2u - LUCK_MIX * undo;
    }
    return ((seed * SEED_MIX) ^ (luck * LUCK_MIX) ^ (other * SEED_MIX)) * undo;
}

void run_begin(Arena *a, uint32_t luck, bool six_kinds)
{
    uint32_t mix = (a->seed * SEED_MIX) ^ (luck * LUCK_MIX) ^ 0x5bd1e995u;
    a->run = true;
    a->luck = mix != 0 ? mix : 1;
    for (int i = 0; i < 8; i++) {
        run_random(a); /* near numbers begin alike */
    }
    a->deck = run_random(a) | (six_kinds ? 0 : DECK_NINE);
    a->round_every = RUN_LENGTH(a->w);
    a->max_turns = RUN_ROUNDS * a->round_every;
    a->now = a->next = ROUND_CALM;
    task_draw(a);
}

/* The same cards for both, when both have all of them to choose from: one
 * card less for whoever left the last task undone. */
static void deal(Arena *a)
{
    Module deck[MOD_COUNT];
    int n = 0;
    for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) {
        deck[n++] = (Module)m;
    }
    for (int i = n - 1; i > 0; i--) {
        int k = (int)(run_random(a) % (uint32_t)(i + 1));
        Module swap = deck[i];
        deck[i] = deck[k];
        deck[k] = swap;
    }
    for (int c = 0; c < COLONIES; c++) {
        RunSide *r = &a->colony[c].run;
        const int cards = r->solved > 0 ? RUN_CARDS : RUN_CARDS - 1;
        int dealt = 0;
        memset(r->offer, 0, sizeof r->offer);
        for (int i = 0; i < n && dealt < cards; i++) {
            if ((r->modules & MODULE_BIT(deck[i])) == 0) {
                r->offer[dealt++] = (int)deck[i];
            }
        }
    }
}

void run_round(Arena *a)
{
    if (a->turn >= a->max_turns) {
        return; /* the last one just ended */
    }
    if (a->round <= RUN_OFFERS) {
        deal(a);
    }
    for (int c = 0; c < COLONIES; c++) {
        RunSide *r = &a->colony[c].run;
        memset(r->lit, 0, sizeof r->lit);
        r->solved = r->slips = 0;
    }
    task_draw(a);
}

bool run_offered(const Arena *a, Side side)
{
    return a->run && a->outcome == OUTCOME_RUNNING && a->colony[side].run.offer[0] != MOD_NONE;
}

static void unpack(Arena *a, Side side, Module m)
{
    Colony *c = &a->colony[side];
    const Price *kit = module_kit(m);
    c->run.modules |= MODULE_BIT(m);
    c->stored += kit->of[MAT_BYTES];
    for (int g = 0; g < GOODS; g++) {
        c->goods[g] += kit->of[g + 1];
    }
    charge_add(a, side, module_charge(m));
    if (m == MOD_ATLAS) { /* the map it brings is already drawn */
        c->tech[TECH_MAP] = true;
        for (int y = 0; y < a->h; y++) {
            for (int x = 0; x < a->w; x++) {
                if (c->seen[y][x] == TILE_UNKNOWN && a->tile[y][x] != TILE_BUILDING) {
                    c->seen[y][x] = a->tile[y][x];
                }
            }
        }
        const Colony *foe = &a->colony[side_other(side)];
        c->seen[foe->nest_y][foe->nest_x] = TILE_RIVAL_NEST;
    }
}

bool run_pick(Arena *a, Side side, int card)
{
    Colony *c = &a->colony[side];
    RunSide *r = &c->run;
    if (!run_offered(a, side) || card < 1 || card > CARD_BYTES || (card <= RUN_CARDS && r->offer[card - 1] == MOD_NONE)) {
        return false;
    }
    const Module m = card == CARD_BYTES ? MOD_NONE : (Module)r->offer[card - 1];
    memset(r->offer, 0, sizeof r->offer);
    r->took[a->round] = (int)m;
    if (m == MOD_NONE) {
        c->stored += BYTES_INSTEAD;
    } else {
        unpack(a, side, m);
    }
    return true;
}
