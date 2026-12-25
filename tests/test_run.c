#include "test.h"

#include <string.h>

#include "arena/match.h"
#include "arena/match_save.h"
#include "arena/reactions.h"
#include "arena/rewind.h"
#include "arena/rivals.h"
#include "arena/rules.h"
#include "arena/run_code.h"
#include "arena/run_files.h"
#include "battle/difficulty.h"
#include "core/i18n.h"
#include "guide/live_code.h"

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

/* The code without what its comments say. */
static void bare(const char *code, char *out)
{
    while (*code != 0) {
        if (strncmp(code, "//", 2) == 0) {
            code += strcspn(code, "\n");
        } else {
            *out++ = *code++;
        }
    }
    *out = 0;
}

static bool ascii(const char *s)
{
    while (*s != 0 && (unsigned char)*s < 0x80 && (unsigned char)*s > 3) {
        s++;
    }
    return *s == 0;
}

/* One program in two languages: only the comments differ, and nobody who
 * plays in English meets a word of Portuguese. */
static void check_languages(void (*make)(int which, char *out, size_t size), int count)
{
    static char pt[WT_FILE_MAX], en[WT_FILE_MAX], pt_code[WT_FILE_MAX], en_code[WT_FILE_MAX];
    for (int i = 0; i < count; i++) {
        i18n_set_lang(LANG_PT);
        make(i, pt, sizeof pt);
        i18n_set_lang(LANG_EN);
        make(i, en, sizeof en);
        CHECK(widest(en) <= FITS && ascii(en));
        /* the same number of lines of code, and the same code */
        bare(pt, pt_code);
        bare(en, en_code);
        char *a = strtok(pt_code, " \n");
        static char joined[2][WT_FILE_MAX];
        joined[0][0] = joined[1][0] = 0;
        for (; a != NULL; a = strtok(NULL, " \n")) strcat(joined[0], a);
        for (a = strtok(en_code, " \n"); a != NULL; a = strtok(NULL, " \n")) strcat(joined[1], a);
        CHECK(joined[0][0] != 0 && strcmp(joined[0], joined[1]) == 0);
        i18n_set_lang(LANG_PT);
    }
}

static void make_starter(int which, char *out, size_t size)
{
    static const char *const files[] = {"bot.c", "lib.h", "lib.c", "obras.c"};
    snprintf(out, size, "%s", run_starter_file(files[which]));
}

static void make_module(int which, char *out, size_t size)
{
    const int modules = MOD_COUNT - 1;
    module_code((Module)(which % modules + 1), (CodeHelp)(which / modules), out, size);
}

static void make_task(int which, char *out, size_t size)
{
    const MatchStart s = start_of(12, TERRAIN_PLAIN, (uint32_t)(which / 25 + 1), 0);
    arena_generate(&world, &s.setup, s.seed);
    world.round = which % RUN_ROUNDS;
    task_draw(&world);
    task_code(&world, SIDE_COLONY, (CodeHelp)(which / RUN_ROUNDS % 5), out, size);
}

static void test_languages(void)
{
    Worktree wt;
    RunFiles got;
    check_languages(make_starter, 4);
    check_languages(make_module, (MOD_COUNT - 1) * 5);
    check_languages(make_task, 200);
    /* changing it in the middle of a round shelves nothing */
    const MatchStart s = start_of(12, TERRAIN_PLAIN, 5, 2);
    arena_generate(&world, &s.setup, s.seed);
    world.colony[SIDE_COLONY].run.modules = MODULE_BIT(MOD_WALLS);
    wt_init(&wt);
    run_starter_project(&wt);
    CHECK(run_files_sync(&wt, &world, CODE_GAPS, &got));
    const int files = wt.count;
    i18n_set_lang(LANG_EN);
    CHECK(run_files_sync(&wt, &world, CODE_GAPS, &got) && got.opened[0][0] == 0 && wt.count == files);
    /* nobody touched the module: it goes without a copy */
    world.colony[SIDE_COLONY].run.modules = 0;
    CHECK(run_files_sync(&wt, &world, CODE_GAPS, &got) && wt.count == files - 1);
    /* and a new run begins in the new language, but for what was written */
    CHECK(wt_write(&wt, "lib.h", "// meu\n") == WT_OK);
    run_files_unlock(&wt, &world, &got);
    CHECK(strstr(wt_read(&wt, "bot.c"), "Your colony") != NULL && strcmp(wt_read(&wt, "lib.h"), "// meu\n") == 0);
    i18n_set_lang(LANG_PT);
    wt_free(&wt);
}

static void test_cards(void)
{
    const MatchStart s = start_of(12, TERRAIN_PLAIN, 5, 2);
    match_restart(&match, &s, 0);
    Arena *a = &match.arena;
    CHECK(a->run && a->max_turns == RUN_ROUNDS * a->round_every && !run_offered(a, SIDE_COLONY));
    CHECK(!match_pick(&match, 1));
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

/* One body to a cell, always, and never inside something. */
static bool apart(const Arena *a)
{
    bool taken[ARENA_MAX_H][ARENA_MAX_W] = {{false}};
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (!u->alive) {
            continue;
        }
        if (taken[u->y][u->x] || a->tile[u->y][u->x] != TILE_FLOOR) {
            return false;
        }
        taken[u->y][u->x] = true;
    }
    return true;
}

static void test_apart(void)
{
    static const uint32_t seeds[] = {1, 2, 3, 13, 16}; /* some close the holes the bugs come from */
    for (int k = 0; k < 10; k++) {
        const uint32_t seed = seeds[k / 2];
        const MatchStart s = start_of(k % 2 == 0 ? 12 : 24, (Terrain)(seed % 3), seed, (int)seed % rival_count());
        bot_free(&bot);
        bot_free(&foe);
        match_restart(&match, &s, 0);
        const Programs programs = {.colony = &bot, .rival = &foe};
        bool good = true;
        while (match.arena.outcome == OUTCOME_RUNNING) {
            match_pick(&match, run_rival_card(1, &match.arena, SIDE_COLONY));
            run_rival_adapt(&bot, 1, &match.arena, SIDE_COLONY, PART_SOLVES);
            match_play_turn(&match, &programs);
            good = good && apart(&match.arena);
        }
        CHECK(good);
    }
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
            run_rival_adapt(&bot, 1, a, SIDE_COLONY, PART_SOLVES);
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

static bool shelved(const Worktree *wt, const char *name)
{
    char path[WT_PATH_BYTES];
    snprintf(path, sizeof path, RUN_SHELF "/%s", name);
    return wt_read(wt, path) != NULL;
}

/* A file of the run still has a TODO with the code as it came. */
static bool asks_still(const Arena *a, const char *code, CodeHelp help, const char *file)
{
    static char given[LANG_COUNT][WT_FILE_MAX + 1];
    Todo todos[TODO_MOST];
    LiveCode live = {.text = code};
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        CHECK(run_file_given(a, help, file, (Lang)lang, given[lang], sizeof given[lang]));
        live.starter[lang] = given[lang];
    }
    return live_open(todos, live_todos(&live, todos)) != NULL;
}

/* Written, though the comment stayed; and a TODO of the player is theirs. */
static void test_task_written(const Arena *a, const char *given)
{
    static char mine[WT_FILE_MAX + 1];
    const char *todo = strstr(given, "// TODO");
    CHECK(todo != NULL);
    const char *under = todo;
    while (strncmp(under + strspn(under, " "), "//", 2) == 0) {
        under = strchr(under, '\n') + 1;
    }
    snprintf(mine, sizeof mine, "%.*s    int mine = 1;\n%s", (int)(under - given), given, under);
    CHECK(!asks_still(a, mine, CODE_GAPS, RUN_TASK_FILE));
    CHECK(!asks_still(a, "// TODO: uma ideia minha\nvoid on_task(void) { stay(); }\n", CODE_GAPS, RUN_TASK_FILE));
}

/* What the player writes is never thrown away, and comes back when it is
 * of use again. */
static void test_files(void)
{
    static const char mine[] = "// meu\nvoid on_walls(void) { }\n";
    Worktree wt;
    RunFiles got;
    const MatchStart s = start_of(12, TERRAIN_PLAIN, 5, 2);
    arena_generate(&world, &s.setup, s.seed);
    Arena *a = &world;
    wt_init(&wt);
    run_starter_project(&wt);
    CHECK(run_files_sync(&wt, a, CODE_GAPS, &got) && strcmp(got.opened[0], RUN_TASK_FILE) == 0 && got.opened[1][0] == 0);
    CHECK(asks_still(a, wt_read(&wt, RUN_TASK_FILE), CODE_GAPS, RUN_TASK_FILE));
    CHECK(asks_still(a, wt_read(&wt, "bot.c"), CODE_GAPS, "bot.c"));
    test_task_written(a, wt_read(&wt, RUN_TASK_FILE));
    const int files = wt.count;
    CHECK(run_files_sync(&wt, a, CODE_GAPS, &got) && got.opened[0][0] == 0 && wt.count == files);
    /* a module comes, is written, goes with the run and comes back */
    a->colony[SIDE_COLONY].run.modules = MODULE_BIT(MOD_WALLS) | MODULE_BIT(MOD_INNS);
    CHECK(run_files_sync(&wt, a, CODE_GAPS, &got) && got.opened[1][0] != 0 && !got.returned);
    CHECK(wt_write(&wt, module_file(MOD_WALLS), mine) == WT_OK);
    a->colony[SIDE_COLONY].run.modules = 0;
    CHECK(run_files_sync(&wt, a, CODE_GAPS, &got) && wt_read(&wt, module_file(MOD_WALLS)) == NULL);
    CHECK(shelved(&wt, "torres.txt") && !shelved(&wt, "estalagens.txt")); /* nobody touched that one */
    a->colony[SIDE_COLONY].run.modules = MODULE_BIT(MOD_WALLS);
    CHECK(run_files_sync(&wt, a, CODE_GAPS, &got) && got.returned && strcmp(wt_read(&wt, module_file(MOD_WALLS)), mine) == 0);
    /* so does a task, if it is the very same one */
    static char done[WT_FILE_MAX];
    snprintf(done, sizeof done, "%s// feito\n", wt_read(&wt, RUN_TASK_FILE));
    CHECK(wt_write(&wt, RUN_TASK_FILE, done) == WT_OK);
    static Arena later;
    later = *a;
    later.round = 1;
    task_draw(&later);
    CHECK(run_files_sync(&wt, &later, CODE_GAPS, &got) && strcmp(got.opened[0], RUN_TASK_FILE) == 0 && shelved(&wt, "tarefa1.txt"));
    CHECK(strcmp(wt_read(&wt, RUN_TASK_FILE), done) != 0);
    CHECK(run_files_sync(&wt, a, CODE_GAPS, &got) && strcmp(wt_read(&wt, RUN_TASK_FILE), done) == 0);
    /* a new run begins without modules: what uses their words makes way */
    a->colony[SIDE_COLONY].run.modules = 0;
    CHECK(run_files_sync(&wt, a, CODE_GAPS, &got));
    CHECK(wt_write(&wt, "bot.c", "void on_turn_started(void) {\n    if (count(TOWER) > 0) { }\n}\n") == WT_OK);
    run_files_unlock(&wt, a, &got);
    CHECK(strcmp(got.shelved, "bot.c") == 0 && shelved(&wt, "bot.txt") && strcmp(wt_read(&wt, "bot.c"), run_starter_file("bot.c")) == 0);
    /* but a mistake of any other kind is left for its author */
    CHECK(wt_write(&wt, "bot.c", "void on_turn_started(void) { x }\n") == WT_OK);
    run_files_unlock(&wt, a, &got);
    CHECK(strstr(wt_read(&wt, "bot.c"), "{ x }") != NULL);
    wt_free(&wt);
}

static void count_turn(void *ctx, const Match *m)
{
    (void)m;
    ++*(int *)ctx;
}

/* Two programs in a colony, one of them the game's: it has the modules and
 * never the task, but for getting out of the rain. */
static void test_ally(void)
{
    static BotProgram friend;
    static Rewind past;
    static char kept[1 << 20];
    MatchStart s = start_of(12, TERRAIN_PLAIN, 3, 3);
    s.ally = 2;
    bot_free(&bot);
    bot_free(&foe);
    match_restart(&match, &s, 0);
    rewind_init(&past);
    CHECK(builds_with("vazio.c", "\n", EVERY_MODULE));
    const Programs programs = {.colony = &bot, .ally = &friend, .rival = &foe};
    uint32_t at_60 = 0;
    bool modules = false;
    while (match.arena.turn < 90) {
        match_pick(&match, 1);
        rewind_note(&past, &match, &programs);
        match_play_turn(&match, &programs);
        const Arena *a = &match.arena;
        if (a->turn % a->round_every != 0) { /* then the task is already the next one */
            CHECK(friend.ok && (wt_read(&friend.build, RUN_TASK_FILE) != NULL) == (a->task.kind == TASK_RAIN));
        }
        modules = modules || friend.locked != EVERY_MODULE;
        at_60 = a->turn == 60 ? arena_hash(a) : at_60;
        for (int i = 0; i < a->unit_count; i++) {
            CHECK(a->units[i].side != SIDE_COLONY || !match.reports[i].ran || match.reports[i].ally == (a->units[i].pilot == 1));
        }
    }
    CHECK(modules);
    const uint32_t end = arena_hash(&match.arena);
    match_state_at(&match, 90, &world);
    CHECK(arena_hash(&world) == end);
    rewind_enter(&past, &programs);
    rewind_to(&past, &match, 60, &programs, &seen);
    CHECK(arena_hash(&seen.arena) == at_60);
    rewind_leave(&past, &programs);
    /* who the ally is goes with the save */
    CHECK(match_save(&match, kept, sizeof kept) < sizeof kept);
    CHECK(match_load(&seen, kept, NULL, NULL) && seen.start.ally == 2 && arena_hash(&seen.arena) == end);
    rewind_free(&past);
    bot_free(&friend);
}

static void count_told(void *ctx, const Match *m)
{
    reactions_note(ctx, m);
}

/* A run from a save, played again by the programs it had: what everyone
 * thought and was told is what it was, and the past may be read. */
static void test_relived(void)
{
    static char run[1 << 20];
    static char code[1 << 20];
    static Rewind past;
    static Match scratch;
    static Match then; /* turn 30, live */
    static Reactions told;
    static Reactions again;
    const MatchStart s = start_of(12, TERRAIN_PLAIN, 3, 2);
    bot_free(&bot);
    bot_free(&foe);
    match_restart(&match, &s, 0);
    rewind_init(&past);
    reactions_start(&told);
    reactions_start(&again);
    const Programs programs = {.colony = &bot, .rival = &foe};
    while (match.arena.turn < 97) {
        match_pick(&match, run_rival_card(1, &match.arena, SIDE_COLONY));
        run_rival_adapt(&bot, 1, &match.arena, SIDE_COLONY, PART_SOLVES); /* other code each round */
        rewind_note(&past, &match, &programs);
        match_play_turn(&match, &programs);
        reactions_note(&told, &match);
        if (match.arena.turn == 30) {
            then = match;
        }
    }
    const size_t n = rewind_save(&past, code, sizeof code);
    CHECK(past.take_count >= 3 && n < sizeof code && n == strlen(code) && rewind_save(&past, NULL, 0) == n);
    CHECK(match_save(&match, run, sizeof run) < sizeof run);
    bot_free(&foe); /* nothing of the sitting before is left */
    CHECK(match_load(&seen, run, NULL, NULL) && !seen.reports[0].ran);
    CHECK(rewind_load(&past, code) && rewind_relive(&past, &seen, &programs, &scratch, count_told, &again));
    CHECK(arena_hash(&seen.arena) == arena_hash(&match.arena) && seen.reports[0].ran);
    for (int i = 0; i < match.arena.unit_count; i++) {
        const BotReport *a = &seen.reports[i];
        const BotReport *b = &match.reports[i];
        if (match.arena.units[i].side == SIDE_COLONY) {
            CHECK(a->steps == b->steps && a->trail_count == b->trail_count && a->intent.line == b->intent.line && strcmp(a->seen, b->seen) == 0);
        }
    }
    CHECK(seen.minds[SIDE_COLONY].steps == match.minds[SIDE_COLONY].steps);
    for (int i = 0; i < notice_count(); i++) {
        const Told a = reactions_sum(&again, notice_at(i), 1, 97);
        const Told b = reactions_sum(&told, notice_at(i), 1, 97);
        CHECK(a.heard == b.heard && a.missed == b.missed);
    }
    rewind_enter(&past, &programs);
    rewind_to(&past, &seen, 30, &programs, &scratch);
    CHECK(arena_hash(&scratch.arena) == arena_hash(&then.arena) && scratch.reports[0].steps == then.reports[0].steps && scratch.reports[0].ran);
    rewind_leave(&past, &programs);
    /* another program did not play this match: nothing is made up */
    CHECK(match_load(&seen, run, NULL, NULL) && rewind_load(&past, code));
    CHECK(wt_write(&past.takes[0].code, "bot.c", "void on_turn_started(void) { stay(); }\n") == WT_OK);
    CHECK(!rewind_relive(&past, &seen, &programs, &scratch, NULL, NULL) && past.take_count == 0 && !seen.reports[0].ran);
    /* nor does a text cut short pass */
    code[n / 2] = 0;
    CHECK(!rewind_load(&past, code) && past.take_count == 0 && !rewind_load(&past, NULL));
    rewind_free(&past);
}

/* Left in the middle and taken up, it goes on as if nothing happened. */
static void test_kept(void)
{
    static char kept[1 << 20];
    const MatchStart s = start_of(12, TERRAIN_PLAIN, 3, 3);
    bot_free(&bot);
    bot_free(&foe);
    match_restart(&match, &s, 0);
    const Programs programs = {.colony = &bot, .rival = &foe};
    int told = 0;
    for (int half = 0; half < 2; half++) {
        for (int i = 0; i < 70; i++) {
            match_pick(&match, run_rival_card(1, &match.arena, SIDE_COLONY));
            run_rival_adapt(&bot, 1, &match.arena, SIDE_COLONY, PART_SOLVES);
            match_play_turn(&match, &programs);
        }
        if (half == 0) {
            const size_t n = match_save(&match, kept, sizeof kept);
            CHECK(n < sizeof kept && n == strlen(kept) && match_save(&match, NULL, 0) == n);
            CHECK(match_load(&seen, kept, count_turn, &told) && told == 70);
            CHECK(arena_hash(&seen.arena) == arena_hash(&match.arena) && seen.arena.colony[0].run.took[1] == match.arena.colony[0].run.took[1]);
            CHECK(match_events_kept(&seen) == match_events_kept(&match));
        }
    }
    const uint32_t end = arena_hash(&match.arena);
    /* a card just taken is not part of any turn yet, and is kept too */
    match = seen;
    while (!run_offered(&match.arena, SIDE_COLONY)) {
        run_rival_adapt(&bot, 1, &match.arena, SIDE_COLONY, PART_SOLVES);
        match_play_turn(&match, &programs);
    }
    CHECK(match_pick(&match, 2));
    static char chosen[1 << 20];
    CHECK(match_save(&match, chosen, sizeof chosen) < sizeof chosen && match_load(&match, chosen, NULL, NULL));
    CHECK(!run_offered(&match.arena, SIDE_COLONY) && match.arena.turn == 80);
    match = seen;
    for (int i = 0; i < 70; i++) {
        match_pick(&match, run_rival_card(1, &match.arena, SIDE_COLONY));
        run_rival_adapt(&bot, 1, &match.arena, SIDE_COLONY, PART_SOLVES);
        match_play_turn(&match, &programs);
    }
    CHECK(arena_hash(&match.arena) == end);
    /* of other rules, or cut short: refused */
    kept[strlen(kept) / 2] = 0;
    CHECK(!match_load(&seen, kept, NULL, NULL));
    CHECK(!match_load(&seen, "match 1 1 1 1 5 00000000 0 0\n", NULL, NULL));
    CHECK(!match_load(&seen, "", NULL, NULL));
}

void test_run(void)
{
    bot_init(&bot);
    bot_init(&foe);
    test_files();
    test_kept();
    test_ally();
    test_relived();
    test_words();
    test_code();
    test_languages();
    test_cards();
    test_rules();
    test_apart();
    test_whole_run();
    bot_free(&bot);
    bot_free(&foe);
}
