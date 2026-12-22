#include "core/play_clock.h"
#include "scenes/arena/session.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "arena/fields.h"
#include "arena/scenarios.h"
#include "arena/rivals.h"
#include "core/battles.h"
#include "core/bench.h"
#include "core/conquest.h"
#include "core/difficulty.h"
#include "core/i18n.h"
#include "core/matches.h"
#include "core/progress.h"
#include "core/story.h"
#include "core/trail.h"
#include "scenes/arena/director.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/ui.h"

#define STOP_USUAL (STOP_DAMAGE | STOP_ENEMY | STOP_ERROR)
/* in a battle there are enemies all the time: it flows, and waits for
 * the player only when the map turns or the code breaks */
#define STOP_BATTLE (STOP_ERROR | STOP_SLIP)
#define MAX_TURNS_PER_FRAME 8

/* The last two are the turbo: a big battle plays out in seconds, and
 * every rule still runs a turn at a time. */
static const int speeds[] = {1, 2, 4, 8, 20, 60, 200};
#define SPEED_COUNT ((int)(sizeof speeds / sizeof speeds[0]))

/* A battle flows, and waits for the player only where it has to. */
static void prepare_battle(ArenaSession *s)
{
    s->play.mode = s->battle.free && s->battle.sealed ? MODE_AUTO : MODE_SEMI;
    s->play.stops = STOP_BATTLE;
}

void session_init(ArenaSession *s)
{
    memset(s, 0, sizeof *s);
    bot_init(&s->bot);
    bot_init(&s->foe);
    bot_init(&s->ally);
    rewind_init(&s->rewind);
    s->field = progress()->field;
    if (story_active() >= 0) {
        const StoryChapter *c = story_at(story_active());
        s->field = c->is_battle ? field_battle() : 0;
    } else {
        session_follow_setup(s);
    }
    s->project = project_arena();
    s->play.speed = 1;
    s->play.mode = MODE_MANUAL;
    s->play.stops = STOP_USUAL;
    if (story_active() < 0 && session_battle(s) && run_take_back(s)) {
        prepare_battle(s);
        desk_sync(s);
        session_say(s, tr(S_RN_TAKEN_BACK), s->foe_name, s->match.arena.round + 1, RUN_ROUNDS, s->match.arena.turn);
        desk_waits(s);
    } else if (session_battle(s)) {
        session_start_battle(s);
    } else {
        session_restart(s, story_active() >= 0 ? story_at(story_active())->seed : ARENA_DEFAULT_SEED);
    }
}

bool session_under_way(const ArenaSession *s)
{
    return desk_run(s) && s->match.arena.turn > 0 && s->match.arena.outcome == OUTCOME_RUNNING;
}

void session_free(ArenaSession *s)
{
    tabs_free(&s->tabs);
    bot_free(&s->bot);
    bot_free(&s->foe);
    bot_free(&s->ally);
    rewind_free(&s->rewind);
}

void session_say(ArenaSession *s, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s->status, sizeof s->status, fmt, ap);
    va_end(ap);
}

bool session_sync(ArenaSession *s)
{
    const Tab *failed = NULL;
    WtError e = tabs_sync(&s->tabs, &s->project->wt, &failed);
    if (e != WT_OK) {
        session_say(s, "%s: %s", failed->path, wt_error_text(e));
    }
    return e == WT_OK;
}

bool session_save(ArenaSession *s, bool quiet)
{
    s->unsaved = !session_sync(s);
    if (s->unsaved) {
        return false;
    }
    s->unsaved = !project_save(s->project);
    if (s->unsaved) {
        session_say(s, "%s", tr(S_AR_SAVE_FAIL));
        return false;
    }
    if (!quiet) {
        session_say(s, "%s", tr(S_AR_SAVED));
    }
    return true;
}

/* The modules the colony does not have: their words do not build. */
unsigned session_locks(const ArenaSession *s)
{
    return session_battle(s) ? bot_locks(s->replaying ? &s->present.arena : &s->match.arena, SIDE_COLONY) : 0;
}

bool session_check(const ArenaSession *s, BotProgram *trial)
{
    trial->locked = session_locks(s);
    return bot_build(trial, &s->project->wt);
}

bool session_solo(const ArenaSession *s)
{
    return session_battle(s) && s->battle.free && s->battle.sealed;
}

bool session_sealed(const ArenaSession *s)
{
    const Arena *now = s->replaying ? &s->present.arena : &s->match.arena;
    return session_solo(s) && now->turn > 0 && now->outcome == OUTCOME_RUNNING;
}

/* The match goes on with what it began with; this is for the next one. */
static bool build_for_later(ArenaSession *s)
{
    static BotProgram trial;
    const bool ok = session_check(s, &trial);
    s->mistake[0] = 0;
    if (ok) {
        session_say(s, "%s", tr(S_AU_BUILT_LATER));
    } else {
        char line[VM_MSG_BYTES + 96];
        vm_format_diag(&trial.result.diag, "arena", line, sizeof line);
        session_say(s, "%s", line);
    }
    bot_free(&trial);
    return ok;
}

bool session_build(ArenaSession *s)
{
    /* what cannot reach the project cannot be built: running the last
     * version instead would lie about what the code does */
    s->unsaved = !session_sync(s);
    if (s->unsaved) {
        return false;
    }
    s->unsaved = !project_save(s->project); /* the build is still right, and the bar says so */
    if (session_sealed(s)) {
        return build_for_later(s);
    }
    bool ok = session_check(s, &s->bot);
    s->build_number++;
    s->mistake[0] = 0;
    if (ok && (story_active() >= 0 ? !story_at(story_active())->is_battle : field_at(s->field)->lesson)) {
        session_restart(s, s->match.start.seed);
        session_say(s, tr(S_AR_LESSON_BUILD), s->build_number);
    } else if (ok) {
        session_say(s, tr(desk_run(s) ? S_RN_NEW_BUILD : S_AR_NEW_BUILD), s->build_number, s->match.arena.turn + 1);
    } else {
        char line[VM_MSG_BYTES + 96];
        vm_format_diag(&s->bot.result.diag, "arena", line, sizeof line);
        session_say(s, "%s", line);
    }
    return ok;
}

/* The text a file has now: in its tab, if it is open. */
static const char *current_text(const ArenaSession *s, const WtNode *n)
{
    static char text[WT_FILE_MAX + 1];
    int tab = tabs_find(&s->tabs, n->path);
    if (tab < 0) {
        return n->text;
    }
    buffer_get_text(&s->tabs.at[tab].ed.buf, text, sizeof text);
    return text;
}

const char *session_text(const ArenaSession *s, const char *path)
{
    const int i = wt_find(&s->project->wt, path);
    return i >= 0 && !s->project->wt.nodes[i].is_dir ? current_text(s, &s->project->wt.nodes[i]) : NULL;
}

bool session_stale(const ArenaSession *s)
{
    const Worktree *wt = &s->project->wt;
    uint64_t now = 0;
    for (int i = 0; i < wt->count; i++) {
        const WtNode *n = &wt->nodes[i];
        if (!n->is_dir && bot_is_source(n->path)) {
            now = bot_revision_add(now, n->path, current_text(s, n));
        }
    }
    return now != s->bot.revision;
}

bool session_refresh(ArenaSession *s)
{
    return session_sealed(s) || !session_stale(s) || session_build(s);
}

bool session_battle(const ArenaSession *s)
{
    int chap = story_active();
    if (chap >= 0) {
        return story_at(chap)->is_battle;
    }
    return s->field >= field_battle();
}

bool session_follow_setup(ArenaSession *s)
{
    if (story_active() >= 0) {
        return true;
    }
    const int field = battles()->free ? field_battle() : field_run();
    if (!session_battle(s) || s->field == field) {
        return true;
    }
    if (s->project != NULL) {
        if (!session_save(s, true)) {
            return false;
        }
        tabs_free(&s->tabs);
        project_forget();
        memset(&s->breaks, 0, sizeof s->breaks);
    }
    progress()->field = s->field = field;
    progress_save();
    s->project = project_arena();
    return true;
}

bool session_start_battle(ArenaSession *s)
{
    int chap = story_active();
    if (chap >= 0 && story_at(chap)->is_battle) {
        const StoryChapter *c = story_at(chap);
        memset(&s->battle, 0, sizeof s->battle);
        s->battle.setup = c->setup;
        s->battle.seed = c->seed;
        s->battle.foe = (Commander){BY_RIVAL, c->rival};
        s->battle.ally = (Commander){BY_NOBODY, 0};
        s->battle.free = true;
    } else {
        s->battle = battle_next();
    }
    prepare_battle(s);
    commander_name(s->battle.foe, s->foe_name, sizeof s->foe_name);
    /* in a run the rival and the ally write as they go: see run_rival.c */
    bool ready = s->battle.setup.run || commander_build(s->battle.foe, &s->foe);
    s->allied = s->battle.ally.by != BY_NOBODY;
    bool joined = !s->allied || s->battle.setup.run || commander_build(s->battle.ally, &s->ally);
    session_restart(s, s->battle.seed);
    if (!s->battle.setup.run) {
        session_say(s, tr(!joined ? S_BT_ALLY_BROKEN : !ready ? S_BT_FOE_BROKEN : session_solo(s) ? S_AU_STARTED : S_BT_STARTED), s->foe_name);
    }
    return ready && joined;
}

void session_again(ArenaSession *s)
{
    if (session_battle(s) && (s->battle.conquest || s->battle.setup.run)) { /* another run, never the same */
        const Playback chosen = s->play;
        session_start_battle(s);
        s->play.mode = chosen.mode;
        s->play.stops = chosen.stops;
    } else {
        session_restart(s, s->match.start.seed);
    }
}

bool session_runs(const ArenaSession *s, int unit)
{
    const Unit *u = &s->match.arena.units[unit];
    return u->side == SIDE_COLONY && !(session_battle(s) && s->allied && u->pilot == 1);
}

bool session_over(const ArenaSession *s)
{
    return session_battle(s) && (s->replaying ? s->present.arena.outcome : s->match.arena.outcome) != OUTCOME_RUNNING;
}

Programs session_programs(ArenaSession *s)
{
    const bool battle = session_battle(s);
    return (Programs){&s->bot, battle && s->allied ? &s->ally : NULL, battle ? &s->foe : NULL};
}

const BotProgram *session_program(const ArenaSession *s)
{
    return s->replaying && s->rewind.running >= 0 ? &s->rewind.bot : &s->bot;
}

void session_restart(ArenaSession *s, uint32_t seed)
{
    int chap = story_active();
    MatchStart start = {.scenario = (chap >= 0 && !story_at(chap)->is_battle)
                                        ? story_at(chap)->scenario
                                        : field_at(s->field)->scenario,
                        .seed = seed};
    if (session_battle(s)) {
        start = battle_start(&s->battle, seed);
        if (!start.setup.run && s->battle.foe.by == BY_RIVAL) {
            start.setup.lesson = matches_lesson(matches(), start.rival + 1, start.setup.size);
        }
    }
    session_replay(s, false);
    match_restart(&s->match, &start, s->build_number);
    rewind_free(&s->rewind);
    chronicle_start(&s->story, &s->match.arena);
    waste_start(&s->waste, &s->match.arena);
    ledger_start(&s->ledger, &s->match.arena);
    reactions_start(&s->told);
    s->scene = (SceneCue){0};
    s->retakes = 0;
    s->practice = false;
    s->rat = 0;
    s->by_hand = false;
    s->hand_count = 0;
    s->turn_age = 1000.0; /* nothing to play back */
    s->play.running = false;
    s->play.clock = 0.0;
    desk_begin(s);
}

int playback_rate(const Playback *p)
{
    return speeds[p->speed];
}

/* A rehearsal is looked at, not lived: it never drags. */
int session_rate(const ArenaSession *s)
{
    enum { REHEARSAL_RATE = 8 };
    const int rate = playback_rate(&s->play);
    return s->desk.trying > 0 && rate < REHEARSAL_RATE ? REHEARSAL_RATE : rate;
}

void playback_faster(Playback *p)
{
    if (p->speed + 1 < SPEED_COUNT) {
        p->speed++;
    }
}

void playback_slower(Playback *p)
{
    if (p->speed > 0) {
        p->speed--;
    }
}

/* --- following and driving ------------------------------------------------------ */

void session_next_rat(ArenaSession *s)
{
    const Arena *a = &s->match.arena;
    for (int k = 1; k <= a->unit_count; k++) {
        int i = (s->rat + k) % a->unit_count;
        if (session_runs(s, i) && a->units[i].alive) {
            s->rat = i;
            return;
        }
    }
}

void session_rehearse(ArenaSession *s, bool on)
{
    if (on && session_battle(s)) {
        return; /* a colony is run by code */
    }
    int rat = s->rat;
    session_restart(s, s->match.start.seed);
    s->rat = rat;
    s->by_hand = on;
    session_say(s, "%s", tr(on ? S_AR_HAND_ON : S_AR_HAND_OFF));
}

/* What walking into a cell means: the key works like a person would. */
ActionKind session_natural_action(const Arena *a, int x, int y)
{
    int u = arena_unit_at(a, x, y);
    if (u >= 0 && a->units[u].side != SIDE_COLONY) {
        return ACT_ATTACK;
    }
    Tile t = arena_in_bounds(a, x, y) ? (Tile)a->tile[y][x] : TILE_WALL;
    const bool edge = x <= 0 || y <= 0 || x >= a->w - 1 || y >= a->h - 1;
    switch (t) {
    case TILE_CRUMBS:
    case TILE_GROVE:
    case TILE_HEAP: return ACT_GATHER;
    case TILE_NEST: return ACT_DROP;
    case TILE_WALL: return a->goal_kind == GOAL_RIVAL && !edge ? ACT_DIG : ACT_MOVE;
    default: return ACT_MOVE;
    }
}

/* First visible event of highest priority for this rat, or NULL. */
static const ArenaEvent *event_of(const Match *m, int unit_id)
{
    const ArenaEvent *best = NULL;
    int priority = -1;
    for (int i = 0; i < m->log.count; i++) {
        const ArenaEvent *ev = &m->log.events[i];
        if (ev->unit != unit_id || !feedback_visible(&m->arena, ev)) continue;
        int weight = feedback_priority(&m->arena, ev);
        if (weight > priority) {
            best = ev;
            priority = weight;
        }
    }
    return best;
}

/* "Turn 3: move(EAST), at bot.c:4. rat 1 moved to (4,1)." */
static void tell_turn(ArenaSession *s)
{
    const Match *m = &s->match;
    const BotReport *r = &m->reports[s->rat];
    const ArenaEvent *ev = event_of(m, m->arena.units[s->rat].id);
    char call[40];
    char what[200];
    arena_intent_text(&r->intent, call, sizeof call);
    if (ev && ev->kind == EV_INVALID && ev->value == REFUSE_BAD_DIR && ev->other == -1) {
        session_say(s, tr(S_AR_DIR_TRACE), call, r->intent.line, r->seen);
        return;
    }
    if (r->ignored > 0 && r->intent.kind != ACT_NONE && (!ev || ev->kind != EV_INVALID)) {
        session_say(s, tr(S_AR_BUDGET), call, r->ignored_line);
        return;
    }
    if (ev && (ev->kind == EV_COLLISION || ev->kind == EV_BLOCKED || ev->kind == EV_SWAP)) {
        session_say(s, "%s", tr(S_AR_TRAFFIC));
        return;
    }
    StrId result = S_AR_STOOD;
    if (r->ran && !r->failed && r->intent.kind == ACT_NONE) result = S_AR_NO_REQUEST;
    if (r->intent.kind == ACT_STAY) result = S_AR_REST_REQUEST;
    snprintf(what, sizeof what, "%s", tr(result));
    if (ev != NULL && ev->kind == EV_INVALID) {
        char why[160];
        arena_refusal_text(&m->arena, ev, why, sizeof why);
        snprintf(what, sizeof what, tr(S_AR_REFUSED), why);
    } else if (ev != NULL) {
        arena_event_text(&m->arena, ev, what, sizeof what);
    }
    if (r->intent.line > 0) {
        char where[WT_PATH_BYTES + 12];
        bot_acted_at(&s->bot, r, where, sizeof where);
        session_say(s, tr(S_AR_STORY), m->arena.turn, call, where, what);
    } else {
        session_say(s, tr(S_AR_STORY_HAND), m->arena.turn, call, what);
    }
}

void session_drive(ArenaSession *s, App *app, int dir)
{
    const Arena *a = &s->match.arena;
    if (a->outcome != OUTCOME_RUNNING) {
        session_rehearse(s, true);
        return;
    }
    const Unit *u = &a->units[s->rat];
    Intent in = {ACT_NONE, 0, 0, 0};
    if (dir >= 0) {
        in = (Intent){session_natural_action(a, u->x + dir_dx(dir), u->y + dir_dy(dir)), dir, 0, 0};
    }
    unsigned t = match_play_by_hand(&s->match, s->rat, in);
    chronicle_note(&s->story, &s->match);
    waste_note(&s->waste, &s->match, &s->bot);
    ledger_note(&s->ledger, &s->match);
    s->hand[s->hand_count++ % HAND_CALLS] = in;
    s->turn_age = 0.0;
    tell_turn(s);
    if (a->outcome != OUTCOME_RUNNING) {
        session_say(s, "%s", tr(a->outcome == OUTCOME_WON ? S_AR_HAND_WON : S_AR_HAND_LOST));
    } else if (!u->alive) {
        session_next_rat(s);
    }
    beeper_play(&app->beeper, (t & (STOP_REFUSED | STOP_DAMAGE)) != 0 ? BEEP_FAULT : BEEP_TICK);
    tutorial_event(&app->tutorial, TE_BY_HAND);
}

/* --- turns -------------------------------------------------------------------------- */

static void finish_conquest(ArenaSession *s, int mine, int theirs)
{
    Conquest *c = conquest();
    const char *name = sector_at(conquest_sector(c))->name[i18n_lang()];
    conquest_record(c, &s->match.arena);
    if (s->match.arena.outcome == OUTCOME_WON) {
        session_say(s, tr(c->held == sector_count() ? S_CQ_ALL : S_CQ_WON), name, mine, theirs, c->bytes);
    } else {
        session_say(s, tr(level_rules(level_now())->gives_way ? S_CQ_LOST : S_CQ_LOST_PURIST), name, mine, theirs,
                    conquest_garrison(c).bytes);
    }
}

/* Nothing of the program is kept: it was made for this run's cards and
 * tasks. What counts is how far it went. */
static void finish_run(ArenaSession *s, int mine, int theirs)
{
    const Arena *a = &s->match.arena;
    const bool won = a->outcome == OUTCOME_WON;
    battle_record_run(battles(), a, s->allied);
    run_forget();
    if (s->battle.conquest) {
        finish_conquest(s, mine, theirs);
    } else {
        session_say(s, tr(won ? S_RN_WON : S_RN_LOST), mine, theirs, a->colony[SIDE_COLONY].run.seals, RUN_ROUNDS);
    }
}

/* The code that fought stays among the versions, with how it went: it can
 * be played against later. */
static int keep_version(ArenaSession *s, int mine, int theirs)
{
    char note[HISTORY_NOTE_BYTES];
    if (session_stale(s)) {
        return 0; /* what is in the editor is not what fought */
    }
    snprintf(note, sizeof note, tr(S_BT_KEPT_NOTE), mine, theirs, s->foe_name);
    Versions *h = project_history(s->project);
    const int added = history_add_battle(h, &s->project->wt, note, (long long)time(NULL));
    if (added > 0) {
        project_save_history(s->project);
        return added;
    }
    const Version *newest = history_find(h, 0);
    return newest != NULL && history_same(newest, &s->project->wt) ? newest->number : 0;
}

/* One more line in the story of the save's matches. */
static void note_match(const ArenaSession *s, int version)
{
    const Arena *a = &s->match.arena;
    const ColonyStats *us = &a->colony[SIDE_COLONY].stats;
    MatchNote m = {.when = (long long)time(NULL), .size = a->w, .seed = s->match.start.seed, .won = a->outcome == OUTCOME_WON, .draw = a->outcome == OUTCOME_DRAW,
                   .mine = arena_score(a, SIDE_COLONY), .theirs = arena_score(a, SIDE_RIVAL), .turns = a->turn,
                   .wasted = waste_percent(waste_sum(&s->waste, 1, a->turn)), .cost = battle_cost(us), .version = version};
    m.mode = desk_run(s) ? (s->battle.conquest ? MATCH_CONQUEST : MATCH_RUN) : session_solo(s) ? MATCH_SOLO : MATCH_FREE;
    snprintf(m.foe, sizeof m.foe, "%.39s", s->foe_name);
    if (!a->run && !s->match.by_hand && !s->by_hand && s->battle.foe.by == BY_RIVAL) {
        m.rival_id = s->match.start.rival + 1;
        m.opening = a->evolution.lesson % 4;
        m.reward = m.won ? 0 : a->outcome == OUTCOME_DRAW ? 1 : 2;
        m.lineage = ecology_survivor(a);
    }
    matches_add(&m);
}

/* A battle's end: the record, and what the numbers say. */
static void finish_battle(ArenaSession *s, App *app)
{
    const Arena *a = &s->match.arena;
    int mine = arena_score(a, SIDE_COLONY);
    int theirs = arena_score(a, SIDE_RIVAL);
    bool won = a->outcome == OUTCOME_WON;
    s->play.running = false;
    beeper_play(&app->beeper, won ? BEEP_SEAL : a->outcome == OUTCOME_DRAW ? BEEP_CARD : BEEP_FAULT);
    if (s->practice) {
        session_say(s, tr(a->outcome == OUTCOME_DRAW ? S_EV_DRAW : won ? S_RW_PRACTICE_WON : S_RW_PRACTICE_LOST), mine, theirs);
        return;
    }
    if (desk_run(s)) {
        note_match(s, 0);
        finish_run(s, mine, theirs);
        if (a->outcome == OUTCOME_DRAW) session_say(s, tr(S_EV_DRAW), mine, theirs);
        return;
    }
    if (session_solo(s)) {
        battle_record_solo(battles(), a);
    }
    if (won && !session_stale(s)) { /* what is in the editor is what fought */
        battle_crown(&s->project->wt);
    }
    if (won && s->battle.foe.by == BY_RIVAL && rival_notes(s->battle.foe.index, &s->project->wt)) {
        s->unsaved = !project_save(s->project);
    }
    note_match(s, s->battle.foe.by != BY_VERSION ? keep_version(s, mine, theirs) : 0);
    if (a->outcome == OUTCOME_DRAW) {
        session_say(s, tr(S_EV_DRAW), mine, theirs);
        return;
    }
    if (s->battle.foe.by == BY_VERSION) {
        const int old = s->battle.foe.index;
        session_say(s, tr(won ? S_BT_BEAT_VERSION : S_BT_LOST_VERSION), mine, theirs, old, old, old);
        return;
    }
    int chap = story_active();
    if (chap >= 0) {
        if (won) {
            story_record_win(story_progress(), chap, a->turn, mine - theirs);
            if (chap + 1 < story_count()) {
                session_say(s, tr(S_ST_WON_NEXT), story_at(chap + 1)->title[i18n_lang()]);
            } else {
                session_say(s, "%s", tr(S_ST_WON_ALL));
            }
        } else {
            session_say(s, tr(a->outcome == OUTCOME_DRAW ? S_EV_DRAW : S_BT_LOST), mine, theirs);
        }
        return;
    }
    /* a record is of one program, on equal terms */
    bool best = won && !s->allied && s->match.start.setup.start[SIDE_COLONY].bytes == s->battle.setup.start[SIDE_COLONY].bytes && battles()->foe.by == s->battle.foe.by && battles()->foe.index == s->battle.foe.index &&
                battle_record_win(battles(), a);
    session_say(s, tr(best ? S_BT_WON_BEST : won ? S_BT_WON : S_BT_LOST), mine, theirs);
}

static void finish_match(ArenaSession *s, App *app)
{
    if (session_battle(s)) {
        finish_battle(s, app);
        return;
    }
    bool won = s->match.arena.outcome == OUTCOME_WON;
    s->play.running = false;
    beeper_play(&app->beeper, won ? BEEP_TICK : BEEP_FAULT);
    tutorial_event(&app->tutorial, won ? TE_FIELD_WON : TE_FIELD_LOST);
    if (!won) {
        if (!s->hint_level && level_rules(level_now())->hints && !s->match.arena.run)
            s->hint_level = HINT_CONCEPT;
        if (s->match.arena.outcome == OUTCOME_LOST_TIME)
            session_say(s, tr(S_AR_MISSED), arena_progress(&s->match.arena), s->match.arena.goal);
        else session_say(s, "%s", tr(S_AR_R07_LOST));
        return;
    }
    int chap = story_active();
    if (chap >= 0) {
        story_record_win(story_progress(), chap, s->match.arena.turn, 0);
        if (chap + 1 < story_count()) {
            session_say(s, tr(S_ST_WON_NEXT), story_at(chap + 1)->title[i18n_lang()]);
        } else {
            session_say(s, "%s", tr(S_ST_WON_ALL));
        }
        return;
    }
    brain_record_win(progress(), s->field, s->match.arena.turn);
    progress_save();
    int next = trail_of(STAGE_FIELD, s->field) + 1;
    if (app->tutorial.on) {
        session_say(s, tr(S_TU_FIELD), s->match.arena.turn);
    } else if (next < trail_count()) {
        session_say(s, tr(S_AR_WON_NEXT), s->match.arena.turn, trail_title(next));
    } else {
        session_say(s, "%s", tr(S_AR_R07_WON));
    }
}

static const char *trigger_reason(unsigned t)
{
    if (t & STOP_END) return tr(S_AR_WHY_END);
    if (t & STOP_ERROR) return tr(S_AR_WHY_ERROR);
    if (t & STOP_DAMAGE) return tr(S_AR_WHY_DAMAGE);
    if (t & STOP_ENEMY) return tr(S_AR_WHY_ENEMY);
    if (t & STOP_REFUSED) return tr(S_AR_WHY_REFUSED);
    if (t & STOP_DEPLETED) return tr(S_AR_WHY_DEPLETED);
    return tr(S_AR_WHY_DELIVERED);
}

/* A watched region of memory was touched: follows its rat and says which. */
static bool stop_at_watch(ArenaSession *s)
{
    bool shared = false;
    int slot = 0, unit = -1;
    if (!bot_watch_hit(&shared, &slot, &unit)) {
        return false;
    }
    s->play.running = false;
    if (unit >= 0 && unit < s->match.arena.unit_count) {
        s->rat = unit;
    }
    char where[48];
    snprintf(where, sizeof where, tr(S_AR_WATCH_AT), tr(shared ? S_AR_WATCH_BOARD : S_AR_WATCH_LOCAL), slot);
    session_say(s, tr(S_AR_WATCH_STOP), s->match.arena.turn, where);
    return true;
}

/* A marked line ran: follows its rat and says what it was holding. */
static bool stop_at_break(ArenaSession *s)
{
    BreakHit hit;
    s->stop_step = 0;
    if (!breaks_hit(&s->breaks, &s->bot, &s->match.arena, s->match.reports, &hit)) {
        return false;
    }
    s->play.running = false;
    s->rat = hit.unit;
    s->stop_step = hit.step > 0 ? hit.step : 0;
    session_say(s, tr(hit.step >= 0 ? S_AR_BREAK : S_AR_BREAK_FAR), s->match.arena.turn, s->breaks.at[hit.which].path, s->breaks.at[hit.which].line,
                s->match.arena.units[hit.unit].id, hit.vars[0] != 0 ? hit.vars : tr(S_MEM_NONE));
    return true;
}

void session_play_turn(ArenaSession *s, App *app)
{
    const Arena *a = &s->match.arena;
    if (s->desk.trying > 0) {
        desk_rehearsal_turn(s, app);
        return;
    }
    session_replay(s, false);
    if (a->outcome != OUTCOME_RUNNING || desk_waits(s)) {
        s->play.running = false;
        return;
    }
    if (!s->bot.ok && !session_build(s)) {
        s->play.running = false;
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    const Programs programs = session_programs(s);
    rewind_note(&s->rewind, &s->match, &programs);
    bot_watch_reset();
    for (int i = 0; i < s->breaks.watch_count; i++) {
        bot_watch_add(s->breaks.watch[i].shared, s->breaks.watch[i].from, s->breaks.watch[i].to);
    }
    s->waste.memory.turn = a->turn + 1;
    s->bot.history = &s->waste.memory;
    unsigned t = match_play_turn(&s->match, &programs);
    s->bot.history = NULL;
    chronicle_note(&s->story, &s->match);
    waste_note(&s->waste, &s->match, &s->bot);
    ledger_note(&s->ledger, &s->match);
    reactions_note(&s->told, &s->match);
    tutorial_event(&app->tutorial, (t & STOP_REFUSED) != 0 ? TE_REFUSED : TE_NEVER);
    s->turn_age = 0.0;
    if (!a->units[s->rat].alive) {
        session_next_rat(s);
    }
    if (a->outcome != OUTCOME_RUNNING) {
        finish_match(s, app);
    } else if (s->match.minds[SIDE_COLONY].failed) {
        const VmDiag *d = &s->match.minds[SIDE_COLONY].error;
        s->play.running = s->play.running && s->play.mode == MODE_AUTO;
        session_say(s, tr(S_BT_COLONY_FAILED), d->line, d->msg);
    } else if (session_solo(s) && s->play.running) {
        director_note(s);
    } else if (desk_run(s) && desk_tell(s, app, t)) {
        s->play.running = false;
    } else if (stop_at_watch(s)) {
        beeper_play(&app->beeper, BEEP_TICK);
    } else if (stop_at_break(s)) {
        beeper_play(&app->beeper, BEEP_TICK);
    } else if ((t & STOP_ROUND) != 0 && desk_run(s)) {
        s->play.running = false; /* in any mode: there is something to write */
        beeper_play(&app->beeper, BEEP_CARD);
        desk_round(s);
        if (!run_keep(s)) session_say(s, "%s", tr(S_SV_FAILED));
    } else if ((t & STOP_ROUND) != 0) {
        s->play.running = s->play.running && s->play.mode == MODE_AUTO; /* time to rewrite */
        round_tell(s);
        beeper_play(&app->beeper, BEEP_TICK);
    } else if (!s->play.running) {
        if (!s->desk.told) {
            tell_turn(s);
        }
    } else if (s->play.mode == MODE_SEMI && (t & s->play.stops & ~(unsigned)STOP_SLIP) != 0) {
        s->play.running = false;
        session_say(s, tr(S_AR_PAUSED_BY), a->turn, trigger_reason(t & s->play.stops));
        beeper_play(&app->beeper, BEEP_TICK);
    }
}

void session_step(ArenaSession *s, App *app)
{
    const bool rehearsing = s->desk.trying > 0 || s->desk.tried;
    s->play.running = false;
    desk_rehearsal_end(s);
    session_replay(s, false);
    if (rehearsing || desk_waits(s)) {
        return;
    }
    if (s->by_hand) {
        session_rehearse(s, false);
    }
    if (!session_refresh(s)) {
        tutorial_event(&app->tutorial, TE_BUILD_FAIL);
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    if (s->match.arena.outcome != OUTCOME_RUNNING) {
        session_again(s); /* again, from the start */
    }
    if (desk_waits(s) || desk_warns(s)) {
        return;
    }
    session_play_turn(s, app);
}

/* The playback of a turn never outlasts the turn. */
static void play_back(ArenaSession *s, const App *app, double dt)
{
    double length = s->play.running ? 0.8 / session_rate(s) : 1.1;
    s->turn_age += dt;
    s->turn_progress = app->settings.reduce_motion || s->turn_age > length ? 1.0 : s->turn_age / length;
}

static void replay_tick(ArenaSession *s, double dt)
{
    int left = s->present.arena.turn - s->replay_turn;
    int due = replay_due(&s->play.clock, dt, session_rate(s), left);
    if (due) session_replay_to(s, s->replay_turn + due);
    s->play.running = due < left;
    if (!s->play.running) s->play.clock = 0.0;
}

bool session_go(ArenaSession *s)
{
    if (s->desk.tried) {
        desk_rehearsal_end(s); /* and now for real */
    }
    if (s->play.running) {
        s->play.running = false;
        return true;
    }
    if (desk_waits(s) || desk_warns(s)) {
        return true;
    }
    s->play.running = session_refresh(s);
    s->play.clock = 0.0;
    return s->play.running;
}

void session_tick(ArenaSession *s, App *app, double dt)
{
    s->desk.age += dt;
    play_back(s, app, dt);
    if (!s->play.running) {
        return;
    }
    if (s->replaying) {
        replay_tick(s, dt);
        return;
    }
    s->play.clock += dt;
    double interval = 1.0 / session_rate(s);
    for (int k = 0; k < MAX_TURNS_PER_FRAME && s->play.running && s->play.clock >= interval; k++) {
        s->play.clock -= interval;
        session_play_turn(s, app);
    }
}
