#include "scenes/arena/session.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "arena/fields.h"
#include "arena/scenarios.h"
#include "battle/battles.h"
#include "battle/bench.h"
#include "battle/conquest.h"
#include "battle/matches.h"
#include "core/i18n.h"
#include "progress/progress.h"
#include "scenes/arena/run_keep.h"
#include "story/story.h"

#define STOP_USUAL (STOP_DAMAGE | STOP_ENEMY | STOP_ERROR)
/* in a battle there are enemies all the time: it flows, and waits for
 * the player only when the map turns or the code breaks */
#define STOP_BATTLE (STOP_ERROR | STOP_SLIP)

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

Subject session_subject(const ArenaSession *s)
{
    const int chapter = story_active();
    return chapter >= 0 ? (Subject){ACTIVITY_CHAPTER, chapter} : (Subject){ACTIVITY_FIELD, s->field};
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
    s->play.state = PLAY_PAUSED;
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
