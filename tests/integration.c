/* Integration: whole journeys through several modules and the disk, with no
 * window. Each one plays as the game does, closes it, opens it again and
 * asks whether everything is where the player left it. */
#include <stdlib.h>
#include <string.h>

#include "arena/drills.h"
#include "arena/fields.h"
#include "arena/match.h"
#include "arena/match_save.h"
#include "arena/rivals.h"
#include "arena/waste.h"
#include "battle/battles.h"
#include "battle/conquest.h"
#include "battle/matches.h"
#include "core/catalog.h"
#include "core/files.h"
#include "core/saves.h"
#include "guide/knowledge.h"
#include "guide/trail.h"
#include "memories/memories.h"
#include "memories/progress.h"
#include "progress/progress.h"
#include "progress/project.h"
#include "progress/save_files.h"
#include "shell/shell.h"
#include "story/story.h"
#include "test.h"
#include "trials.h"

int failures = 0;
int checks = 0;

#define FOLDER "ratos_integration_saves"
#define RUN_FILE "run.dat"

static BotProgram colony, rival;
static Match match, again; /* large */

/* --- the game, opened and closed ------------------------------------------------- */

static void forget_all(void)
{
    project_forget();
    progress_forget();
    battles_forget();
    matches_forget();
    conquest_forget();
    story_forget();
    catalog_forget();
    memories_forget();
    drill_forget();
    knowledge_forget();
}

/* As when the game closes and opens again: only the disk remembers. */
static void reopen(int slot)
{
    saves_write(2000);
    saves_close();
    forget_all();
    CHECK(saves_init(FOLDER, "Antigo", save_file_name) && saves_open(slot, 3000));
}

static void start_over(void)
{
    saves_close();
    forget_all();
    CHECK(file_make_dir(FOLDER) && saves_init(FOLDER, "Antigo", save_file_name));
    for (int i = 0; i < SAVE_SLOTS; i++) {
        saves_delete(i);
    }
    CHECK(saves_create(0, "Ana", 1000));
}

/* --- learning: the mission, its judge, the trail and the manual --------------------- */

static bool solve(const Trial *t)
{
    static MissionReport rep;
    char name[64], path[SAVE_PATH_BYTES];
    const int mission = mission_find(t->id);
    knowledge_present(ACTIVITY_MISSION, mission);
    mission_file_name(mission, name, sizeof name);
    CHECK(save_file_path(name, path, sizeof path) && file_write(path, t->good[0]));
    mission_check(mission_at(mission), t->good[0], &rep);
    brain_record(progress(), mission, &rep);
    progress_save();
    return rep.status == MISSION_PASSED;
}

static void test_learning(void)
{
    static char code[8192];
    char name[64], path[SAVE_PATH_BYTES];
    const Trial *t = &advanced_trials[0];
    const int mission = mission_find(t->id);
    const int stage = trail_of(STAGE_MISSION, mission);

    start_over();
    CHECK(!trail_done(progress(), stage) && knowledge_of("bits").state == KNOWLEDGE_NEW);
    CHECK(solve(t));
    reopen(0);
    CHECK(trail_done(progress(), stage) && trail_done_count(progress()) == 1);
    CHECK(activity_done((Activity){ACTIVITY_MISSION, mission}));
    CHECK(knowledge_of("bits").state == KNOWLEDGE_PRACTICED);
    mission_file_name(mission, name, sizeof name);
    CHECK(save_file_path(name, path, sizeof path) && file_read(path, code, sizeof code));
    CHECK(strcmp(code, t->good[0]) == 0);
}

/* What every module keeps belongs to one save, and only to it. */
static void test_two_saves(void)
{
    MissionReport passed;
    memset(&passed, 0, sizeof passed);
    passed.status = MISSION_PASSED;

    start_over();
    CHECK(solve(&advanced_trials[0]));
    catalog_record_pass(catalog_progress(), 0, 100);
    memories_record(0, &passed);
    CHECK(drill_record(0));
    story_record_win(story_progress(), 0, 20, 0);
    conquest_record(conquest(), &(Arena){.outcome = OUTCOME_LOST_COLONY});
    matches_add(&(MatchNote){.when = 1, .foe = "x", .size = 12, .turns = 5});

    CHECK(saves_create(1, "Bia", 1500));
    reopen(1);
    CHECK(trail_done_count(progress()) == 0 && catalog_solved_count(catalog_progress(), -1) == 0);
    CHECK(memories_done(memories_progress()) == 0 && drill_solved_count() == 0);
    CHECK(story_progress()->cleared == 0 && conquest()->battles == 0 && matches()->count == 0);
    CHECK(knowledge_of("bits").state == KNOWLEDGE_NEW);

    reopen(0);
    CHECK(trail_done_count(progress()) == 1 && catalog_solved_count(catalog_progress(), -1) == 1);
    CHECK(memories_done(memories_progress()) == 1 && drill_solved(0));
    CHECK(story_progress()->cleared == 1 && conquest()->battles == 1 && matches()->count == 1);
}

/* --- fighting: the terminal, the project, the match and its records ----------------- */

static void ignore(void *ctx, const char *text, ShellTone tone)
{
    (void)ctx;
    (void)text;
    (void)tone;
}

static void type(const char *line)
{
    static Shell sh = {.print = ignore, .width = 56, .height = 60, .in_arena = true};
    CHECK(shell_run(&sh, project_arena(), line));
}

static MatchStart small_battle(void)
{
    return (MatchStart){.setup = {.size = 12, .pace = PACE_NORMAL}, .seed = 7};
}

/* The whole battle between two built programs. Returns its last state. */
static uint32_t fight(void)
{
    const MatchStart start = small_battle();
    const Programs programs = {.colony = &colony, .rival = &rival};
    memset(&match, 0, sizeof match);
    match_restart(&match, &start, 1);
    while (match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &programs);
    }
    return arena_hash(&match.arena);
}

/* The colony of one rival faces the easiest one, from the terminal to the
 * records, and the versions kept play the same battle after reopening. */
static void test_fighting(void)
{
    enum { STRONG = 4 };
    start_over();
    progress()->field = field_battle();
    battles()->free = true;
    project_forget();
    wt_free(&project_arena()->wt);
    wt_init(&project_arena()->wt);
    rival_project(STRONG, &project_arena()->wt);
    CHECK(project_save(project_arena()));
    type("commit colonia de teste");

    battles()->foe = (Commander){BY_RIVAL, 0};
    CHECK(commander_build(battles()->foe, &rival) && bot_build(&colony, &project_arena()->wt));
    const uint32_t end = fight();
    CHECK(match.arena.outcome == OUTCOME_WON);
    battle_record_win(battles(), &match.arena);
    battle_crown(&project_arena()->wt);
    progress_save();

    reopen(0);
    CHECK(progress()->field == field_battle());
    CHECK(battles()->best[0][battle_size_index(12)].wins == 1);
    CHECK(commander_build((Commander){BY_CHAMPION, 0}, &colony) && fight() == end);
    wt_write(&project_arena()->wt, "bot.c", "void on_turn_started(void) { }\n");
    CHECK(commander_build((Commander){BY_VERSION, 1}, &colony) && fight() == end);
    type("restore 1");
    CHECK(bot_build(&colony, &project_arena()->wt) && fight() == end);
}

/* --- a match left in the middle ------------------------------------------------------ */

static void play_until(Match *m, int turn)
{
    const Programs programs = {.colony = &colony, .rival = &rival};
    while (m->arena.turn < turn && m->arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(m, &programs);
    }
}

/* The record comes with its seal around it; the match is inside. */
static bool take_match(void *ctx, char *text)
{
    const char *body = strstr(text, "match ");
    return body != NULL && match_load(ctx, body, NULL, NULL);
}

/* The match, and then its lost turns, as the Arena writes them. */
static bool keep_match(const Match *m)
{
    static Waste none;
    char path[SAVE_PATH_BYTES];
    waste_start(&none, &m->arena);
    const size_t played = match_save(m, NULL, 0);
    const size_t size = played + waste_save(&none, NULL, 0) + 1;
    char *text = malloc(size);
    bool ok = text != NULL && save_file_path(RUN_FILE, path, sizeof path);
    if (ok) {
        match_save(m, text, size);
        waste_save(&none, text + played, size - played);
        ok = file_write_record(path, text);
    }
    free(text);
    return ok;
}

/* Returns where it came from: 0 the file, 1 its .bak; -1 nowhere. */
static int take_back(Match *m)
{
    enum { MOST = 1 << 22 };
    char path[SAVE_PATH_BYTES];
    int source = -1;
    char *text = malloc(MOST);
    if (text == NULL || !save_file_path(RUN_FILE, path, sizeof path) ||
        !file_load_record_from(path, text, MOST, take_match, m, &source)) {
        source = -1;
    }
    free(text);
    return source;
}

static void test_left_in_the_middle(void)
{
    const MatchStart start = small_battle();
    char path[SAVE_PATH_BYTES];
    start_over();
    CHECK(commander_build((Commander){BY_RIVAL, 1}, &colony) && commander_build((Commander){BY_RIVAL, 2}, &rival));
    memset(&match, 0, sizeof match);
    match_restart(&match, &start, 1);
    play_until(&match, 20);
    CHECK(keep_match(&match));
    play_until(&match, 40);
    CHECK(keep_match(&match));
    const uint32_t middle = arena_hash(&match.arena);

    reopen(0);
    CHECK(take_back(&again) == 0 && again.arena.turn == 40 && arena_hash(&again.arena) == middle);

    /* the newest file is damaged: the match goes back to the one before, and no further */
    CHECK(save_file_path(RUN_FILE, path, sizeof path));
    FILE *f = fopen(path, "r+b");
    CHECK(f != NULL);
    if (f != NULL) {
        fputs("damaged", f);
        fclose(f);
    }
    reopen(0);
    CHECK(take_back(&again) == 1 && again.arena.turn == 20);
    file_remove_all(path);
}

/* --- the Arena is free ------------------------------------------------------------------ */

static void finish_everything(void)
{
    MissionReport passed;
    memset(&passed, 0, sizeof passed);
    passed.status = MISSION_PASSED;
    passed.steps = 1;
    for (int i = 0; i < mission_count(); i++) {
        brain_record(progress(), i, &passed);
    }
    for (int i = 0; i < field_count(); i++) {
        brain_record_win(progress(), i, 1);
    }
    for (int i = 0; i < story_count(); i++) {
        story_record_win(story_progress(), i, 1, 1);
    }
    for (int i = 0; i < catalog_count(); i++) {
        catalog_record_pass(catalog_progress(), i, 1);
    }
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        memories_record(i, &passed);
    }
    for (int i = 0; i < drill_count(); i++) {
        drill_record(i);
    }
    progress_save();
}

/* The same free battle, set up by the open save. */
static uint32_t free_battle(int *words)
{
    battles()->free = true;
    battles()->setup.size = 12;
    battles()->seed = 7;
    const Battles next = battle_next();
    CHECK(next.free && commander_build((Commander){BY_RIVAL, 5}, &colony) && commander_build(next.foe, &rival));
    memset(&match, 0, sizeof match);
    match_restart(&match, &(MatchStart){.setup = next.setup, .seed = next.seed}, 1);
    CHECK(bot_locks(&match.arena, SIDE_COLONY) == 0);
    play_until(&match, 120);
    bot_words(words);
    return arena_hash(&match.arena);
}

/* Who never opened the campaign and who finished every module play the
 * same Arena: the same words, the same start, the same battle. */
static void test_arena_is_free(void)
{
    int newcomer_words = 0, veteran_words = 0;
    start_over();
    const uint32_t newcomer = free_battle(&newcomer_words);
    start_over();
    finish_everything();
    reopen(0);
    CHECK(trail_done_count(progress()) == trail_count());
    const uint32_t veteran = free_battle(&veteran_words);
    CHECK(newcomer == veteran && newcomer_words == veteran_words && newcomer_words > 0);
}

int main(void)
{
    static const struct {
        const char *name;
        void (*run)(void);
    } journeys[] = {
        {"learning", test_learning},
        {"two_saves", test_two_saves},
        {"fighting", test_fighting},
        {"left_in_the_middle", test_left_in_the_middle},
        {"arena_is_free", test_arena_is_free},
    };
    bot_init(&colony);
    bot_init(&rival);
    for (size_t i = 0; i < sizeof journeys / sizeof journeys[0]; i++) {
        const int before = failures;
        journeys[i].run();
        printf("%s %s\n", failures == before ? "ok  " : "FAIL", journeys[i].name);
    }
    bot_free(&colony);
    bot_free(&rival);
    start_over();
    saves_delete(0);
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
