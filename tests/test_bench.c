#include "test.h"

#include <string.h>

#include "arena/rivals.h"
#include "arena/run_code.h"
#include "battle/bench.h"
#include "battle/difficulty.h"
#include "battle/matches.h"
#include "core/files.h"
#include "core/saves.h"
#include "progress/save_files.h"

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

/* A run played by hand of another colony's, its code written again each
 * round, and kept. */
static void play_run(Match *m, int size, uint32_t seed, int like)
{
    static BotProgram bot, foe;
    static Rewind past;
    const MatchStart start = {.setup = {.size = size, .run = true, .luck = 4}, .seed = seed, .slips = level_rules(LEVEL_INTERMEDIATE)->slips, .rival = 1};
    bot_free(&bot);
    bot_free(&foe);
    rewind_init(&past);
    match_restart(m, &start, 0);
    const Programs programs = {.colony = &bot, .rival = &foe};
    CHECK(commander_build((Commander){BY_RIVAL, 1}, &foe));
    while (m->arena.outcome == OUTCOME_RUNNING) {
        match_pick(m, run_rival_card(like, &m->arena, SIDE_COLONY));
        run_rival_adapt(&bot, like, &m->arena, SIDE_COLONY, m->arena.turn % m->arena.round_every > 5);
        CHECK(m->arena.turn > 0 || !run_script_keep(m, &past)); /* it is not over */
        rewind_note(&past, m, &programs);
        match_play_turn(m, &programs);
    }
    CHECK(past.take_count >= 5 && run_script_keep(m, &past));
    rewind_free(&past);
    bot_free(&bot);
    bot_free(&foe);
}

static void rules_of_rounds(const MatchStart *start, const RunScript *s, Task out[RUN_ROUNDS])
{
    static Match m;
    match_restart(&m, start, 0);
    for (int r = 0; r < RUN_ROUNDS; r++) {
        m.arena.round = r;
        if (r > 0) {
            m.arena.luck = s->luck[r - 1];
            run_round(&m.arena);
        }
        out[r] = m.arena.task;
    }
}

static void test_runs(void)
{
    static Match first, last;
    static RunScript s;
    static Task here[RUN_ROUNDS], there[RUN_ROUNDS];
    char path[SAVE_PATH_BYTES];
    CHECK(file_make_dir("bench_test_data") && saves_init("bench_test_data", "x", save_file_name));
    saves_delete(0);
    CHECK(saves_create(0, "Ana", 2));
    run_script_init(&s);
    CHECK(!bench_start_run(&bench, RUN_ONCE, 2) && bench.broken[BENCH_NOW] && !bench_step(&bench, 1));
    play_run(&first, 12, 21, 2);
    CHECK(bench_start_run(&bench, RUN_ONCE, 2) && !run_script_load(&s, SCRIPT_BEFORE));
    play_out();
    /* on its own map it is the run that was played, to the point */
    CHECK(bench.at[0][BENCH_NOW].mine == arena_score(&first.arena, SIDE_COLONY) && bench.at[0][BENCH_NOW].theirs == arena_score(&first.arena, SIDE_RIVAL));
    CHECK(bench.at[0][BENCH_NOW].turns == first.arena.turn && bench_seed(&bench, 0) == 21);
    /* the code of one round only is the same in that round, and then not */
    CHECK(bench_parting(&bench, 0) > first.arena.round_every || first.arena.turn <= first.arena.round_every);
    CHECK(bench_duel(&bench).same < 2);
    /* there is no run before it */
    CHECK(!bench_start_run(&bench, RUN_BEFORE, 2) && !bench.broken[BENCH_NOW] && bench.broken[BENCH_OTHER]);
    play_run(&last, 12, 22, 3);
    CHECK(bench_start_run(&bench, RUN_BEFORE, 2));
    play_out();
    CHECK(bench.at[0][BENCH_NOW].mine == arena_score(&last.arena, SIDE_COLONY) && bench_seed(&bench, 0) == 22);
    /* one kept when there were six kinds of task draws from those six, beside one of nine */
    CHECK(bench_start_run(&bench, RUN_BEFORE, 1) && !bench.match->start.setup.six_kinds);
    bench.script[BENCH_OTHER].start.setup.six_kinds = true;
    while (bench.now == 0 && bench_step(&bench, 1)) {
    }
    CHECK(bench.now == 1 && bench.match != NULL && bench.match->start.setup.six_kinds);
    /* on another map, the same tasks and other places */
    CHECK(run_script_load(&s, SCRIPT_BEFORE) && s.start.seed == 21 && memcmp(s.took, first.arena.colony[SIDE_COLONY].run.took, sizeof s.took) == 0);
    const MatchStart same = run_script_start(&s, 21);
    CHECK(same.setup.luck == s.start.setup.luck);
    rules_of_rounds(&same, &s, here);
    int moved = 0;
    for (uint32_t seed = 30; seed < 40; seed++) {
        const MatchStart other = run_script_start(&s, seed);
        rules_of_rounds(&other, &s, there);
        for (int r = 0; r < RUN_ROUNDS; r++) {
            CHECK(there[r].kind == here[r].kind && there[r].want == here[r].want && there[r].first == here[r].first && there[r].every == here[r].every);
            moved += memcmp(there[r].x, here[r].x, sizeof here[r].x) != 0;
        }
    }
    CHECK(moved > 0);
    /* rounds of another length do not compare */
    play_run(&last, 32, 23, 3);
    CHECK(!bench_start_run(&bench, RUN_BEFORE, 1) && bench.broken[BENCH_OTHER] && bench_start_run(&bench, RUN_ONCE, 1));
    /* a file that is not whole is no run, nor does one driven by hand stay */
    first.by_hand = true;
    CHECK(!run_script_keep(&first, &s.code));
    CHECK(save_file_path("run-anterior.dat", path, sizeof path));
    file_remove_all(path);
    CHECK(file_write_record(path, "match 5 nothing\ntakes 1\n") && !run_script_load(&s, SCRIPT_BEFORE) && s.code.take_count == 0);
    /* and a deleted save takes them with it */
    CHECK(saves_delete(0) && !file_exists(path) && saves_create(0, "Bia", 2));
    CHECK(!run_script_load(&s, SCRIPT_LAST) && saves_delete(0));
    run_script_free(&s);
    bench_free(&bench);
}

static void test_story(void)
{
    char path[SAVE_PATH_BYTES];
    CHECK(file_make_dir("bench_test_data") && saves_init("bench_test_data", "x", save_file_name));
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
    CHECK(saves_init(NULL, "x", save_file_name) || !saves_enabled());
}

void test_bench(void)
{
    test_luck();
    test_games();
    test_runs();
    test_story();
}
