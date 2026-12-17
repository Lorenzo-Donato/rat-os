#include "arena/rules.h"

/* What thinking costs, in a battle. Steps of the RatVM are the third
 * thing a colony spends, beside bytes and turns:
 *   - who thought less acts first when two want the same thing;
 *   - a rat that thinks hard turn after turn overheats and loses a turn,
 *     so a search over the map is for now and then, not for always;
 *   - a colony that thinks little saves charge and bytes (spells.c).
 * On the fields of the trail nothing of this applies. */

enum {
    BAND = 50,          /* a smaller difference is a tie */
    COOLS = 15,         /* percent of heat lost in a turn */
    AFTER_REST = 40,    /* heat left once it stopped */
    CLOCK_BONUS = 2,    /* a fast clock: one step in this many more */
};

int arena_steps(const Arena *a, Side side)
{
    int steps = a->w > 24 ? 2 * ARENA_STEPS : ARENA_STEPS;
    return steps + (a->colony[side].tech[TECH_CLOCK] ? steps / CLOCK_BONUS : 0) + (follows(a, side, VOCATION_SCHOLARS) ? steps / 4 : 0);
}

void thinking_begin(Arena *a, const TurnInput *in)
{
    for (int i = 0; i < a->unit_count; i++) {
        a->units[i].thought = a->goal_kind == GOAL_RIVAL ? in->steps[i] : 0;
    }
}

/* The turn's rotation first, so ties take turns; then, without changing
 * the order of equals, whoever thought less. */
void thinking_order(const Arena *a, int *who, int count)
{
    int turned[ARENA_MAX_UNITS];
    for (int k = 0; k < count; k++) {
        turned[k] = who[(a->turn + k) % count];
    }
    for (int k = 0; k < count; k++) {
        int at = k;
        while (at > 0 && a->units[who[at - 1]].thought / BAND > a->units[turned[k]].thought / BAND) {
            who[at] = who[at - 1];
            at--;
        }
        who[at] = turned[k];
    }
}

void thinking_heat(Arena *a, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (!u->alive || !side_is_colony(u->side)) {
            continue;
        }
        u->heat += 100 * u->thought / arena_steps(a, u->side);
        if (u->heat >= HEAT_MAX) {
            u->heat = AFTER_REST;
            u->stunned = 1;
            a->colony[u->side].stats.overheated++;
            arena_emit(log, unit_event(u, EV_OVERHEATED, 0, 0));
        } else {
            const int cools = COOLS + worn(u, ITEM_FAN);
            u->heat = u->heat > cools ? u->heat - cools : 0;
        }
    }
}
