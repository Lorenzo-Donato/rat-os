#include "test.h"

#include <string.h>

#include "arena/match.h"
#include "arena/rewind.h"
#include "arena/rivals.h"
#include "arena/rules.h"
#include "arena/run_code.h"
#include "core/difficulty.h"
#include "core/i18n.h"

/* A run: what the colony may say, the cards, the tasks, the C it hands
 * over, and that all of it comes out the same when looked back at. */

static Match match; /* large */
static Match seen;
static Arena world;
static BotProgram bot;
static BotProgram foe;
static char text[WT_FILE_MAX];

#define FITS 60 /* columns, of the 64 the Arena shows */
#define EVERY_MODULE (~MODULE_BIT(MOD_NONE))

static MatchStart start_of(int size, Terrain terrain, uint32_t seed, int rival)
{
    return (MatchStart){.setup = {.size = size, .terrain = terrain, .run = true, .luck = seed}, .seed = seed,
                        .slips = level_rules(LEVEL_INTERMEDIATE)->slips, .rival = rival};
}

/* The starter with one more file, for a colony without any module. */
static bool builds_with(const char *path, const char *code, unsigned locked)
{
    Worktree wt;
    wt_init(&wt);
    run_starter_project(&wt);
    CHECK(wt_write(&wt, path, code) == WT_OK);
    bot.locked = locked;
    const bool ok = bot_build(&bot, &wt);
    wt_free(&wt);
    return ok;
}

static void test_words(void)
{
    const unsigned all = EVERY_MODULE;
    char words[400];
    CHECK(builds_with("mais.c", "int more(void) { return stock(WOOD); }\n", all));
    for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) {
        CHECK(module_words((Module)m, words, sizeof words) > 0 && strlen(words) + 1 < sizeof words);
        module_code((Module)m, CODE_WHOLE, text, sizeof text);
        CHECK(builds_with(module_file((Module)m), text, all & ~MODULE_BIT(m)));
        CHECK(!builds_with(module_file((Module)m), text, all));
        CHECK(strstr(bot.result.diag.msg, module_name((Module)m)) != NULL);
    }
    CHECK(module_of_word("craft") == MOD_WORKSHOP && module_of_word("move") == MOD_NONE && module_of_word("FARM") == MOD_NONE);
}

/* Columns, with a letter of two bytes counting as one. */
static int widest(const char *code)
{
    int most = 0;
    int here = 0;
    for (const char *p = code; *p != 0; p++) {
        here = *p == '\n' ? 0 : here + (((unsigned char)*p & 0xC0) != 0x80);
        most = here > most ? here : most;
    }
    return most;
}

static void test_code(void)
{
    static const char *const files[] = {"bot.c", "lib.h", "lib.c", "obras.c"};
    for (int i = 0; i < 4; i++) {
        CHECK(run_starter_file(files[i]) != NULL && widest(run_starter_file(files[i])) <= FITS);
    }
    CHECK(run_starter_file(RUN_TASK_FILE) == NULL);
    for (int help = CODE_WHOLE; help <= CODE_BARE; help++) {
        for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) {
            module_code((Module)m, (CodeHelp)help, text, sizeof text);
            CHECK(widest(text) <= FITS);
            CHECK(builds_with(module_file((Module)m), text, 0));
        }
        for (uint32_t seed = 1; seed <= 12; seed++) {
            const MatchStart s = start_of(12, TERRAIN_PLAIN, seed, 0);
            arena_generate(&world, &s.setup, s.seed);
            for (world.round = 0; world.round < RUN_ROUNDS; world.round++) {
                task_draw(&world);
                task_code(&world, SIDE_COLONY, (CodeHelp)help, text, sizeof text);
                CHECK(widest(text) <= FITS);
                CHECK(builds_with(RUN_TASK_FILE, text, EVERY_MODULE));
                CHECK(help == CODE_WHOLE || strstr(text, "TODO") != NULL);
            }
        }
    }
}

static void test_cards(void)
{
    const MatchStart s = start_of(12, TERRAIN_PLAIN, 5, 2);
    match_restart(&match, &s, 0);
    Arena *a = &match.arena;
    CHECK(a->run && a->max_turns == RUN_ROUNDS * a->round_every && !run_offered(a, SIDE_COLONY));
    CHECK(!match_pick(&match, 1));
    bot_init(&bot);
    bot_init(&foe);
    CHECK(builds_with("vazio.c", "\n", EVERY_MODULE));
    const Programs programs = {.colony = &bot, .rival = &foe};
    while (a->turn < a->round_every) {
        match_play_turn(&match, &programs);
    }
    CHECK(run_offered(a, SIDE_COLONY) && run_offered(a, SIDE_RIVAL));
    /* the last task was not solved: a card less, and no such card */
    const RunSide *us = &a->colony[SIDE_COLONY].run;
    CHECK(us->rounds == 0 && us->offer[0] != MOD_NONE && us->offer[RUN_CARDS - 1] == MOD_NONE);
    CHECK(!match_pick(&match, RUN_CARDS) && !match_pick(&match, 0) && !match_pick(&match, CARD_BYTES + 1));
    const Module wanted = (Module)us->offer[1];
    const int stored = a->colony[SIDE_COLONY].stored;
    CHECK(match_pick(&match, 2));
    CHECK(module_owned(a, SIDE_COLONY, wanted) && us->took[1] == (int)wanted && !run_offered(a, SIDE_COLONY));
    CHECK(a->colony[SIDE_COLONY].stored == stored + module_kit(wanted)->of[MAT_BYTES]);
    CHECK(a->colony[SIDE_RIVAL].run.took[1] != MOD_NONE && !run_offered(a, SIDE_RIVAL));
    CHECK((bot_locks(a, SIDE_COLONY) & MODULE_BIT(wanted)) == 0);
    /* whoever does not choose gets the bytes */
    while (a->turn < 2 * a->round_every) {
        match_play_turn(&match, &programs);
    }
    CHECK(run_offered(a, SIDE_COLONY));
    match_play_turn(&match, &programs);
    CHECK(!run_offered(a, SIDE_COLONY) && us->took[2] == MOD_NONE && match.inputs[a->turn - 1].pick[SIDE_COLONY] == CARD_BYTES);
}

/* What a colony without the module asks for is refused, whoever asks. */
static void test_rules(void)
{
    static TurnInput in;
    static ArenaLog log;
    const MatchStart s = start_of(12, TERRAIN_PLAIN, 3, 0);
    arena_generate(&world, &s.setup, s.seed);
    world.colony[SIDE_COLONY].stored = 100;
    memset(&in, 0, sizeof in);
    in.orders[SIDE_COLONY].recruit = UNIT_SOLDIER;
    const int before = arena_population(&world, SIDE_COLONY);
    arena_resolve_turn(&world, &in, &log);
    CHECK(arena_population(&world, SIDE_COLONY) == before && world.colony[SIDE_COLONY].stored == 100);
    world.colony[SIDE_COLONY].run.modules = MODULE_BIT(MOD_BARRACKS);
    in.orders[SIDE_COLONY].recruit = UNIT_WORKER;
    arena_resolve_turn(&world, &in, &log);
    CHECK(arena_population(&world, SIDE_COLONY) == before + 1);
}

/* A run played by someone who writes everything, and looked back at. */
static void test_whole_run(void)
{
    static Rewind back;
    static uint32_t hashes[MATCH_MAX_TURNS + 1];
    int solved = 0;
    rewind_init(&back);
    for (uint32_t seed = 1; seed <= 6; seed++) {
        const MatchStart s = start_of(12, TERRAIN_PLAIN, seed, (int)seed % rival_count());
        bot_free(&bot);
        bot_free(&foe);
        match_restart(&match, &s, 0);
        rewind_free(&back);
        Arena *a = &match.arena;
        const Programs programs = {.colony = &bot, .rival = &foe};
        while (a->outcome == OUTCOME_RUNNING) {
            match_pick(&match, run_rival_card(1, a, SIDE_COLONY));
            run_rival_adapt(&bot, 1, a, SIDE_COLONY, true);
            CHECK(bot.ok);
            rewind_note(&back, &match, &programs);
            match_play_turn(&match, &programs);
            hashes[a->turn] = arena_hash(a);
        }
        solved += a->colony[SIDE_COLONY].run.seals;
        for (int t = 7; t <= a->turn; t += 31) {
            match_state_at(&match, t, &world);
            CHECK(arena_hash(&world) == hashes[t]);
            rewind_to(&back, &match, t, &programs, &seen);
            CHECK(arena_hash(&seen.arena) == hashes[t]);
        }
        /* back to the start of a round, the cards are on the table again */
        const int round = 2 * a->round_every;
        rewind_to(&back, &match, round, &programs, &seen);
        CHECK(run_offered(&seen.arena, SIDE_COLONY));
        match_forget_picks(&seen, round);
        CHECK(match_pick(&seen, CARD_BYTES) && seen.arena.colony[SIDE_COLONY].run.took[2] == MOD_NONE);
    }
    CHECK(solved >= 15); /* of 30: the tasks can be done */
    rewind_free(&back);
}

void test_run(void)
{
    bot_init(&bot);
    bot_init(&foe);
    test_words();
    test_code();
    test_cards();
    test_rules();
    test_whole_run();
    bot_free(&bot);
    bot_free(&foe);
}
