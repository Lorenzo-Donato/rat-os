#include "arena/feedback.h"

#include <stdio.h>

#include "arena/reactions.h"
#include "core/i18n.h"

/* Shared by the monitor, live messages, camera and post-match review. */
static const FeedbackRule rules[] = {
    [EV_MOVED] = {ABOUT_ALL, TONE_DIM, 0, 0},
    [EV_INVALID] = {ABOUT_TROUBLE, TONE_FAULT, 3, 0},
    [EV_COLLISION] = {ABOUT_TROUBLE, TONE_TEXT, 0, 0},
    [EV_BLOCKED] = {ABOUT_TROUBLE, TONE_TEXT, 0, 0},
    [EV_SWAP] = {ABOUT_TROUBLE, TONE_TEXT, 0, 0},
    [EV_GATHERED] = {ABOUT_HAUL, TONE_TEXT, 0, 0},
    [EV_CONTESTED] = {ABOUT_TROUBLE, TONE_TEXT, 0, 0},
    [EV_DEPLETED] = {ABOUT_HAUL, TONE_TEXT, 0, 0},
    [EV_INVENTORY_FULL] = {ABOUT_HAUL, TONE_TEXT, 0, 0},
    [EV_DELIVERED] = {ABOUT_HAUL, TONE_WARM, 0, 0},
    [EV_BITE] = {ABOUT_FIGHT, TONE_FAULT, 4, 4},
    [EV_DIED] = {ABOUT_FIGHT, TONE_FAULT, 8, 6},
    [EV_EATEN] = {ABOUT_FIGHT, TONE_TEXT, 0, 0},
    [EV_SPAWNED] = {ABOUT_FIGHT, TONE_TEXT, 0, 0},
    [EV_ENEMY_SEEN] = {ABOUT_FIGHT, TONE_TEXT, 2, 0},
    [EV_SCRIPT_ERROR] = {ABOUT_TROUBLE, TONE_FAULT, 6, 0},
    [EV_OUTCOME] = {ABOUT_ROUND, TONE_WARM, 0, 0},
    [EV_GAVE] = {ABOUT_HAUL, TONE_TEXT, 0, 0},
    [EV_BUILD_STARTED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_BUILT] = {ABOUT_WORK, TONE_WARM, 5, 0},
    [EV_REPAIRED] = {ABOUT_WORK, TONE_WARM, 4, 0},
    [EV_STRUCK] = {ABOUT_FIGHT, TONE_TEXT, 5, 5},
    [EV_SHOT] = {ABOUT_FIGHT, TONE_TEXT, 4, 4},
    [EV_RUINED] = {ABOUT_FIGHT, TONE_FAULT, 9, 9},
    [EV_RECRUITED] = {ABOUT_WORK, TONE_TEXT, 4, 0},
    [EV_RESEARCHED] = {ABOUT_WORK, TONE_TEXT, 5, 0},
    [EV_ORDER_REFUSED] = {ABOUT_TROUBLE, TONE_FAULT, 6, 0},
    [EV_HUNGRY] = {ABOUT_TROUBLE, TONE_FAULT, 7, 0},
    [EV_FAULT] = {ABOUT_TROUBLE, TONE_FAULT, 6, 0},
    [EV_CORRUPTED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_CLEANED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_DUG] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_HEALED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_ROUND] = {ABOUT_ROUND, TONE_WARM, 7, 7},
    [EV_CAST] = {ABOUT_ROUND, TONE_WARM, 6, 6},
    [EV_STUMBLED] = {ABOUT_ROUND, TONE_TEXT, 0, 0},
    [EV_OVERHEATED] = {ABOUT_TROUBLE, TONE_FAULT, 4, 0},
    [EV_TRAINED] = {ABOUT_WORK, TONE_WARM, 0, 0},
    [EV_QUARRIED] = {ABOUT_HAUL, TONE_TEXT, 0, 0},
    [EV_SALVAGED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_LOOT] = {ABOUT_FIGHT, TONE_TEXT, 0, 0},
    [EV_CRAFT_STARTED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_CRAFTED] = {ABOUT_WORK, TONE_WARM, 0, 0},
    [EV_EQUIPPED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_ADOPTED] = {ABOUT_WORK, TONE_WARM, 0, 0},
    [EV_MONUMENT] = {ABOUT_WORK, TONE_WARM, 8, 8},
    [EV_FED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_MARK] = {ABOUT_ROUND, TONE_WARM, 0, 0},
    [EV_SLIP] = {ABOUT_ROUND, TONE_FAULT, 0, 0},
    [EV_SOLVED] = {ABOUT_ROUND, TONE_WARM, 0, 0},
    [EV_PROOF] = {ABOUT_ROUND, TONE_WARM, 0, 0},
    [EV_TILE] = {ABOUT_ROUND, TONE_FAULT, 0, 0},
    [EV_FIND] = {ABOUT_WORK, TONE_WARM, 0, 0},
    [EV_TOOK] = {ABOUT_WORK, TONE_WARM, 3, 0},
    [EV_HANDED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_FELL] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_TRAP_SEEN] = {ABOUT_ROUND, TONE_WARM, 0, 0},
    [EV_SPRUNG] = {ABOUT_ROUND, TONE_FAULT, 5, 0},
    [EV_DISARMED] = {ABOUT_WORK, TONE_WARM, 0, 0},
    [EV_SPECIES] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_MUTATION] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_COMPONENT] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_HYBRID] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_SALVAGED_ITEM] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_CONTROL] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_SETTLED] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_TRAP_SET] = {ABOUT_WORK, TONE_TEXT, 0, 0},
    [EV_REINFORCED] = {ABOUT_WORK, TONE_WARM, 4, 0},
};

void feedback_result(const Arena *a, char *out, size_t size)
{
    StrId label = a->outcome == OUTCOME_WON ? S_RP_WIN : a->outcome == OUTCOME_DRAW ? S_RP_DRAW : S_RP_LOSS;
    snprintf(out, size, tr(S_RP_RESULT), tr(label), arena_score(a, SIDE_COLONY), arena_score(a, SIDE_RIVAL),
             way_name(a->way), a->turn);
}

FeedbackRule feedback_rule(EventKind kind)
{
    if ((unsigned)kind >= sizeof rules / sizeof rules[0]) {
        return (FeedbackRule){ABOUT_WORK, TONE_TEXT, 0, 0};
    }
    return rules[kind];
}

/* The operator reads what the colony could know: a bug's doings show
 * only where a rat sees them. Bites on rats and bytes eaten from the
 * nest are always felt. */
bool feedback_visible(const Arena *a, const ArenaEvent *ev)
{
    if (ev->side == SIDE_COLONY) {
        return true;
    }
    const Unit *hit = arena_unit_by_id(a, ev->other);
    switch (ev->kind) {
    case EV_BITE:
    case EV_SHOT:
        return (hit != NULL && hit->side == SIDE_COLONY) || a->goal_kind != GOAL_RIVAL;
    case EV_DIED:
    case EV_EATEN:
    case EV_DEPLETED:
        if (a->goal_kind != GOAL_RIVAL) {
            return true;
        }
        break;
    case EV_OUTCOME:
    case EV_ROUND:
    case EV_CAST: /* a spell is seen by everyone: that is how it can be answered */
    case EV_STUMBLED:
    case EV_SOLVED:
        return true;
    case EV_ENEMY_SEEN: /* the rival's scouts keep it to themselves */
    case EV_FIND:
    case EV_SPECIES:
    case EV_COMPONENT:
    case EV_SALVAGED_ITEM:
    case EV_HYBRID:
    case EV_CONTROL:
    case EV_TRAP_SEEN:
    case EV_TRAP_SET: /* a trap is hidden from whoever did not see it */
    case EV_INVALID:
    case EV_ORDER_REFUSED:
    case EV_SCRIPT_ERROR:
    case EV_FAULT:
    case EV_HUNGRY:
    case EV_RESEARCHED:
        return false;
    default:
        break;
    }
    return arena_in_bounds(a, ev->x, ev->y) && a->colony[SIDE_COLONY].visible[ev->y][ev->x];
}

int feedback_priority(const Arena *a, const ArenaEvent *ev)
{
    if ((ev->kind == EV_BITE || ev->kind == EV_SHOT) && notice_of(a, ev, SIDE_COLONY) != CB_UNIT_DAMAGED) {
        return 0;
    }
    FeedbackRule r = feedback_rule(ev->kind);
    return ev->side == SIDE_COLONY ? r.own : r.other;
}

void feedback_record(BattleFeedback *f, const Arena *a, const ArenaEvent *ev)
{
    if (!feedback_visible(a, ev)) return;
    if (ev->side == SIDE_COLONY) {
        f->built += ev->kind == EV_BUILT;
        f->repaired += ev->kind == EV_REPAIRED;
        f->reinforced += ev->kind == EV_REINFORCED;
        f->ruined += ev->kind == EV_RUINED && ev->other != KIND_NONE;
    }
    /* Latest event wins ties. Store the event, never translated text. */
    int priority = feedback_priority(a, ev);
    if (priority > 0 && priority >= f->priority) {
        f->priority = priority;
        f->turn = a->turn;
        f->highlight = *ev;
    }
}
