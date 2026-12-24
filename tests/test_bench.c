#include "test.h"

#include <string.h>

#include "arena/rivals.h"
#include "core/bench.h"
#include "core/files.h"
#include "core/matches.h"
#include "core/saves.h"

/* Two programs side by side on many maps, and the story of the matches. */

static Bench bench; /* large */

static const char better[] =
    "void on_turn_started(void) {\n"
    "    if (stored() > 0 && my_id() > 0) { stay(); }\n"
    "}\n";

static void test_luck(void)
{
    /* what the sign test says is in any table */
    static const struct { int now, other, luck; } known[] = {{5, 5, 100}, {8, 0, 1}, {0, 8, 1}, {6, 2, 29}, {12, 4, 8}, {13, 3, 3}, {1, 0, 100}};
    for (int k = 0; k < (int)(sizeof known / sizeof known[0]); k++) {
        memset(&bench, 0, sizeof bench);
        bench.now = (known[k].now + known[k].other + 1) * BENCH_SIDES; /* and one tie */
        for (int i = 0; i < known[k].now; i++) {
            bench.at[i][BENCH_NOW].mine = 10;
        }
        for (int i = 0; i < known[k].other; i++) {
            bench.at[known[k].now + i][BENCH_OTHER].mine = 3;
        }
        const BenchDuel d = bench_duel(&bench);
        CHECK(d.now == known[k].now && d.other == known[k].other && d.same == 1 && d.luck == known[k].luck);
    }
    memset(&bench, 0, sizeof bench);
    CHECK(bench_duel(&bench).luck == 100 && bench_sum(&bench, BENCH_NOW).games == 0);
}

static void play_out(void)
{
    int guard = 0;
    while (bench_step(&bench, 100) && guard++ < 1000) {
    }
    CHECK(bench_pairs(&bench) == bench.maps && bench.match == NULL);
}

static void test_games(void)
{
    const Battles b = {.setup = {.size = 12, .pace = PACE_NORMAL}, .seed = 5, .ally = {BY_NOBODY, 0}, .free = true};
    const Commander first = {BY_NOBODY, 0};
    Worktree wt;
    wt_init(&wt);
    battle_starter_project(&wt);
    /* the same program twice: nobody brings anything from a game to the next */
    CHECK(bench_start(&bench, &b, &wt, first, 4));
    play_out();
    BenchDuel d = bench_duel(&bench);
    CHECK(d.same == 4 && d.luck == 100 && bench_parting(&bench, 0) == 0 && bench_seed(&bench, 3) == 8);
    const BenchSum twice = bench_sum(&bench, BENCH_OTHER);
    CHECK(memcmp(&twice, &(BenchSum){0}, sizeof twice) != 0 && twice.worst <= twice.middle && twice.middle <= twice.best && twice.cost > 0);
    /* and the game of the bench is the one that is played */
    static Match match;
    static BotProgram bot;
    static BotProgram foe;
    const MatchStart start = battle_start(&b, 5);
    CHECK(bot_build(&bot, &wt) && commander_build(b.foe, &foe));
    match_restart(&match, &start, 0);
    while (match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &(Programs){.colony = &bot, .rival = &foe});
    }
    CHECK(arena_score(&match.arena, SIDE_COLONY) == bench.at[0][BENCH_NOW].mine && match.arena.turn == bench.at[0][BENCH_NOW].turns);
    /* one that does nothing is told from it */
    CHECK(wt_write(&wt, "bot.c", better) == WT_OK);
    CHECK(bench_start(&bench, &b, &wt, first, 8));
    play_out();
    d = bench_duel(&bench);
    /* the rival may close one map so early that the idle colony is less behind */
    CHECK(d.other == 7 && d.now == 1 && d.luck == 8 && bench_sum(&bench, BENCH_NOW).mean < bench_sum(&bench, BENCH_OTHER).mean);
    CHECK(bench_parting(&bench, 0) > 0 && bench_sum(&bench, BENCH_NOW).wasted == 0);
    /* what does not build is said, and which of the two */
    CHECK(wt_write(&wt, "bot.c", "void on_turn_started(void) { x }\n") == WT_OK);
    CHECK(!bench_start(&bench, &b, &wt, first, 4) && bench.broken[BENCH_NOW] && !bench.broken[BENCH_OTHER] && !bench_step(&bench, 1));
    /* a whole run, with a card each round */
    CHECK(wt_write(&wt, "bot.c", better) == WT_OK);
    const Battles run = {.setup = {.size = 12, .pace = PACE_NORMAL, .run = true, .luck = 9},
                         .seed = 7, .foe = {BY_RIVAL, 0}, .ally = {BY_NOBODY, 0}};
    CHECK(bench_start(&bench, &run, &wt, first, 2));
    play_out();
    CHECK(bench_pairs(&bench) == 2 && bench.at[0][BENCH_NOW].turns > 0 &&
          bench.at[0][BENCH_NOW].outcome != OUTCOME_RUNNING && bench.at[1][BENCH_OTHER].turns > 0);
    bench_free(&bench);
    bot_free(&bot);
    bot_free(&foe);
    wt_free(&wt);
}

static void test_story(void)
{
    char path[SAVE_PATH_BYTES];
    CHECK(file_make_dir("bench_test_data") && saves_init("bench_test_data", "x"));
    saves_delete(0); /* of a run that stopped halfway */
    CHECK(saves_create(0, "Ana", 2));
    matches_forget();
    CHECK(matches()->count == 0);
    for (int i = 0; i < MATCHES_KEPT + 3; i++) {
        MatchNote m = {.when = 1000 + i, .mode = MATCH_SOLO, .foe = "Visita: zé da silva", .size = 12, .seed = 9, .won = i % 2 == 0, .draw = i == 3,
                       .mine = i, .theirs = 5, .turns = 150, .wasted = 30, .cost = 400, .version = i};
        matches_add(&m);
    }
    matches_forget();
    const Matches *m = matches();
    CHECK(m->count == MATCHES_KEPT && m->at[0].when == 1003 && m->at[MATCHES_KEPT - 1].version == MATCHES_KEPT + 2);
    CHECK(m->at[0].draw && !m->at[0].won && !m->at[1].draw && !m->at[2].draw);
    CHECK(strcmp(m->at[0].foe, "Visita: zé da silva") == 0 && m->at[0].mode == MATCH_SOLO && m->at[1].won && m->at[0].wasted == 30);
    MatchNote game = {.mode = MATCH_FREE, .rival_id = 2, .size = 32, .reward = 0, .lineage = 3, .foe = "Coletora"};
    CHECK(matches_lesson(matches(), 2, 32) == 0);
    matches_add(&game);
    matches_forget();
    CHECK(matches_lesson(matches(), 2, 32) == 13);
    CHECK(matches_lesson(matches(), 1, 32) == 0 && matches_lesson(matches(), 2, 12) == 0);
    game.opening = 1;
    matches_add(&game);
    CHECK(matches_lesson(matches(), 2, 32) == 14);
    game.opening = 2;
    game.reward = 2;
    matches_add(&game);
    matches_forget();
    CHECK(matches_lesson(matches(), 2, 32) == 14);
    CHECK(matches()->at[MATCHES_KEPT-1].reward == 2);
    /* a line that makes no sense does not take the others with it */
    CHECK(save_file_path("partidas.dat", path, sizeof path) && file_write_record(path, "abc\n1 9 12 1 1 1 1 1 1 1 1 x\n7 0 12 1 1 50 40 200 20 300 2 Enxame\n"));
    matches_forget();
    CHECK(matches()->count == 1 && strcmp(matches()->at[0].foe, "Enxame") == 0);
    CHECK(file_write_record(path, "v2 7 2 12 1 1 50 40 200 20 300 2 Enxame\nv3 1 9 9 9 7 2 12 1 1 50 40 200 20 300 2 bad\n"));
    matches_forget();
    CHECK(matches()->count == 1 && matches()->at[0].rival_id == 0);
    /* a deleted save takes its story with it */
    CHECK(saves_delete(0) && !file_exists(path) && saves_create(0, "Bia", 2));
    matches_forget();
    CHECK(matches()->count == 0);
    saves_delete(0);
    matches_forget();
    CHECK(saves_init(NULL, "x") || !saves_enabled());
}

void test_bench(void)
{
    test_luck();
    test_games();
    test_story();
}
