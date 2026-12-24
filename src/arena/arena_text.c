#include "arena/run.h"

#include <stdio.h>

#include "core/i18n.h"

static void unit_name(const Arena *a, int id, char *out, size_t size)
{
    const Unit *u = arena_unit_by_id(a, id);
    if (u == NULL) {
        snprintf(out, size, "%s", tr(S_UNIT_COLONY));
        return;
    }
    snprintf(out, size, tr(u->side == SIDE_COLONY ? S_UNIT_RAT : u->side == SIDE_RIVAL ? S_UNIT_RIVAL : S_UNIT_BUG), u->id);
}

const char *kind_name(Kind kind)
{
    static const StrId names[KIND_END] = {
        [KIND_NONE] = S_KIND_NEST, [BUILD_STORE] = S_KIND_STORE, [BUILD_FARM] = S_KIND_FARM,
        [BUILD_TOWER] = S_KIND_TOWER, [BUILD_BARRACKS] = S_KIND_BARRACKS, [BUILD_LAB] = S_KIND_LAB,
        [BUILD_RADAR] = S_KIND_RADAR, [BUILD_FENCE] = S_KIND_FENCE,
        [BUILD_INN] = S_KIND_INN, [BUILD_PIPE] = S_KIND_PIPE, [UNIT_WORKER] = S_KIND_WORKER,
        [UNIT_SCOUT] = S_KIND_SCOUT, [UNIT_SOLDIER] = S_KIND_SOLDIER, [UNIT_ENGINEER] = S_KIND_ENGINEER,
        [UNIT_CARRIER] = S_KIND_CARRIER, [UNIT_MEDIC] = S_KIND_MEDIC,
        [BUILD_CLINIC] = S_KIND_CLINIC, [BUILD_KITCHEN] = S_KIND_KITCHEN, [BUILD_WORKSHOP] = S_KIND_WORKSHOP,
        [BUILD_ARCHIVE] = S_KIND_ARCHIVE, [BUILD_MONUMENT] = S_KIND_MONUMENT,
        [UNIT_SLINGER] = S_KIND_SLINGER, [UNIT_MINER] = S_KIND_MINER,
    };
    return kind >= KIND_NONE && kind < KIND_END ? tr(names[kind]) : "?";
}

char kind_letter(Kind kind)
{
    static const char letters[KIND_END] = {
        [BUILD_STORE] = 'A', [BUILD_FARM] = 'F', [BUILD_TOWER] = 'T', [BUILD_BARRACKS] = 'Q', [BUILD_LAB] = 'L',
        [BUILD_RADAR] = 'R', [BUILD_FENCE] = '#', [BUILD_INN] = 'E', [BUILD_PIPE] = '=', [UNIT_WORKER] = 'r',
        [UNIT_SCOUT] = 'x', [UNIT_SOLDIER] = 's', [UNIT_ENGINEER] = 'e', [UNIT_CARRIER] = 'c', [UNIT_MEDIC] = 'm',
        [BUILD_CLINIC] = 'C', [BUILD_KITCHEN] = 'K', [BUILD_WORKSHOP] = 'O', [BUILD_ARCHIVE] = 'D', [BUILD_MONUMENT] = 'M',
        [UNIT_SLINGER] = 'a', [UNIT_MINER] = 'p',
    };
    return kind > KIND_NONE && kind < KIND_END && letters[kind] != 0 ? letters[kind] : '?';
}

const char *class_trait(Kind kind)
{
    switch (kind) {
    case UNIT_WORKER: return tr(S_TRAIT_WORKER);
    case UNIT_SCOUT: return tr(S_TRAIT_SCOUT);
    case UNIT_SOLDIER: return tr(S_TRAIT_SOLDIER);
    case UNIT_ENGINEER: return tr(S_TRAIT_ENGINEER);
    case UNIT_CARRIER: return tr(S_TRAIT_CARRIER);
    case UNIT_MEDIC: return tr(S_TRAIT_MEDIC);
    case UNIT_SLINGER: return tr(S_TRAIT_SLINGER);
    case UNIT_MINER: return tr(S_TRAIT_MINER);
    default: return "";
    }
}

const char *tech_name(Tech t)
{
    static const StrId names[TECH_COUNT] = {S_TECH_MAP, S_TECH_CHEEKS, S_TECH_TEETH, S_TECH_CLOCK};
    return t >= 0 && t < TECH_COUNT ? tr(names[t]) : "?";
}

const char *round_name(RoundKind k)
{
    static const StrId names[ROUND_KINDS] = {S_RO_CALM, S_RO_CAVE_IN, S_RO_OPENING, S_RO_FEAST, S_RO_DROUGHT,
                                             S_RO_BLACKOUT, S_RO_JAMMING, S_RO_COLD, S_RO_SWARM, S_RO_SALE};
    return k >= ROUND_CALM && k < ROUND_KINDS ? tr(names[k]) : "?";
}

const char *round_advice(RoundKind k)
{
    static const StrId advice[ROUND_KINDS] = {S_RA_CALM, S_RA_CAVE_IN, S_RA_OPENING, S_RA_FEAST, S_RA_DROUGHT,
                                              S_RA_BLACKOUT, S_RA_JAMMING, S_RA_COLD, S_RA_SWARM, S_RA_SALE};
    return k >= ROUND_CALM && k < ROUND_KINDS ? tr(advice[k]) : "";
}

const char *spell_name(Spell s)
{
    static const StrId names[SPELL_COUNT] = {S_SP_NONE, S_SP_FLOW, S_SP_RUSH, S_SP_SHIELD, S_SP_SWEEP, S_SP_FORK};
    return s >= SPELL_NONE && s < SPELL_COUNT ? tr(names[s]) : "?";
}

/* Refusals that need no place or number. */
static const char *plain_refusal(ArenaRefusal why)
{
    switch (why) {
    case REFUSE_CLASS: return tr(S_REF_CLASS);
    case REFUSE_NO_WORKS: return tr(S_REF_NO_WORKS);
    case REFUSE_POOR: return tr(S_REF_POOR);
    case REFUSE_MAX_LEVEL: return tr(S_REF_MAX_LEVEL);
    case REFUSE_NEEDS_BARRACKS: return tr(S_REF_NEEDS_BARRACKS);
    case REFUSE_NEEDS_LAB: return tr(S_REF_NEEDS_LAB);
    case REFUSE_CROWDED: return tr(S_REF_CROWDED);
    case REFUSE_NO_ROOM: return tr(S_REF_NO_ROOM);
    case REFUSE_KNOWN: return tr(S_REF_KNOWN);
    case REFUSE_STUNNED: return tr(S_REF_STUNNED);
    case REFUSE_BAD_KIND: return tr(S_REF_BAD_KIND);
    case REFUSE_SPELL: return tr(S_REF_SPELL);
    case REFUSE_NO_PATTERN: return tr(S_REF_NO_PATTERN);
    case REFUSE_NO_CHARGE: return tr(S_REF_NO_CHARGE);
    case REFUSE_NO_SCHOOL: return tr(S_REF_NO_SCHOOL);
    case REFUSE_MIXED: return tr(S_REF_MIXED);
    case REFUSE_TIRED: return tr(S_REF_TIRED);
    case REFUSE_NEEDS_WORKSHOP: return tr(S_REF_NEEDS_WORKSHOP);
    case REFUSE_BUSY: return tr(S_REF_BUSY);
    case REFUSE_NO_ITEM: return tr(S_REF_NO_ITEM);
    case REFUSE_LATE: return tr(S_REF_LATE);
    case REFUSE_ONLY_ONE: return tr(S_REF_ONLY_ONE);
    case REFUSE_NOT_YOURS: return tr(S_REF_NOT_YOURS);
    case REFUSE_LOCKED: return tr(S_REF_LOCKED);
    case REFUSE_NO_MARK: return tr(S_REF_NO_MARK);
    case REFUSE_BARE: return tr(S_REF_BARE);
    case REFUSE_NOBODY_THERE: return tr(S_REF_NOBODY_THERE);
    case REFUSE_NO_TRAP: return tr(S_REF_NO_TRAP);
    case REFUSE_INTERRUPTED: return tr(S_REF_INTERRUPTED);
    case REFUSE_WOOD: return tr(S_REF_WOOD);
    case REFUSE_STONE: return tr(S_REF_STONE);
    case REFUSE_NEEDS_FULL: return tr(S_REF_NEEDS_FULL);
    case REFUSE_REINFORCED: return tr(S_REF_REINFORCED);
    case REFUSE_TRAPS_MAX: return tr(S_REF_TRAPS_MAX);
    default: return "?";
    }
}

void arena_refusal_text(const Arena *a, const ArenaEvent *ev, char *out, size_t size)
{
    const Unit *u = arena_unit_by_id(a, ev->unit);
    int cargo = u != NULL ? u->cargo : 0;
    int cargo_max = u != NULL ? u->cargo_max : 0;
    switch ((ArenaRefusal)ev->value) {
    case REFUSE_BAD_DIR:
        if (ev->other == -1) snprintf(out, size, "%s", tr(S_AR_NO_DIR));
        else snprintf(out, size, tr(S_REF_BAD_DIR), ev->other);
        break;
    case REFUSE_WALL: snprintf(out, size, tr(S_REF_WALL), ev->x, ev->y); break;
    case REFUSE_EDGE: snprintf(out, size, tr(S_REF_EDGE), ev->x, ev->y); break;
    case REFUSE_NOT_DEPOSIT: snprintf(out, size, tr(S_REF_NOT_DEPOSIT), ev->x, ev->y); break;
    case REFUSE_CARGO_FULL: snprintf(out, size, tr(S_REF_CARGO_FULL), cargo, cargo_max); break;
    case REFUSE_NOT_NEST: snprintf(out, size, tr(S_REF_NOT_NEST), ev->x, ev->y); break;
    case REFUSE_CARGO_EMPTY: snprintf(out, size, "%s", tr(S_REF_CARGO_EMPTY)); break;
    case REFUSE_NO_TARGET: snprintf(out, size, tr(S_REF_NO_TARGET), ev->x, ev->y); break;
    case REFUSE_FRIENDLY: snprintf(out, size, "%s", tr(S_REF_FRIENDLY)); break;
    case REFUSE_INTO_THING: snprintf(out, size, tr(S_REF_INTO_THING), ev->x, ev->y); break;
    case REFUSE_OCCUPIED: snprintf(out, size, tr(S_REF_OCCUPIED), ev->x, ev->y); break;
    case REFUSE_NO_WALL: snprintf(out, size, tr(S_REF_NO_WALL), ev->x, ev->y); break;
    case REFUSE_NOTHING_BROKEN: snprintf(out, size, tr(S_REF_NOTHING_BROKEN), ev->x, ev->y); break;
    default: snprintf(out, size, "%s", plain_refusal((ArenaRefusal)ev->value)); break;
    }
}

/* What an order asked for: they share one numbering. */
static const char *order_name(int what)
{
    return what < ORDER_TECH    ? kind_name((Kind)what)
           : what < ORDER_SPELL ? tech_name((Tech)(what - ORDER_TECH))
           : what < ORDER_ITEM  ? spell_name((Spell)(what - ORDER_SPELL))
           : what < ORDER_VOCATION ? item_name((Item)(what - ORDER_ITEM))
                                   : vocation_name((Vocation)(what - ORDER_VOCATION));
}

/* "lamp *2": an item and, if it is a fine one, how fine. */
void item_label(Item item, int quality, char *out, size_t size)
{
    if (quality > 0) {
        snprintf(out, size, "%s *%d", item_name(item), quality);
    } else {
        snprintf(out, size, "%s", item_name(item));
    }
}

/* What lies about the map. */
static bool find_event_text(const ArenaEvent *ev, const char *who, char *out, size_t size)
{
    char item[48];
    item_label((Item)ev->other, ev->value, item, sizeof item);
    switch (ev->kind) {
    case EV_FIND: snprintf(out, size, tr(S_EV_FIND), ev->x, ev->y, item); break;
    case EV_FELL: snprintf(out, size, tr(S_EV_FELL), ev->x, ev->y, item); break;
    case EV_TOOK: snprintf(out, size, tr(S_EV_TOOK), who, item); break;
    case EV_HANDED: snprintf(out, size, tr(S_EV_HANDED), who, item); break;
    default: return false;
    }
    return true;
}

/* What lies hidden. */
static bool trap_event_text(const ArenaEvent *ev, const char *who, char *out, size_t size)
{
    const char *trap = trap_name((TrapKind)ev->other);
    switch (ev->kind) {
    case EV_TRAP_SEEN: snprintf(out, size, tr(S_EV_TRAP_SEEN), ev->x, ev->y, trap); break;
    case EV_SPRUNG:
        if (ev->other == TRAP_THIEF && ev->value > 0) {
            snprintf(out, size, tr(S_EV_SPRUNG_TOOK), who, trap, ev->value);
        } else {
            snprintf(out, size, tr(S_EV_SPRUNG), who, trap);
        }
        break;
    case EV_DISARMED: snprintf(out, size, tr(ev->value ? S_EV_DISARM_SLIP : S_EV_DISARMED), who, trap); break;
    case EV_TRAP_SET: snprintf(out, size, tr(S_EV_TRAP_SET), who, trap); break;
    default: return false;
    }
    return true;
}

/* Materials and what is made of them. */
static bool craft_event_text(const ArenaEvent *ev, const char *who, char *out, size_t size)
{
    const char *side = tr(ev->side == SIDE_RIVAL ? S_UNIT_FOES : S_UNIT_COLONY);
    const char *item = item_name((Item)ev->other);
    switch (ev->kind) {
    case EV_QUARRIED: snprintf(out, size, tr(S_EV_QUARRIED), who, ev->value); break;
    case EV_SALVAGED: snprintf(out, size, tr(S_EV_SALVAGED), who, kind_name((Kind)ev->other)); break;
    case EV_LOOT: snprintf(out, size, tr(S_EV_LOOT), side, ev->value); break;
    case EV_CRAFT_STARTED: snprintf(out, size, tr(S_EV_CRAFT_STARTED), side, item); break;
    case EV_CRAFTED: snprintf(out, size, tr(ev->value > 0 ? S_EV_CRAFTED_FINE : S_EV_CRAFTED), side, item, ev->value); break;
    case EV_EQUIPPED: snprintf(out, size, tr(S_EV_EQUIPPED), who, item); break;
    case EV_ADOPTED: snprintf(out, size, tr(S_EV_ADOPTED), side, vocation_name((Vocation)ev->value)); break;
    case EV_MONUMENT: snprintf(out, size, tr(S_EV_MONUMENT), side, ev->value); break;
    case EV_FED: snprintf(out, size, tr(S_EV_FED), who); break;
    default: return false;
    }
    return true;
}

/* The task of a run. */
static bool task_event_text(const ArenaEvent *ev, const char *who, char *out, size_t size)
{
    static const StrId slips[SLIP_COUNT] = {S_SLIP_WANT, S_SLIP_FIRST, S_SLIP_TURN, S_SLIP_ALONE, S_SLIP_GOODS, S_SLIP_SUM, S_SLIP_MODULE};
    if (ev->kind == EV_SLIP && ev->value == SLIP_MODULE) { /* the colony's, not a rat's */
        snprintf(out, size, "%s", tr(S_SLIP_MODULE));
        return true;
    }
    switch (ev->kind) {
    case EV_PROOF: snprintf(out, size, tr(S_EV_PROOF), ev->value); break;
    case EV_MARK: snprintf(out, size, tr(S_EV_MARK), who, ev->value); break;
    case EV_SLIP: snprintf(out, size, tr(S_EV_SLIP), who, ev->other, tr(slips[ev->value % SLIP_COUNT])); break;
    case EV_SOLVED: snprintf(out, size, tr(S_EV_SOLVED), tr(ev->side == SIDE_RIVAL ? S_UNIT_FOES : S_UNIT_COLONY), ev->value); break;
    case EV_TILE: snprintf(out, size, tr(S_EV_TILE), who); break;
    default: return false;
    }
    return true;
}

/* Rounds and spells. */
static bool round_event_text(const ArenaEvent *ev, const char *who, char *out, size_t size)
{
    const char *side = tr(ev->side == SIDE_RIVAL ? S_UNIT_FOES : S_UNIT_COLONY);
    switch (ev->kind) {
    case EV_SPECIES: snprintf(out, size, tr(S_EV_SPECIES), species_name((Species)ev->other), ev->x, ev->y, ev->value); break;
    case EV_SETTLED: snprintf(out, size, tr(S_EV_SETTLED), ev->x, ev->y); break;
    case EV_MUTATION: snprintf(out, size, tr(S_EV_MUTATION), ev->x, ev->y, ev->value); break;
    case EV_COMPONENT: snprintf(out, size, tr(S_EV_COMPONENT), component_name((Species)ev->other), ev->x, ev->y, ev->value); break;
    case EV_HYBRID: snprintf(out, size, tr(S_EV_HYBRID), component_name((Species)ev->other)); break;
    case EV_SALVAGED_ITEM: snprintf(out, size, tr(S_EV_RECYCLED), item_name((Item)ev->other), ev->value); break;
    case EV_CONTROL: snprintf(out, size, tr(S_EV_CONTROL), way_name((Way)ev->value)); break;
    case EV_DUG: snprintf(out, size, tr(S_EV_DUG), who, ev->x, ev->y); break;
    case EV_HEALED: snprintf(out, size, tr(S_EV_HEALED), who, ev->value); break;
    case EV_ROUND: snprintf(out, size, tr(S_EV_ROUND), round_name((RoundKind)ev->value)); break;
    case EV_CAST: snprintf(out, size, tr(S_EV_CAST), side, spell_name((Spell)ev->value)); break;
    case EV_OVERHEATED: snprintf(out, size, tr(S_EV_OVERHEATED), who); break;
    case EV_TRAINED: snprintf(out, size, tr(S_EV_TRAINED), who, kind_name((Kind)ev->other)); break;
    case EV_STUMBLED: snprintf(out, size, tr(S_EV_STUMBLED), ev->value); break;
    default: return task_event_text(ev, who, out, size) || craft_event_text(ev, who, out, size) || find_event_text(ev, who, out, size) ||
                   trap_event_text(ev, who, out, size);
    }
    return true;
}

/* What a colony did as a whole, or what happened to it. Returns false if
 * the event is of another sort. */
static bool colony_event_text(const ArenaEvent *ev, const char *who, char *out, size_t size)
{
    static const StrId faults[FAULT_EFFECTS] = {S_EV_FAULT_STUN, S_EV_FAULT_CORRUPT, S_EV_FAULT_DAMAGE, S_EV_FAULT_DEBT};
    const char *kind = kind_name((Kind)ev->other);
    switch (ev->kind) {
    case EV_BUILD_STARTED: snprintf(out, size, tr(S_EV_BUILD_STARTED), who, kind, ev->value, ev->x, ev->y); break;
    case EV_BUILT: snprintf(out, size, tr(S_EV_BUILT), who, kind, ev->value, ev->x, ev->y); break;
    case EV_REINFORCED: snprintf(out, size, tr(S_EV_REINFORCED), who, ev->x, ev->y, ev->value); break;
    case EV_REPAIRED: snprintf(out, size, tr(S_EV_REPAIRED), who, ev->value, ev->x, ev->y); break;
    case EV_STRUCK: snprintf(out, size, tr(S_EV_STRUCK), who, ev->x, ev->y, ev->value); break;
    case EV_RUINED: snprintf(out, size, tr(S_EV_RUINED), kind, ev->x, ev->y); break;
    case EV_RECRUITED: snprintf(out, size, tr(S_EV_RECRUITED), who, kind); break;
    case EV_RESEARCHED: snprintf(out, size, tr(S_EV_RESEARCHED), tech_name((Tech)ev->other)); break;
    case EV_ORDER_REFUSED:
        snprintf(out, size, tr(S_EV_ORDER_REFUSED), ev->line,
                 order_name(ev->other), plain_refusal((ArenaRefusal)ev->value));
        break;
    case EV_HUNGRY: snprintf(out, size, tr(S_EV_HUNGRY), ev->value); break;
    case EV_FAULT: snprintf(out, size, tr(faults[ev->other % FAULT_EFFECTS]), who, ev->value); break;
    case EV_CORRUPTED: snprintf(out, size, tr(S_EV_CORRUPTED), ev->x, ev->y); break;
    case EV_CLEANED: snprintf(out, size, tr(S_EV_CLEANED), who, ev->x, ev->y); break;
    default: return round_event_text(ev, who, out, size);
    }
    return true;
}

static void outcome_text(const Arena *a, Outcome outcome, char *out, size_t size)
{
    static const StrId won[] = {
        [GOAL_STORE] = S_EV_WON,         [GOAL_REACH] = S_EV_WON_REACH, [GOAL_DEFEAT] = S_EV_WON_DEFEAT,
        [GOAL_RIVAL] = S_EV_WON_RIVAL,   [GOAL_FORTIFY] = S_EV_DRILL,   [GOAL_GUARD] = S_EV_DRILL,
        [GOAL_SUPPLY] = S_EV_DRILL,      [GOAL_RECOVER] = S_EV_DRILL,
    };
    bool battle = a->goal_kind == GOAL_RIVAL;
    if (battle) {
        StrId id = outcome == OUTCOME_WON ? S_EV_WON_RIVAL : outcome == OUTCOME_DRAW ? S_EV_DRAW : S_EV_LOST_RIVAL;
        int n = snprintf(out, size, tr(id), arena_score(a, SIDE_COLONY), arena_score(a, SIDE_RIVAL));
        if (a->way != WAY_WORTH && n > 0 && (size_t)n < size) {
            snprintf(out + n, size - (size_t)n, " (%s)", way_name(a->way));
        }
    } else if (outcome == OUTCOME_LOST_TIME) {
        snprintf(out, size, tr(S_EV_LOST_TIME), arena_progress(a), a->goal);
    } else {
        snprintf(out, size, "%s", tr(outcome == OUTCOME_WON ? won[a->goal_kind] : S_EV_LOST_COLONY));
    }
}

void arena_event_text(const Arena *a, const ArenaEvent *ev, char *out, size_t size)
{
    char who[32];
    char other[32];
    char why[160];
    unit_name(a, ev->unit, who, sizeof who);
    unit_name(a, ev->other, other, sizeof other);
    const Unit *u = arena_unit_by_id(a, ev->unit);
    switch (ev->kind) {
    case EV_MOVED: snprintf(out, size, tr(S_EV_MOVED), who, ev->x, ev->y); break;
    case EV_INVALID:
        arena_refusal_text(a, ev, why, sizeof why);
        snprintf(out, size, tr(S_EV_INVALID), who, ev->line, why);
        break;
    case EV_COLLISION: snprintf(out, size, tr(S_EV_COLLISION), who, other, ev->x, ev->y); break;
    case EV_BLOCKED: snprintf(out, size, tr(S_EV_BLOCKED), who, other, ev->x, ev->y); break;
    case EV_SWAP: snprintf(out, size, tr(S_EV_SWAP), who, other); break;
    case EV_GATHERED: snprintf(out, size, tr(S_EV_GATHERED), who, material_name((Matter)ev->other), ev->x, ev->y, ev->value); break;
    case EV_CONTESTED: snprintf(out, size, tr(S_EV_CONTESTED), who, ev->x, ev->y); break;
    case EV_DEPLETED: snprintf(out, size, tr(S_EV_DEPLETED), ev->x, ev->y); break;
    case EV_INVENTORY_FULL: snprintf(out, size, tr(S_EV_FULL), who, ev->value, u != NULL ? u->cargo_max : 0); break;
    case EV_DELIVERED: snprintf(out, size, tr(S_EV_DELIVERED), who, ev->value, material_name((Matter)ev->other)); break;
    case EV_BITE: snprintf(out, size, tr(S_EV_BITE), who, other, ev->value); break;
    case EV_DIED: snprintf(out, size, tr(S_EV_DIED), who, ev->x, ev->y); break;
    case EV_EATEN: snprintf(out, size, tr(S_EV_EATEN), who, ev->value); break;
    case EV_SPAWNED: snprintf(out, size, tr(S_EV_SPAWNED), ev->x, ev->y); break;
    case EV_ENEMY_SEEN: snprintf(out, size, tr(S_EV_SEEN), other, ev->x, ev->y); break;
    case EV_SCRIPT_ERROR: snprintf(out, size, tr(S_EV_SCRIPT), who, ev->line); break;
    case EV_GAVE: snprintf(out, size, tr(S_EV_GAVE), who, ev->value, other); break;
    case EV_SHOT: snprintf(out, size, tr(S_EV_SHOT), other, ev->value); break;
    case EV_OUTCOME: outcome_text(a, (Outcome)ev->value, out, size); break;
    default:
        if (!colony_event_text(ev, who, out, size)) {
            snprintf(out, size, "?");
        }
        break;
    }
}
