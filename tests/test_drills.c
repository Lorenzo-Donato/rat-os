#include "test.h"

#include <string.h>

#include "arena/api_words.h"
#include "arena/bot.h"
#include "arena/bot_api.h"
#include "arena/drills.h"
#include "core/files.h"
#include "core/saves.h"
#include "progress/save_files.h"

/* The API training: every word the game offers a program is practiced, and
 * every exercise can be solved as it says. */

static bool practiced(const char *word)
{
    char trained[32];
    for (int i = 0; i < drill_count(); i++) {
        for (int k = 0; drill_word(drill_at(i), k, trained, sizeof trained); k++) {
            if (strcmp(trained, word) == 0) {
                return true;
            }
        }
    }
    return false;
}

static void test_every_word_is_practiced(void)
{
    for (int i = 0; i < bot_host.func_count; i++) {
        CHECK(practiced(bot_host.funcs[i].name));
        if (!practiced(bot_host.funcs[i].name)) fprintf(stderr, "  %s()\n", bot_host.funcs[i].name);
    }
    for (int cb = 0; cb < CB_COUNT; cb++) {
        CHECK(practiced(bot_callback_name((Callback)cb)));
        if (!practiced(bot_callback_name((Callback)cb))) fprintf(stderr, "  %s\n", bot_callback_name((Callback)cb));
    }
    char word[32];
    for (int i = 0; i < drill_count(); i++) {
        for (int k = 0; drill_word(drill_at(i), k, word, sizeof word); k++) {
            CHECK(api_word(word) != NULL);
        }
    }
}

static void complain(const Drill *d, const char *what, const DrillResult *r)
{
    fprintf(stderr, "  %s: %s, situation %d: verdict %d: %s%s\n", d->id, what, r->at + 1, (int)r->verdict, r->why, r->diag.msg);
}

/* The rules carry out what the reference asks for. */
static void check_no_refusals(const Drill *d, const char *answer)
{
    static DrillWorld w;
    static Arena after;
    static ArenaLog log;
    char printed[BOT_LOG_BYTES];
    for (int n = 0; n < DRILL_CASES; n++) {
        drill_world(d, n, &w);
        CHECK(w.arena.outcome == OUTCOME_RUNNING);
        CHECK(drill_play(&w, answer, &after, &log, printed, sizeof printed));
        for (int i = 0; i < log.count; i++) {
            const ArenaEvent *ev = &log.events[i];
            const bool refused = ev->side == w.side && (ev->kind == EV_INVALID || ev->kind == EV_ORDER_REFUSED);
            CHECK(!refused);
            if (refused) fprintf(stderr, "  %s, situation %d: refusal %d\n", d->id, n + 1, ev->value);
        }
    }
}

static void test_answers(void)
{
    static char code[DRILL_CODE_BYTES];
    static DrillWorld w;
    char facts[BOT_LOG_BYTES];
    DrillResult r;
    for (int i = 0; i < drill_count(); i++) {
        const Drill *d = drill_at(i);
        CHECK(drill_find(d->id) == i);
        drill_answer(d, code, sizeof code);
        CHECK(strlen(code) + 1 < sizeof code);
        drill_check(d, code, &r);
        CHECK(r.verdict == DRILL_PASSED);
        if (r.verdict != DRILL_PASSED) complain(d, "answer", &r);
        check_no_refusals(d, code);

        drill_starter(d, code, sizeof code);
        drill_check(d, code, &r);
        CHECK(r.verdict == DRILL_WRONG || r.verdict == DRILL_UNUSED);
        if (r.verdict != DRILL_WRONG) complain(d, "starter", &r);

        for (int n = 0; n < DRILL_CASES; n++) {
            drill_world(d, n, &w);
            drill_facts(d, &w, facts, sizeof facts);
            const bool fine = facts[0] == 0 || strstr(facts, " = ") != NULL;
            CHECK(fine);
            if (!fine) fprintf(stderr, "  %s: facts: %s\n", d->id, facts);
        }
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(d->task[lang][0] != 0 && d->hint[lang][0] != 0);
        }
    }
}

static DrillVerdict verdict_of(const char *id, const char *code, DrillResult *r)
{
    drill_check(drill_at(drill_find(id)), code, r);
    return r->verdict;
}

/* Another way passes; a wrong one is told what it did. */
static void test_judge(void)
{
    DrillResult r;
    CHECK(verdict_of("my_id", "void on_turn_started(void) { move(my_id() & 1 ? WEST : EAST); }", &r) == DRILL_PASSED);
    CHECK(verdict_of("my_hp", "void on_turn_started(void) { if (my_hp() >= 3) move(NORTH); }", &r) == DRILL_UNUSED);
    CHECK(strstr(r.why, "stay") != NULL);
    CHECK(verdict_of("my_id", "void on_turn_started(void) { move(EAST); }", &r) == DRILL_WRONG);
    CHECK(strstr(r.why, "move(EAST)") != NULL && strstr(r.why, "move(WEST)") != NULL);
    CHECK(verdict_of("research", "void on_colony_turn(void) { research(FAST_CLOCK); }\nvoid on_turn_started(void) {}", &r) == DRILL_WRONG);
    CHECK(strstr(r.why, "research(FAST_CLOCK)") != NULL);
    CHECK(verdict_of("my_id", "void on_turn_started(void) { recall(99); }", &r) == DRILL_CRASHED);
    CHECK(r.diag.msg[0] != 0);
    CHECK(verdict_of("my_id", "void on_turn_started(void) { move(EAST) }", &r) == DRILL_BROKEN);
    CHECK(verdict_of("memory_slots", "void on_turn_started(void) { int n = memory_slots(); for (int i = 0; i < n; i++) remember(i, 7); }", &r) == DRILL_WRONG);
}

static void test_progress(void)
{
    static const char *const folder = "ratos_test_saves";
    char path[SAVE_PATH_BYTES], text[512];
    CHECK(file_make_dir(folder) && saves_init(folder, "Antigo", save_file_name));
    saves_delete(0);
    CHECK(saves_create(0, "Treino", 1000));
    drill_forget();
    CHECK(drill_solved_count() == 0);
    CHECK(drill_record(3) && drill_record(drill_count() - 1));
    drill_forget();
    CHECK(drill_solved_count() == 2 && drill_solved(3) && drill_solved(drill_count() - 1));
    /* a newer game's record is never written over */
    CHECK(save_file_path("treino-api.dat", path, sizeof path));
    CHECK(file_write_record(path, "# RatOS treino-api\nversion 99\nnew thing\n"));
    drill_forget();
    CHECK(drill_solved(3) && !drill_record(4));
    CHECK(file_read(path, text, sizeof text) && strstr(text, "version 99\n") != NULL);
    drill_forget();
    saves_delete(0);
    CHECK(!file_exists(path));
    saves_close();
}

void test_api_drills(void)
{
    test_every_word_is_practiced();
    test_answers();
    test_judge();
    test_progress();
}
