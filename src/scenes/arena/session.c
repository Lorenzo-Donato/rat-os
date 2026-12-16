#include "scenes/arena/session.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "arena/scenarios.h"
#include "core/i18n.h"
#include "core/progress.h"
#include "core/trail.h"
#include "scenes/arena/ui.h"

#define STOP_SEMI (STOP_DAMAGE | STOP_ENEMY | STOP_ERROR | STOP_END)
#define MAX_TURNS_PER_FRAME 8

static const int speeds[] = {1, 2, 4, 8, 20};
#define SPEED_COUNT ((int)(sizeof speeds / sizeof speeds[0]))

void session_init(ArenaSession *s)
{
    memset(s, 0, sizeof *s);
    bot_init(&s->bot);
    s->project = project_arena();
    s->field = progress()->field;
    s->play.speed = 1;
    s->play.mode = MODE_MANUAL;
    session_restart(s, ARENA_DEFAULT_SEED);
}

void session_free(ArenaSession *s)
{
    tabs_free(&s->tabs);
    bot_free(&s->bot);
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

bool session_build(ArenaSession *s)
{
    /* what cannot reach the project cannot be built: running the last
     * version instead would lie about what the code does */
    s->unsaved = !session_sync(s);
    if (s->unsaved) {
        return false;
    }
    s->unsaved = !project_save(s->project); /* the build is still right, and the bar says so */
    bool ok = bot_build(&s->bot, &s->project->wt);
    s->build_number++;
    s->mistake[0] = 0;
    if (ok && field_at(s->field)->lesson) {
        session_restart(s, s->match.start.seed);
        session_say(s, tr(S_AR_LESSON_BUILD), s->build_number);
    } else if (ok) {
        session_say(s, tr(S_AR_NEW_BUILD), s->build_number, s->match.arena.turn + 1);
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
    return !session_stale(s) || session_build(s);
}

void session_restart(ArenaSession *s, uint32_t seed)
{
    MatchStart start = {.scenario = field_at(s->field)->scenario, .seed = seed};
    match_restart(&s->match, &start, s->build_number);
    s->rat = 0;
    s->by_hand = false;
    s->hand_count = 0;
    s->turn_age = 1000.0; /* nothing to play back */
    s->play.running = false;
    s->play.clock = 0.0;
}

int playback_rate(const Playback *p)
{
    return speeds[p->speed];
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
        if (a->units[i].side == SIDE_COLONY && a->units[i].alive) {
            s->rat = i;
            return;
        }
    }
}

void session_rehearse(ArenaSession *s, bool on)
{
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
    if (u >= 0 && a->units[u].side == SIDE_BUGS) {
        return ACT_ATTACK;
    }
    Tile t = arena_in_bounds(a, x, y) ? (Tile)a->tile[y][x] : TILE_WALL;
    return t == TILE_CRUMBS ? ACT_GATHER : t == TILE_NEST ? ACT_DROP : ACT_MOVE;
}

/* The first thing the last turn says about a rat, or NULL. */
static const ArenaEvent *event_of(const Match *m, int unit_id)
{
    for (int i = 0; i < m->log.count; i++) {
        if (m->log.events[i].unit == unit_id) {
            return &m->log.events[i];
        }
    }
    return NULL;
}

/* "Turn 3: move(EAST), line 4. rat 1 moved to (4,1)." */
static void tell_turn(ArenaSession *s)
{
    const Match *m = &s->match;
    const BotReport *r = &m->reports[s->rat];
    const ArenaEvent *ev = event_of(m, m->arena.units[s->rat].id);
    char call[40];
    char what[200];
    arena_intent_text(&r->intent, call, sizeof call);
    snprintf(what, sizeof what, "%s", tr(S_AR_STOOD));
    if (ev != NULL && ev->kind == EV_INVALID) {
        char why[160];
        arena_refusal_text(&m->arena, ev, why, sizeof why);
        snprintf(what, sizeof what, tr(S_AR_REFUSED), why);
    } else if (ev != NULL) {
        arena_event_text(&m->arena, ev, what, sizeof what);
    }
    if (r->intent.line > 0) {
        session_say(s, tr(S_AR_STORY), m->arena.turn, call, r->intent.line, what);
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

static void finish_match(ArenaSession *s, App *app)
{
    bool won = s->match.arena.outcome == OUTCOME_WON;
    s->play.running = false;
    beeper_play(&app->beeper, won ? BEEP_TICK : BEEP_FAULT);
    tutorial_event(&app->tutorial, won ? TE_FIELD_WON : TE_FIELD_LOST);
    if (!won) {
        s->defeats++;
        session_say(s, "%s", tr(S_AR_R07_LOST));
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
    return tr(S_AR_WHY_ENEMY);
}

void session_play_turn(ArenaSession *s, App *app)
{
    const Arena *a = &s->match.arena;
    if (a->outcome != OUTCOME_RUNNING) {
        s->play.running = false;
        return;
    }
    if (!s->bot.ok && !session_build(s)) {
        s->play.running = false;
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    unsigned t = match_play_turn(&s->match, &s->bot, NULL);
    tutorial_event(&app->tutorial, (t & STOP_REFUSED) != 0 ? TE_REFUSED : TE_NEVER);
    s->turn_age = 0.0;
    if (!a->units[s->rat].alive) {
        session_next_rat(s);
    }
    if (a->outcome != OUTCOME_RUNNING) {
        finish_match(s, app);
    } else if (!s->play.running) {
        tell_turn(s);
    } else if (s->play.mode == MODE_SEMI && (t & STOP_SEMI) != 0) {
        s->play.running = false;
        session_say(s, tr(S_AR_PAUSED_BY), a->turn, trigger_reason(t));
        beeper_play(&app->beeper, BEEP_TICK);
    }
}

void session_step(ArenaSession *s, App *app)
{
    s->play.running = false;
    if (s->by_hand) {
        session_rehearse(s, false);
    }
    if (!session_refresh(s)) {
        tutorial_event(&app->tutorial, TE_BUILD_FAIL);
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    if (s->match.arena.outcome != OUTCOME_RUNNING) {
        session_restart(s, s->match.start.seed); /* again, from the start */
    }
    session_play_turn(s, app);
}

/* The playback of a turn never outlasts the turn. */
static void play_back(ArenaSession *s, const App *app, double dt)
{
    double length = s->play.running ? 0.8 / playback_rate(&s->play) : 0.7;
    s->turn_age += dt;
    s->turn_progress = app->settings.reduce_motion || s->turn_age > length ? 1.0 : s->turn_age / length;
}

void session_tick(ArenaSession *s, App *app, double dt)
{
    play_back(s, app, dt);
    if (!s->play.running) {
        return;
    }
    s->play.clock += dt;
    double interval = 1.0 / playback_rate(&s->play);
    for (int k = 0; k < MAX_TURNS_PER_FRAME && s->play.running && s->play.clock >= interval; k++) {
        s->play.clock -= interval;
        session_play_turn(s, app);
    }
}
