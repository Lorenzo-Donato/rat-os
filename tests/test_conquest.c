/* Records, the conquest and the ally. */
#include "arena/match.h"
#include "arena/rivals.h"
#include "battle/battles.h"
#include "battle/conquest.h"
#include "battle/difficulty.h"
#include "core/files.h"
#include "core/saves.h"
#include "test.h"
#include "battle_tests.h"
#include "progress/save_files.h"

/* What a save keeps: the setup, the records, the champion; and foes
 * taken from another save. */
void test_battle_records(void)
{
    static BotProgram foe;
    Worktree wt;
    char path[SAVE_PATH_BYTES];
    CHECK(file_make_dir("battle_test_data") && saves_init("battle_test_data", "x", save_file_name));
    for (int i = 0; i < SAVE_SLOTS; i++) {
        saves_delete(i);
    }
    CHECK(saves_create(1, "Bia", 1) && save_file_path("arena-colonia.wt", path, sizeof path));
    wt_init(&wt);
    battle_starter_project(&wt);
    CHECK(wt_save(&wt, path));
    CHECK(saves_create(0, "Ana", 2));
    battles_forget();

    Battles *b = battles();
    CHECK(b->foe.by == BY_RIVAL && b->foe.index == 0);
    b->foe = commander_next(b->foe, -1, false); /* around, past the empty saves and the open one */
    CHECK(b->foe.by == BY_SAVE && b->foe.index == 1);
    CHECK(commander_build(b->foe, &foe));
    b->foe = commander_next(b->foe, 1, false);
    CHECK(b->foe.by == BY_RIVAL && b->foe.index == 0); /* no champion yet */

    arena_generate(&battle_world, &(BattleSetup){.size = 12}, 1);
    battle_world.colony[SIDE_COLONY].stored += 30 * IDLE_BYTES; /* in the nest, they count for less */
    CHECK(arena_score(&battle_world, SIDE_COLONY) - arena_score(&battle_world, SIDE_RIVAL) == 30);
    battle_world.colony[SIDE_COLONY].stats.gathered = 10;
    battle_world.colony[SIDE_COLONY].stats.steps = 500;
    CHECK(battle_record_win(b, &battle_world) && !battle_record_win(b, &battle_world));
    b->setup = (BattleSetup){.size = 64, .terrain = TERRAIN_RUINS, .faults = true};
    CHECK(!b->sealed && b->solo == 0);
    b->free = b->sealed = true;
    battle_world.outcome = OUTCOME_WON;
    battle_record_solo(b, &battle_world);
    battle_world.outcome = OUTCOME_LOST_RIVAL;
    battle_record_solo(b, &battle_world);
    battles_forget();
    b = battles();
    CHECK(b->sealed && b->solo == 2 && b->solo_wins == 1 && battle_next().sealed);
    b->free = false; /* a run is never sealed: it is written as it goes */
    CHECK(!battle_next().sealed);
    b->ally = (Commander){BY_RIVAL, 1}; /* the game's colonies can join a run, a finished program cannot */
    CHECK(battle_next().ally.by == BY_RIVAL && battle_next().ally.index == 1);
    b->ally = (Commander){BY_CHAMPION, 0};
    CHECK(battle_next().ally.by == BY_NOBODY);
    b->ally = (Commander){BY_RIVAL, 1};
    b->conquest = true;
    CHECK(battle_next().ally.by == BY_NOBODY);
    b->conquest = false;
    const int wins = b->run_wins;
    battle_world.outcome = OUTCOME_WON;
    battle_record_run(b, &battle_world, true);
    CHECK(b->run_wins == wins);
    battle_record_run(b, &battle_world, false);
    CHECK(b->run_wins == wins + 1);
    CHECK(b->best[0][0].wins == 2 && b->best[0][0].best_lead == 30 && b->best[0][0].best_cost == 50);
    CHECK(b->setup.size == 64 && b->setup.terrain == TERRAIN_RUINS && b->setup.faults);
    battle_crown(&wt);
    b->foe = (Commander){BY_CHAMPION, 0};
    CHECK(commander_build(b->foe, &foe));

    CHECK(rival_notes(2, &wt) && !rival_notes(2, &wt) && wt_read(&wt, "rivais/muralha.txt") != NULL);
    CHECK(bot_build(&foe, &wt)); /* reading material stays out of the build */

    bot_free(&foe);
    wt_free(&wt);
    saves_delete(0);
    saves_delete(1);
    battles_forget();
    CHECK(saves_init(NULL, "x", save_file_name) || !saves_enabled());
}

/* A colony keeps what it won, also on disk; the rival starts ahead. */
void test_conquest(void)
{
    CHECK(file_make_dir("battle_test_data") && saves_init("battle_test_data", "x", save_file_name) && saves_create(0, "Ana", 2));
    battles_forget();
    conquest_forget();
    for (int i = 0; i < sector_count(); i++) {
        const Sector *s = sector_at(i);
        arena_generate(&battle_world, &s->setup, s->seed);
        CHECK(s->rival < rival_count() && battle_world.w == s->setup.size);
        CHECK(battle_world.colony[SIDE_RIVAL].stored == 12 + s->setup.start[SIDE_RIVAL].bytes && battle_world.colony[SIDE_COLONY].stored == 12);
    }
    battles()->conquest = true;
    Battles next = battle_next();
    CHECK(next.setup.size == 12 && next.foe.by == BY_RIVAL && next.foe.index == 0 && next.setup.start[SIDE_COLONY].bytes == 0);

    arena_generate(&battle_world, &next.setup, next.seed);
    battle_world.outcome = OUTCOME_LOST_RIVAL;
    conquest_record(conquest(), &battle_world);
    CHECK(conquest()->held == 0 && conquest()->battles == 1 && conquest()->siege == 1);
    /* insisting wears the sector down, but not for a purist */
    Conquest c = {.held = 3};
    const HeadStart whole = sector_at(3)->setup.start[SIDE_RIVAL];
    CHECK(conquest_garrison(&c).bytes == whole.bytes && conquest_garrison(&c).techs == whole.techs);
    c.siege = 2;
    CHECK(conquest_garrison(&c).bytes == whole.bytes / 2 && conquest_battle(&c, battles()).setup.start[SIDE_RIVAL].bytes == whole.bytes / 2);
    c.siege = 9;
    CHECK(conquest_garrison(&c).bytes == 0 && conquest_garrison(&c).techs == 0);
    const Level level = level_now();
    level_set(LEVEL_PURIST);
    CHECK(conquest_garrison(&c).bytes == whole.bytes);
    level_set(level);
    battle_world.outcome = OUTCOME_WON;
    battle_world.colony[SIDE_COLONY].stored = 41;
    battle_world.colony[SIDE_COLONY].tech[TECH_TEETH] = true;
    conquest_record(conquest(), &battle_world);
    battles_save();
    battles_forget();
    conquest_forget();
    CHECK(battles()->conquest && conquest()->held == 1 && conquest()->bytes == 10 && conquest()->wins == 1 && conquest()->siege == 0);
    next = battle_next();
    arena_generate(&battle_world, &next.setup, next.seed);
    CHECK(battle_world.colony[SIDE_COLONY].stored == 22 && battle_world.colony[SIDE_COLONY].tech[TECH_TEETH] && !battle_world.colony[SIDE_RIVAL].tech[TECH_TEETH]);
    for (int i = 0; i < 2 * sector_count(); i++) {
        battle_world.outcome = OUTCOME_WON;
        conquest_record(conquest(), &battle_world);
    }
    CHECK(conquest()->held == sector_count() && conquest_sector(conquest()) == sector_count() - 1);
    saves_delete(0);
    battles_forget();
    conquest_forget();
    CHECK(saves_init(NULL, "x", save_file_name) || !saves_enabled());
}

/* Two programs in one colony: each runs its own rats, and only them. */
void test_allies(void)
{
    static BotProgram me;
    static BotProgram ally;
    static BotProgram foe;
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", "void on_turn_started(void) { if (look(my_x() + 1, my_y()) == FLOOR) { move(EAST); } }\n"
                           "void on_colony_turn(void) { share(0, shared(0) + 1); }");
    CHECK(bot_build(&me, &wt));
    wt_write(&wt, "bot.c", "void on_turn_started(void) { }\nvoid on_colony_turn(void) { share(1, shared(1) + 1); }");
    CHECK(bot_build(&ally, &wt) && bot_build(&foe, &wt));
    MatchStart start = {.setup = {.size = 12}, .seed = 5};
    const Programs p = {&me, &ally, &foe};
    match_restart(&battle_match, &start, 1);
    for (int i = 0; i < 10; i++) {
        match_play_turn(&battle_match, &p);
    }
    int mine = 0;
    int theirs = 0;
    for (int i = 0; i < battle_match.arena.unit_count; i++) {
        if (battle_match.arena.units[i].side == SIDE_COLONY) {
            CHECK(battle_match.reports[i].ally == (battle_match.arena.units[i].pilot == 1) && battle_match.reports[i].ran);
            mine += battle_match.arena.units[i].pilot == 0;
            theirs += battle_match.arena.units[i].pilot == 1;
        }
    }
    CHECK(mine == 2 && theirs == 1);
    CHECK(battle_match.arena.colony[SIDE_COLONY].shared[0] == 5 && battle_match.arena.colony[SIDE_COLONY].shared[1] == 5);
    match_state_at(&battle_match, 10, &battle_world);
    CHECK(arena_hash(&battle_world) == arena_hash(&battle_match.arena)); /* the replay needs no programs */
    bot_free(&me);
    bot_free(&ally);
    bot_free(&foe);
    wt_free(&wt);
}
