/* What a match still asks for, from its state now. */
#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "arena/round_words.h"
#include "arena/rules.h"
#include "arena/run.h"
#include "arena/run_code.h"
#include "core/i18n.h"
#include "core/text.h"
#include "guide/call_site.h"
#include "guide/coach_parts.h"
#include "guide/ladder.h"
#include "guide/now_fields.h"
#include "guide/trail.h"
#include "story/story.h"

enum {
    WORTH_FIXING = 3, /* the same mistake from the same line */
    URGENT = 6,
    RECENT = 30       /* turns: what was mended must leave the list */
};

static int lost_turns(const Arena *a)
{
    const ColonyStats *s = &a->colony[SIDE_COLONY].stats;
    return s->refused + s->blocked;
}

/* --- the goal --------------------------------------------------------------------- */

static void field_goal(const MatchCase *c, TaskList *l)
{
    const Arena *a = &c->match->arena;
    const int first = l->count;
    const bool won = a->outcome == OUTCOME_WON;
    const int now = arena_progress(a);
    if (c->chapter >= 0) {
        coach_task(l, DUTY_REQUIRED, won, "%s", story_at(c->chapter)->objective[i18n_lang()]);
    } else if (a->goal_kind == GOAL_STORE) {
        coach_task(l, DUTY_REQUIRED, won, tr(S_MN_T_STORE), a->goal, now);
    } else if (a->goal_kind == GOAL_REACH) {
        coach_task(l, DUTY_REQUIRED, won, tr(S_MN_T_REACH), a->max_turns);
    } else if (a->goal_kind == GOAL_DEFEAT) {
        coach_task(l, DUTY_REQUIRED, won, tr(S_MN_T_DEFEAT), a->goal, now);
    } else {
        coach_task(l, DUTY_REQUIRED, won, tr(S_MN_T_STAGES), field_at(c->field)->brief[i18n_lang()], now, a->goal);
    }
    CoachTask *goal = first < l->count ? &l->items[first] : NULL;
    coach_match_seen(c, goal);
    coach_match_unplayed(a, goal);
    coach_reason(goal, S_NW_GOAL_WHY, S_NW_GOAL_CHECK);
    if (goal != NULL && a->goal_kind == GOAL_REACH) {
        snprintf(goal->check, sizeof goal->check, tr(S_NW_REACH_CHECK), a->max_turns);
    } else if (goal != NULL) {
        snprintf(goal->check, sizeof goal->check, tr(S_NW_GOAL_CHECK), a->goal, a->max_turns, a->goal > now ? a->goal - now : 0);
    }
    if (a->goal_kind != GOAL_REACH) {
        coach_task(l, DUTY_REQUIRED, won, tr(S_MN_T_TIME), a->max_turns, a->turn);
    }
}

static void step(const MatchCase *c, TaskList *l, bool done, StrId text, StrId why, StrId check)
{
    const Arena *a = &c->match->arena;
    CoachTask *t = coach_task(l, DUTY_REQUIRED, done || a->outcome == OUTCOME_WON, "%s", tr(text));
    coach_match_seen(c, t);
    coach_match_unplayed(a, t);
    coach_reason(t, why, check);
}

/* The way there in small steps, for whoever is starting. */
static void field_steps(const MatchCase *c, TaskList *l)
{
    const Arena *a = &c->match->arena;
    const ColonyStats *s = &a->colony[SIDE_COLONY].stats;
    if (a->goal_kind == GOAL_DEFEAT) {
        step(c, l, a->defeated > 0 || s->beaten > 0, S_MN_T_BITE, S_NW_BITE_WHY, S_NW_BITE_CHECK);
        return;
    }
    if (a->goal_kind == GOAL_REACH || a->goal_kind == GOAL_STORE) {
        step(c, l, s->walked > 0, S_MN_T_STEP, S_NW_STEP_WHY, S_NW_STEP_CHECK);
    }
    if (a->goal_kind == GOAL_STORE) {
        step(c, l, s->gathered > 0, S_MN_T_GATHER, S_NW_GATHER_WHY, S_NW_GATHER_CHECK);
        step(c, l, a->colony[SIDE_COLONY].stored > 0, S_MN_T_DELIVER, S_NW_DELIVER_WHY, S_NW_DELIVER_CHECK);
    }
}

static void field_extras(const MatchCase *c, TaskList *l)
{
    const Arena *a = &c->match->arena;
    const bool won = a->outcome == OUTCOME_WON;
    const int fast = c->best > 1 ? c->best - 1 : a->max_turns / 2;
    coach_task(l, DUTY_OPTIONAL, won && lost_turns(a) == 0, "%s", tr(S_MN_T_CLEAN));
    if (a->goal_kind == GOAL_STORE || c->best > 1) {
        coach_task(l, DUTY_OPTIONAL, won && a->turn <= fast, tr(S_MN_T_FAST), fast);
    }
    if (a->goal_kind == GOAL_DEFEAT) {
        coach_task(l, DUTY_OPTIONAL, won && a->colony[SIDE_COLONY].stats.lost == 0, "%s", tr(S_MN_T_ALIVE));
    }
    if (c->chapter >= 0 && strcmp(story_at(c->chapter)->id, "cap05") == 0) {
        coach_task(l, DUTY_OPTIONAL, false, "%s", tr(S_MN_T_BFS));
    }
}

/* --- battles ---------------------------------------------------------------------- */

static void battle_goal(const MatchCase *c, TaskList *l)
{
    const Arena *a = &c->match->arena;
    const Colony *home = &a->colony[SIDE_COLONY];
    const bool won = a->outcome == OUTCOME_WON;
    if (c->chapter >= 0) {
        coach_battle_seen(a, coach_task(l, DUTY_REQUIRED, won, "%s", story_at(c->chapter)->objective[i18n_lang()]));
    }
    coach_battle_seen(a, coach_task(l, DUTY_REQUIRED, won, tr(S_MN_T_BATTLE), arena_score(a, SIDE_COLONY), arena_score(a, SIDE_RIVAL)));
    coach_task(l, DUTY_REQUIRED, a->outcome != OUTCOME_RUNNING && home->nest_hp > 0, tr(S_MN_T_NEST),
               home->nest_hp > 0 ? home->nest_hp : 0, NEST_HP);
}

/* A run is won by its points, like any battle: the tasks are worth many. */
static void run_tasks(const MatchCase *c, TaskList *l)
{
    const Arena *a = &c->match->arena;
    const Colony *home = &a->colony[SIDE_COLONY];
    if (!a->run) {
        return;
    }
    if (a->task.kind != TASK_NONE) {
        const int at = l->count;
        char rule[240];
        coach_todo(l, c->task, RUN_TASK_FILE, home->run.solved > 0);
        if (l->count > at) {
            l->items[at].duty = DUTY_ADVISED;
        }
        task_rule(a, rule, sizeof rule);
        coach_task(l, DUTY_ADVISED, home->run.solved > 0, tr(S_MN_T_RUN_TASK), rule);
    }
    coach_task(l, DUTY_ADVISED, home->run.seals > 0, tr(S_MN_T_SEALS), SEAL_WORTH, home->run.seals);
}

/* What the round changed, and what it does to the code. */
static void round_tasks(const MatchCase *c, TaskList *l)
{
    const Arena *a = &c->match->arena;
    char advice[LADDER_TEXT];
    if (a->round_every == 0 || a->outcome != OUTCOME_RUNNING) {
        return;
    }
    ladder_text((Subject){SUBJECT_ROUND, a->now}, HINT_STRATEGY, advice, sizeof advice);
    CoachTask *round = coach_task(l, DUTY_ADVISED, false, tr(S_MN_T_ROUND), round_name(a->now), arena_round_left(a), advice);
    if (round != NULL) {
        coach_battle_score(a, round->seen, sizeof round->seen);
    }
    RoundHit hit;
    if (c->files != NULL && round_hit(c->files, a, &hit)) {
        coach_where(round, hit.path, hit.line, wt_read(c->files, hit.path));
        coach_task(l, DUTY_ADVISED, false, tr(S_MN_T_HIT), hit.path, hit.line, hit.word);
    }
    const int next = arena_forecast(a, SIDE_COLONY);
    if (next >= 0) {
        coach_task(l, DUTY_ADVISED, false, tr(S_MN_T_NEXT_ROUND), round_name((RoundKind)next));
    }
}

static void colony_step(const Arena *a, CoachTask *t, StrId how, StrId why, StrId check)
{
    if (t == NULL) {
        return;
    }
    t->first = true;
    coach_say(t, how, how);
    coach_battle_score(a, t->seen, sizeof t->seen);
    coach_reason(t, why, check);
}

static int works_done(const Arena *a)
{
    int count = 0;
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        count += b->kind != KIND_NONE && b->side == SIDE_COLONY && b->work == 0;
    }
    return count;
}

static void colony_tasks(const MatchCase *c, TaskList *l)
{
    const Arena *a = &c->match->arena;
    const Colony *home = &a->colony[SIDE_COLONY];
    if (a->outcome != OUTCOME_RUNNING) {
        return;
    }
    if (home->debt > 0) {
        colony_step(a, coach_task(l, DUTY_ADVISED, false, "%s", tr(S_MN_T_DEBT)), S_NW_DEBT_HOW, S_NW_DEBT_WHY, S_NW_DEBT_CHECK);
    }
}

/* What a battle is won with, one thing after the other, each with a number
 * that says when it is done. */
static void battle_steps(const MatchCase *c, TaskList *l)
{
    const Arena *a = &c->match->arena;
    const Colony *home = &a->colony[SIDE_COLONY];
    const int rats = arena_population(a, SIDE_COLONY), room = arena_population_max(a, SIDE_COLONY);
    const int mine = arena_score(a, SIDE_COLONY), theirs = arena_score(a, SIDE_RIVAL);
    const bool idle = home->stored >= arena_price(a, SIDE_COLONY, BUILD_FARM);
    if (a->outcome != OUTCOME_RUNNING) {
        return;
    }
    CoachTask *t = coach_task(l, DUTY_ADVISED, rats >= room, tr(S_NW_FILL), rats, room);
    colony_step(a, t, S_NW_RECRUIT_HOW, S_NW_RECRUIT_WHY, S_NW_FILL_CHECK);
    if (t != NULL) {
        snprintf(t->how, sizeof t->how, tr(S_NW_FILL_HOW), arena_price(a, SIDE_COLONY, UNIT_WORKER), home->stored);
    }
    if (works_done(a) > 0 || (idle && !a->run)) {
        t = coach_task(l, DUTY_ADVISED, works_done(a) > 0, "%s", tr(S_NW_BUILD));
        colony_step(a, t, S_NW_BUILD_HOW, S_NW_BUILD_WHY, S_NW_BUILD_CHECK);
        if (t != NULL) {
            snprintf(t->seen, sizeof t->seen, tr(S_NW_BUILD_SEEN), home->stored);
        }
    }
    colony_step(a, coach_task(l, DUTY_ADVISED, mine > theirs, tr(S_NW_LEAD), mine, theirs), S_NW_LEAD_HOW, S_NW_GOAL_WHY, S_NW_LEAD_CHECK);
}

static void battle_extras(const Arena *a, TaskList *l)
{
    const ColonyStats *s = &a->colony[SIDE_COLONY].stats;
    coach_task(l, DUTY_OPTIONAL, a->outcome == OUTCOME_WON && s->lost == 0, "%s", tr(S_MN_T_ALIVE));
    coach_task(l, DUTY_OPTIONAL, a->outcome == OUTCOME_WON && a->way != WAY_WORTH, "%s", tr(S_MN_T_WAYS));
    coach_task(l, DUTY_OPTIONAL, arena_repertoire(s) > arena_repertoire(&a->colony[SIDE_RIVAL].stats), tr(S_MN_T_REPERTOIRE),
               arena_repertoire(s));
}

/* --- what the match showed --------------------------------------------------------- */

/* The line that lost the turns; if it came ready with the game, the ones
 * of bot.c that asked for it. */
static void tell_site(const MatchCase *c, const WasteSite *site, CoachTask *t)
{
    CallSite from;
    if (c->files == NULL || !call_site_of(c->files, site->path, site->line, &from)) {
        coach_where(t, site->path, site->line, site->code[0] != 0 && c->files != NULL ? wt_read(c->files, site->path) : NULL);
        return;
    }
    char line[60];
    snprintf(t->where, sizeof t->where, tr(S_NW_CALLED), from.function, site->path, site->line);
    for (int i = 0; i < from.count; i++) {
        snprintf(line, sizeof line, "%s%d", i > 0 ? ", " : " ", from.lines[i]);
        text_append(t->where, sizeof t->where, line);
    }
    text_append(t->where, sizeof t->where, ".");
}

static void tell_breath(const Arena *a, char *out, size_t size)
{
    char rat[40];
    snprintf(out, size, "%s", tr(S_NW_BREATHS));
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && u->side == SIDE_COLONY) {
            snprintf(rat, sizeof rat, " r%d %d/%d", u->id, u->breath, arena_breath_max(u));
            text_append(out, size, rat);
        }
    }
    text_append(out, size, ".");
}

/* From when what is lost still says something of the program of now. */
static int recent_from(const Waste *w)
{
    WasteVersion now = {.from = 1};
    waste_versions(w, &now, 1);
    const int recent = w->last - RECENT + 1;
    return now.from > recent ? now.from : recent > 1 ? recent : 1;
}

/* Rats that meet on the way: it happens to good programs too. */
static bool is_traffic(int cause)
{
    return (cause >= LOST_RESTING && cause <= LOST_SWAP) || cause == SPARE_BACK || cause == SPARE_EMPTY;
}

static void fix_worst(const MatchCase *c, TaskList *l)
{
    static WasteRow rows[WASTE_SITES];
    if (c->waste == NULL || c->waste->last < 1) {
        return;
    }
    const int from = recent_from(c->waste);
    if (waste_rows(c->waste, from, c->waste->last, rows) == 0) {
        return;
    }
    const WasteSite *site = &c->waste->sites[rows[0].site];
    if (rows[0].count < WORTH_FIXING || site->path[0] == 0) {
        return;
    }
    const bool battle = c->match->arena.goal_kind == GOAL_RIVAL;
    if (battle && site->cause == REFUSE_TIRED) {
        return; /* the rats rest by themselves: there is nothing to win here */
    }
    CoachTask *t = coach_task(l, DUTY_ADVISED, false, tr(S_NW_LOSING), waste_name(site->cause), rows[0].count, c->waste->last - from + 1);
    if (t == NULL) {
        return;
    }
    t->first = rows[0].count >= URGENT && !is_traffic(site->cause) && c->match->arena.outcome == OUTCOME_RUNNING;
    snprintf(t->how, sizeof t->how, "%s", waste_advice(site->cause));
    snprintf(t->check, sizeof t->check, "%s", tr(S_NW_LOSING_CHECK));
    snprintf(t->why, sizeof t->why, "%s", tr(S_NW_LOSING_WHY));
    tell_site(c, site, t);
    if (site->cause == REFUSE_TIRED) {
        tell_breath(&c->match->arena, t->seen, sizeof t->seen);
    } else if (site->seen[0] != 0) {
        snprintf(t->seen, sizeof t->seen, tr(S_NW_VALUES), site->seen);
    }
}

/* What the starter left to write, with what it changes on this map. */
static void writing_task(const MatchCase *c, TaskList *l)
{
    const int at = l->count;
    const FieldNote *note = field_note(c->chapter >= 0 ? story_at(c->chapter)->id : field_at(c->field)->scenario->id);
    coach_todo(l, c->live, "bot.c", c->match->arena.outcome == OUTCOME_WON);
    if (l->count == at || note == NULL) {
        return;
    }
    CoachTask *t = &l->items[at];
    snprintf(t->why, sizeof t->why, "%s", note->why[i18n_lang()]);
    snprintf(t->check, sizeof t->check, "%s", note->check[i18n_lang()]);
    if (c->match->arena.goal_kind != GOAL_RIVAL) {
        coach_match_seen(c, t);
    }
}

/* Where to go once it is won. */
static void forward_task(const MatchCase *c, TaskList *l)
{
    const char *next = NULL;
    if (c->match->arena.outcome != OUTCOME_WON) {
        return;
    }
    if (c->chapter >= 0) {
        next = c->chapter + 1 < story_count() ? story_at(c->chapter + 1)->title[i18n_lang()] : NULL;
    } else if (c->field < field_count()) {
        const int stage = trail_of(STAGE_FIELD, c->field) + 1;
        next = stage < trail_count() ? trail_title(stage) : NULL;
    }
    if (next != NULL) {
        coach_task(l, DUTY_ADVISED, false, tr(S_NW_FORWARD), next);
    }
}

int coach_match_tasks(const MatchCase *c, CoachTask out[COACH_TASKS])
{
    TaskList l = {out, 0};
    const Arena *a = &c->match->arena;
    coach_mistake(&l, c->live, "bot.c");
    writing_task(c, &l);
    coach_tried(&l, c->live, "bot.c");
    if (a->goal_kind == GOAL_RIVAL) {
        battle_goal(c, &l);
        run_tasks(c, &l);
        fix_worst(c, &l);
        colony_tasks(c, &l);
        battle_steps(c, &l);
        round_tasks(c, &l);
        battle_extras(a, &l);
    } else {
        field_steps(c, &l);
        field_goal(c, &l);
        fix_worst(c, &l);
        round_tasks(c, &l);
        field_extras(c, &l);
    }
    forward_task(c, &l);
    return l.count;
}
