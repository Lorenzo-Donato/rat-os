/* The end of a match: what it is worth, and what is kept of it. */
#include <stdio.h>
#include <time.h>

#include "arena/rivals.h"
#include "battle/battles.h"
#include "battle/conquest.h"
#include "battle/difficulty.h"
#include "battle/matches.h"
#include "battle/run_script.h"
#include "core/i18n.h"
#include "guide/trail.h"
#include "progress/progress.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/session.h"
#include "scenes/arena/session_parts.h"
#include "story/story.h"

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

static void finish_against_version(ArenaSession *s, int mine, int theirs)
{
    const bool won = s->match.arena.outcome == OUTCOME_WON;
    const int old = s->battle.foe.index;
    session_say(s, tr(won ? S_BT_BEAT_VERSION : S_BT_LOST_VERSION), mine, theirs, old, old, old);
}

static void finish_chapter(ArenaSession *s, int chapter, int lead)
{
    const StoryDrama *drama = story_drama_at(chapter);
    if (s->match.arena.outcome == OUTCOME_WON) {
        story_record_win(story_progress(), chapter, s->match.arena.turn, lead);
        session_say(s, "%s", drama->win_next[i18n_lang()]);
    } else {
        session_say(s, "%s", drama->fail_next[i18n_lang()]);
    }
}

/* A record is of one program, on equal terms, against the foe that is set up. */
static bool counts_as_record(const ArenaSession *s)
{
    const Commander foe = battles()->foe;
    return !s->allied && s->match.start.setup.start[SIDE_COLONY].bytes == s->battle.setup.start[SIDE_COLONY].bytes &&
           foe.by == s->battle.foe.by && foe.index == s->battle.foe.index;
}

/* What the player's program leaves behind: the champion, the notes of who
 * it beat, a line in the list of matches and a version. */
static void keep_battle(ArenaSession *s, int mine, int theirs)
{
    const bool won = s->match.arena.outcome == OUTCOME_WON;
    if (session_solo(s)) {
        battle_record_solo(battles(), &s->match.arena);
    }
    if (won && !session_stale(s)) { /* what is in the editor is what fought */
        battle_crown(&s->project->wt);
    }
    if (won && s->battle.foe.by == BY_RIVAL && rival_notes(s->battle.foe.index, &s->project->wt)) {
        s->unsaved = !project_save(s->project);
    }
    note_match(s, s->battle.foe.by != BY_VERSION ? keep_version(s, mine, theirs) : 0);
}

/* The end of a battle that is not a run. */
static void finish_free(ArenaSession *s, int mine, int theirs)
{
    const Arena *a = &s->match.arena;
    const bool won = a->outcome == OUTCOME_WON;
    keep_battle(s, mine, theirs);
    if (a->outcome == OUTCOME_DRAW) {
        session_say(s, tr(S_EV_DRAW), mine, theirs);
    } else if (s->battle.foe.by == BY_VERSION) {
        finish_against_version(s, mine, theirs);
    } else if (story_active() >= 0) {
        finish_chapter(s, story_active(), mine - theirs);
    } else {
        const bool best = won && counts_as_record(s) && battle_record_win(battles(), a);
        session_say(s, tr(best ? S_BT_WON_BEST : won ? S_BT_WON : S_BT_LOST), mine, theirs);
    }
}

/* A battle's end: the record, and what the numbers say. */
static void finish_battle(ArenaSession *s, App *app)
{
    const Outcome end = s->match.arena.outcome;
    const int mine = arena_score(&s->match.arena, SIDE_COLONY);
    const int theirs = arena_score(&s->match.arena, SIDE_RIVAL);
    s->play.state = PLAY_PAUSED;
    beeper_play(&app->beeper, end == OUTCOME_WON ? BEEP_SEAL : end == OUTCOME_DRAW ? BEEP_CARD : BEEP_FAULT);
    if (desk_run(s)) {
        run_script_keep(&s->match, &s->rewind); /* for the bench: practice repeats just as well */
    }
    if (s->practice) {
        session_say(s, tr(end == OUTCOME_DRAW ? S_EV_DRAW : end == OUTCOME_WON ? S_RW_PRACTICE_WON : S_RW_PRACTICE_LOST), mine, theirs);
    } else if (desk_run(s)) {
        note_match(s, 0);
        finish_run(s, mine, theirs);
        if (end == OUTCOME_DRAW) session_say(s, tr(S_EV_DRAW), mine, theirs);
    } else {
        finish_free(s, mine, theirs);
    }
}

/* After a loss the idea of the activity shows by itself, and only the idea:
 * how to do it waits for the player to ask. */
static void offer_idea(ArenaSession *s)
{
    if (!s->hint_level && level_rules(level_now())->hints && !s->match.arena.run) {
        s->hint_level = HINT_CONCEPT;
        ladder_see(session_subject(s), HINT_CONCEPT);
    }
}

void session_finish_match(ArenaSession *s, App *app)
{
    if (session_battle(s)) {
        finish_battle(s, app);
        return;
    }
    bool won = s->match.arena.outcome == OUTCOME_WON;
    s->play.state = PLAY_PAUSED;
    beeper_play(&app->beeper, won ? BEEP_TICK : BEEP_FAULT);
    tutorial_event(&app->tutorial, won ? TE_FIELD_WON : TE_FIELD_LOST);
    int chap = story_active();
    if (!won) {
        offer_idea(s);
        if (chap >= 0) {
            session_say(s, "%s", story_drama_at(chap)->fail_next[i18n_lang()]);
            return;
        }
        if (s->match.arena.outcome == OUTCOME_LOST_TIME)
            session_say(s, tr(S_AR_MISSED), arena_progress(&s->match.arena), s->match.arena.goal);
        else session_say(s, "%s", tr(S_AR_R07_LOST));
        return;
    }
    if (chap >= 0) {
        story_record_win(story_progress(), chap, s->match.arena.turn, 0);
        session_say(s, "%s", story_drama_at(chap)->win_next[i18n_lang()]);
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
