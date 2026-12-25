#include "test.h"

#include <stdio.h>
#include <string.h>

#include "arena/chronicle.h"
#include "arena/rewind.h"
#include "arena/rivals.h"
#include "arena/rules.h"
#include "arena/scenarios.h"
#include "core/i18n.h"
#include "battle/battles.h"
#include "core/history.h"
#include "progress/project.h"

/* Looking back: any turn comes out as it was, with the code that ran,
 * and the match may go on from there. */

static Match match; /* large */
static Match seen;
static Rewind rewinder;
static Chronicle story;
static BotProgram mine;
static BotProgram foe;

static void build(BotProgram *p, int program)
{
    Worktree wt;
    wt_init(&wt);
    program < 0 ? battle_starter_project(&wt) : rival_project(program, &wt);
    CHECK(bot_build(p, &wt));
    wt_free(&wt);
}

enum { SAMPLES = 6 };

/* What a turn was like, live. */
typedef struct {
    int turn;
    uint32_t hash;
    int steps;          /* of every rat */
    int line;           /* of the first rat's action */
    int32_t board;      /* what the colony had written in shared(1) */
    char vars[96];
} Sample;

static Sample sample(const Match *m)
{
    Sample s = {.turn = m->arena.turn, .hash = arena_hash(&m->arena), .line = m->reports[0].intent.line,
                .board = m->arena.colony[SIDE_COLONY].shared[1]};
    for (int i = 0; i < m->arena.unit_count; i++) {
        s.steps += m->reports[i].steps;
    }
    memcpy(s.vars, m->reports[0].seen, sizeof s.vars);
    return s;
}

static bool same(const Sample *a, const Sample *b)
{
    return a->turn == b->turn && a->hash == b->hash && a->steps == b->steps && a->line == b->line && a->board == b->board &&
           strcmp(a->vars, b->vars) == 0;
}

static void play(int turns)
{
    const Programs programs = {.colony = &mine, .rival = &foe};
    for (int i = 0; i < turns && match.arena.outcome == OUTCOME_RUNNING; i++) {
        rewind_note(&rewinder, &match, &programs);
        match_play_turn(&match, &programs);
        chronicle_note(&story, &match);
    }
}

static void open_match(int size)
{
    const RivalSlips slips = {.wrong = 10, .broken = 60, .turns = 4, .reaction = 5};
    match_restart(&match, &(MatchStart){.setup = {.size = size, .pace = PACE_NORMAL, .faults = true}, .seed = 4, .slips = slips}, 1);
    rewind_free(&rewinder);
    chronicle_start(&story, &match.arena);
}

static void test_rewind(void)
{
    static const int stops[SAMPLES] = {1, 20, 41, 63, 64, 90};
    Sample live[SAMPLES];
    const Programs programs = {.colony = &mine, .rival = &foe};
    rewind_init(&rewinder);
    build(&mine, 1);
    build(&foe, 3);
    open_match(32);
    for (int i = 0; i < SAMPLES; i++) {
        if (i == 3) {
            build(&mine, 2); /* the player wrote another program here */
        }
        play(stops[i] - match.arena.turn);
        live[i] = sample(&match);
    }
    CHECK(rewinder.take_count == 2);
    const uint32_t now = arena_hash(&match.arena);
    Intent last[ARENA_MAX_UNITS];
    memcpy(last, foe.last, sizeof last);

    rewind_enter(&rewinder, &programs);
    static const int tour[] = {5, 0, 3, 4, 2, 1, 5};
    for (int k = 0; k < 7; k++) {
        rewind_to(&rewinder, &match, stops[tour[k]], &programs, &seen);
        Sample s = sample(&seen);
        CHECK(same(&s, &live[tour[k]]));
        bool later = false;
        for (int i = 0; i < match_events_kept(&seen); i++) {
            later = later || match_event(&seen, i)->turn > seen.arena.turn;
        }
        CHECK(!later && match_events_kept(&seen) > 0);
    }
    rewind_to(&rewinder, &match, 0, &programs, &seen);
    CHECK(seen.arena.turn == 0 && !seen.reports[0].ran);
    rewind_leave(&rewinder, &programs);
    CHECK(arena_hash(&match.arena) == now && memcmp(last, foe.last, sizeof last) == 0);

    /* it goes on from there as if nobody had looked */
    play(10);
    const uint32_t later = arena_hash(&match.arena);
    match_state_at(&match, match.arena.turn, &seen.arena);
    CHECK(arena_hash(&seen.arena) == later);
}

/* From an earlier round, with other code: what came after is forgotten,
 * and the new past can be looked at too. */
static void test_take_up(void)
{
    const Programs programs = {.colony = &mine, .rival = &foe};
    const int at = match.arena.round_every;
    CHECK(at > 0 && match.arena.turn > at);
    rewind_enter(&rewinder, &programs);
    rewind_to(&rewinder, &match, at, &programs, &seen);
    match = seen;
    rewind_cut(&rewinder, at);
    chronicle_cut(&story, at);
    CHECK(story.last == at);
    build(&mine, 3);
    play(30);
    CHECK(match.arena.turn == at + 30 && story.last == at + 30);
    Sample live = sample(&match);
    match_state_at(&match, match.arena.turn, &seen.arena); /* the record is of one match */
    CHECK(arena_hash(&seen.arena) == live.hash);
    rewind_enter(&rewinder, &programs);
    rewind_to(&rewinder, &match, at - 3, &programs, &seen);
    rewind_to(&rewinder, &match, at + 30, &programs, &seen);
    Sample again = sample(&seen);
    CHECK(same(&again, &live));
    rewind_free(&rewinder);
    bot_free(&mine);
    bot_free(&foe);
}

/* A rehearsal has no program: what was recorded is enough. */
static void test_by_hand(void)
{
    match_restart(&match, &(MatchStart){.setup = {.size = 12}, .seed = 5}, 1);
    const int x = match.arena.units[0].x;
    for (int i = 0; i < 4; i++) {
        match_play_by_hand(&match, 0, (Intent){ACT_MOVE, i % 2 == 0 ? DIR_EAST : DIR_WEST, 0, 0});
    }
    rewind_to(&rewinder, &match, 1, &(Programs){NULL, NULL, NULL}, &seen);
    CHECK(seen.arena.turn == 1 && seen.arena.units[0].x == x + 1 && seen.from_x[0] == x);
}

/* --- the story ------------------------------------------------------------------- */

static void write_turn(int turn, int mine_now, int theirs)
{
    story.at[turn].side[SIDE_COLONY].score = mine_now;
    story.at[turn].side[SIDE_RIVAL].score = theirs;
    story.last = turn;
}

static void test_story(void)
{
    static const int leads[] = {0, 3, -2, 4, 5, 1, -1, -6, -9};
    memset(&story, 0, sizeof story);
    for (int t = 0; t < 9; t++) {
        write_turn(t, 20 + leads[t], 20);
    }
    CHECK(chronicle_turning(&story) == 6 && chronicle_lead(&story, 7) == -6);
    story.at[3].marks = MARK_LOSS;
    story.at[4].marks = MARK_BUILT; /* good news does not stop anyone */
    CHECK(chronicle_moment(&story, 0, 1) == 3 && chronicle_moment(&story, 3, 1) == 6 && chronicle_moment(&story, 6, 1) == 8);
    CHECK(chronicle_moment(&story, 8, 1) == 8 && chronicle_moment(&story, 8, -1) == 6 && chronicle_moment(&story, 3, -1) == 0);

    /* they produced more, and that weighs more than a crumb or two */
    story.at[8].side[SIDE_RIVAL].produced = 12;
    story.at[8].side[SIDE_COLONY].produced = 2;
    story.at[8].side[SIDE_RIVAL].gathered = 3;
    story.at[8].side[SIDE_COLONY].lost = 1;
    Reason r = chronicle_reason(&story, 4, 8);
    CHECK(!r.ahead && r.why == WHY_PRODUCED && r.mine == 2 && r.theirs == 12 && r.lead == -14);
    story.at[8].side[SIDE_COLONY].lost = 3;
    CHECK(chronicle_reason(&story, 4, 8).why == WHY_LOSSES);
    r = chronicle_reason(&story, 2, 4);
    CHECK(r.ahead && r.why == WHY_EVEN); /* ahead, and nothing that explains it */
    write_turn(9, 40, 20);
    CHECK(chronicle_turning(&story) == 0);
}

/* --- versions as foes ------------------------------------------------------------- */

static void test_old_selves(void)
{
    Versions *h = project_history(project_arena());
    Worktree wt;
    wt_init(&wt);
    history_free(h);
    battle_starter_project(&wt);
    const int first = history_add(h, &wt, "o começo", 10);
    wt_write(&wt, "bot.c", "void on_turn_started(void) { move(EAST); }");
    const int second = history_add_battle(h, &wt, "10 a 20 contra Muralha", 20);
    CHECK(first > 0 && second == first + 1);
    CHECK(history_same(history_find(h, second), &wt) && !history_same(history_find(h, first), &wt));

    const Commander newest = {BY_VERSION, second};
    char name[80];
    commander_name(newest, name, sizeof name);
    CHECK(commander_exists(newest) && strstr(name, "Muralha") != NULL && !commander_exists((Commander){BY_VERSION, 99}));
    CHECK(commander_build(newest, &foe) && strcmp(bot_source(&foe, "bot.c", &(int){0}), wt_read(&wt, "bot.c")) == 0);
    Commander c = commander_next(newest, 1, false);
    CHECK(c.by == BY_VERSION && c.index == first); /* newest first */
    CHECK(commander_next(c, 1, false).by != BY_VERSION);

    /* those of battles go before anything the player kept */
    for (int i = 0; i < HISTORY_MAX + 5; i++) {
        char text[80];
        snprintf(text, sizeof text, "void on_turn_started(void) { remember(0, %d); }", i);
        wt_write(&wt, "bot.c", text);
        CHECK(history_add_battle(h, &wt, "batalha", 30 + i) > 0);
    }
    CHECK(h->count == 1 + HISTORY_BATTLES && history_find(h, first) != NULL);
    for (int i = 0; i < HISTORY_MAX; i++) {
        char text[80];
        snprintf(text, sizeof text, "void on_turn_started(void) { remember(1, %d); }", i);
        wt_write(&wt, "bot.c", text);
        CHECK(history_add(h, &wt, "meu", 90 + i) > 0);
    }
    CHECK(h->count == HISTORY_MAX && !h->at[0].battle && !h->at[HISTORY_MAX - 1].battle);
    wt_write(&wt, "bot.c", "void on_turn_started(void) { }");
    CHECK(history_add_battle(h, &wt, "batalha", 200) == 0 && h->count == HISTORY_MAX);

    CHECK(history_save(h, "test-replay.hist"));
    static Versions again;
    history_init(&again);
    history_add_battle(h, &wt, "", 0);
    CHECK(history_load(&again, "test-replay.hist") && again.count == HISTORY_MAX);
    history_free(&again);
    remove("test-replay.hist");
    remove("test-replay.hist.bak");
    bot_free(&foe);
    wt_free(&wt);
    project_forget();
}

static void test_feedback(void)
{
    open_match(32);
    const Lang before = i18n_lang();
    static const Outcome outcomes[] = {OUTCOME_WON, OUTCOME_LOST_RIVAL, OUTCOME_DRAW};
    static const StrId labels[] = {S_RP_WIN, S_RP_LOSS, S_RP_DRAW};
    for (int lang = LANG_PT; lang <= LANG_EN; lang++) {
        i18n_set_lang((Lang)lang);
        for (int i = 0; i < 3; i++) {
            char line[160];
            match.arena.outcome = outcomes[i];
            feedback_result(&match.arena, line, sizeof line);
            CHECK(strstr(line, tr(labels[i])) == line && strstr(line, way_name(match.arena.way)));
        }
    }
    i18n_set_lang(before);
    match.arena.outcome = OUTCOME_RUNNING;
    match.arena.turn = 1;
    match.log.count = 0;
    match.arena.colony[0].visible[2][2] = false;
    arena_emit(&match.log, (ArenaEvent){.kind = EV_RUINED, .side = SIDE_RIVAL, .x = 2, .y = 2});
    arena_emit(&match.log, (ArenaEvent){.kind = EV_BUILT, .side = SIDE_COLONY});
    arena_emit(&match.log, (ArenaEvent){.kind = EV_REPAIRED, .side = SIDE_COLONY});
    chronicle_note(&story, &match);
    chronicle_note(&story, &match);
    BattleFeedback f = story.at[1].feedback;
    CHECK(f.built == 1 && f.repaired == 1 && f.highlight.kind == EV_BUILT);
    CHECK(feedback_rule(EV_RUINED).about == ABOUT_FIGHT && feedback_rule(EV_REPAIRED).tone == TONE_WARM);
    match.arena.turn++;
    match.log.count = 0;
    arena_emit(&match.log, (ArenaEvent){.kind = EV_RUINED, .side = SIDE_COLONY, .other = BUILD_TOWER});
    arena_emit(&match.log, (ArenaEvent){.kind = EV_RUINED, .side = SIDE_COLONY, .other = KIND_NONE});
    chronicle_note(&story, &match);
    f = story.at[2].feedback;
    CHECK(f.turn == 2 && f.ruined == 1 && f.highlight.other == KIND_NONE && f.built == 1);
    chronicle_cut(&story, 1);
    match.log.count = 0;
    arena_emit(&match.log, (ArenaEvent){.kind = EV_REINFORCED, .side = SIDE_COLONY});
    chronicle_note(&story, &match);
    f = story.at[2].feedback;
    CHECK(f.turn == 1 && !f.ruined && f.reinforced == 1 && f.repaired == 1);
}

void test_replay(void)
{
    test_feedback();
    test_rewind();
    test_take_up();
    test_by_hand();
    test_story();
    test_old_selves();
}
