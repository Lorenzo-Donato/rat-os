#include "test.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot_tests.h"
#include "arena/breaks.h"
#include "arena/fields.h"
#include "arena/match.h"
#include "arena/profile.h"
#include "arena/scenarios.h"
#include "battle/battles.h"
#include "core/files.h"
#include "core/history.h"
#include "core/line_diff.h"
#include "core/saves.h"
#include "progress/save_files.h"
#include "shell/shell.h"

#define SCRATCH "test-versions"

#ifdef _WIN32 /* there, remove() is only for files */
#include <direct.h>
#define remove_dir _rmdir
#else
#define remove_dir remove
#endif

/* --- history ---------------------------------------------------------------------- */

static void test_history(void)
{
    static Versions h;
    static Versions again;
    Worktree wt;
    Worktree old;
    wt_init(&wt);
    wt_init(&old);
    history_init(&h);
    history_init(&again);
    CHECK(history_find(&h, 0) == NULL);
    wt_write(&wt, "bot.c", "v 1 2 3\nend\n");
    CHECK(history_add(&h, &wt, " a primeira\nlinha", 1000) == 1);
    CHECK(history_add(&h, &wt, "igual", 1001) == 0 && h.count == 1);
    CHECK(strcmp(h.at[0].note, "a primeira") == 0);
    wt_write(&wt, "bot.c", "segunda");
    CHECK(history_add(&h, &wt, "", 2000) == 2);

    CHECK(history_save(&h, SCRATCH ".hist") && history_load(&again, SCRATCH ".hist"));
    CHECK(again.count == 2 && again.last == 2 && again.at[0].when == 1000 && again.at[1].note[0] == 0);
    CHECK(history_read(history_find(&again, 1), &old) && strcmp(wt_read(&old, "bot.c"), "v 1 2 3\nend\n") == 0);
    CHECK(history_find(&again, 0)->number == 2 && history_find(&again, 7) == NULL);

    for (int i = 0; i < HISTORY_MAX + 3; i++) { /* the oldest go */
        char text[16];
        snprintf(text, sizeof text, "%d", i);
        wt_write(&wt, "bot.c", text);
        CHECK(history_add(&h, &wt, "mais", 3000 + i) == 3 + i);
    }
    CHECK(h.count == HISTORY_MAX && history_find(&h, 2) == NULL && history_find(&h, 0)->number == HISTORY_MAX + 5);

    /* a cut file falls back to the copy, or to nothing */
    static char text[1 << 16];
    CHECK(history_save(&h, SCRATCH ".hist") && file_read(SCRATCH ".hist", text, sizeof text));
    FILE *f = fopen(SCRATCH ".hist", "wb");
    fwrite(text, 1, strlen(text) / 2, f);
    fclose(f);
    CHECK(history_load(&again, SCRATCH ".hist") && again.count == 2);
    file_remove_all(SCRATCH ".hist");
    CHECK(!history_load(&again, SCRATCH ".hist") && again.count == 0);
    history_free(&h);
    wt_free(&wt);
    wt_free(&old);
}

/* --- diff ------------------------------------------------------------------------------ */

static char shown[512];

static void collect(void *ctx, char sign, int line, const char *text, int len)
{
    (void)ctx;
    size_t n = strlen(shown);
    snprintf(shown + n, sizeof shown - n, "%c%d%.*s;", sign, line, len, text);
}

static const char *diff(const char *a, const char *b)
{
    shown[0] = 0;
    line_diff(a, b, collect, NULL);
    return shown;
}

static void test_line_diff(void)
{
    CHECK(strcmp(diff("a\nb\nc", "a\nb\nc\n"), "") == 0);
    CHECK(strcmp(diff("a\nb\nc\nd", "a\nx\nc\ne\nd"), "-2b;+2x;+4e;") == 0);
    CHECK(strcmp(diff("", "a\nb"), "+1a;+2b;") == 0);
    CHECK(strcmp(diff("a\na\na", "a"), "-2a;-3a;") == 0);
}

/* --- the player's tests ---------------------------------------------------------------------- */

static BotTests ran;

static const BotTests *run_tests(const char *tests)
{
    Worktree wt;
    wt_init(&wt);
    field_starter_project(0, &wt);
    wt_write(&wt, "bot.c", "int dobro(int n) { return n * 2; }\n"
                           "void on_turn_started(void) { if (look(my_x() + 1, my_y()) == WALL) { move(SOUTH); } else { move(EAST); } }\n");
    wt_mkdir(&wt, "tests");
    if (tests != NULL) {
        wt_write(&wt, "tests/bot.c", tests);
    }
    bot_tests_run(&wt, &ran);
    wt_free(&wt);
    return &ran;
}

static void test_bot_tests(void)
{
    const BotTests *t = run_tests(NULL);
    CHECK(t->built && t->count == 0);
    t = run_tests("int dobro(int n);\nvoid on_turn_started(void);\nint calls = 0;\n"
                  "static void vez(void) { on_turn_started(); play_turn(); }\n"
                  "void test_dobro(void) { calls++; expect_equal(dobro(21), 42); expect(calls == 1); }\n"
                  "void test_parede(void) {\n  put_tile(6, 5, WALL);\n  on_turn_started();\n"
                  "  expect_equal(calls, 0);\n  expect(asked() == MOVE && asked_dir() == SOUTH);\n}\n"
                  "void test_anda(void) { vez(); vez(); expect_equal(my_x(), 7); expect_equal(asked_dir(), -1); }\n"
                  "void test_mundo(void) { put_crumbs(5, 4, 3); put_enemy(5, 6); put_rat(5, 5, 2);\n"
                  "  expect_equal(crumbs(5, 4), 3); expect_equal(unit_at(5, 6), ENEMY); expect_equal(my_cargo(), 2); }\n"
                  "void test_falha(void) { expect_equal(dobro(1), 3); }\n"
                  "void test_vazio(void) { }\n"
                  "int test_conta(int n) { return n; }\n"
                  "void test_quebra(void) { int *p = NULL; expect(*p); }\n"
                  "void test_longe(void) { put_rat(50, 5, 0); }\n");
    CHECK(t->built && t->count == 9 && t->passed == 4);
    for (int i = 0; i < 4; i++) {
        CHECK(t->at[i].passed);
    }
    CHECK(strstr(t->at[4].why.msg, "veio 2, e devia ser 3") != NULL && t->at[4].why.line == 15);
    CHECK(strcmp(t->at[4].why.file, "tests/bot.c") == 0);
    CHECK(strstr(t->at[5].why.msg, "falta um expect") != NULL);
    CHECK(strstr(t->at[6].why.msg, "void test_conta(void)") != NULL);
    CHECK(strstr(t->at[7].why.msg, "NULL") != NULL);
    CHECK(strstr(t->at[8].why.msg, "put_rat(50, 5)") != NULL);
    t = run_tests("void test_busca(void) {\n"
                  "  expect_equal(nearest_x(CRUMBS), -1);\n"
                  "  put_crumbs(4, 5, 2); put_crumbs(7, 5, 2);\n"
                  "  expect_equal(nearest_x(CRUMBS), 4);\n"
                  "  move(EAST); play_turn(); expect_equal(nearest_x(CRUMBS), 7);\n"
                  "  put_rat(5, 5, 0); expect_equal(nearest_x(CRUMBS), 4);\n"
                  "  put_tile(4, 5, FLOOR); expect_equal(nearest_x(CRUMBS), 7);\n}\n");
    CHECK(t->built && t->count == 1 && t->passed == 1);
    t = run_tests("void test_x(void) { expect(1) }\n");
    CHECK(!t->built && t->error.line == 1);
}

/* --- stopping and measuring -------------------------------------------------------------- */

static void test_profile_and_breaks(void)
{
    static Match m;
    static BotProgram bot;
    static ProfileRow rows[VM_MAX_FUNCS];
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", "static int soma(int n) {\n  int t = 0;\n  for (int i = 0; i < n; i++) {\n    t += i;\n  }\n  return t;\n}\n"
                           "void nunca(void) { }\n"
                           "void on_turn_started(void) {\n  int k = soma(50);\n  if (my_id() == 2) {\n    move(EAST);\n  }\n  k++;\n"
                           "  int *v = malloc(8);\n  if (v != NULL) {\n    v[0] = k;\n    free(v);\n  }\n}\n");
    bot_init(&bot);
    CHECK(bot_build(&bot, &wt));
    MatchStart start = {.scenario = &scenario_migalhas, .seed = 1};
    match_restart(&m, &start, 1);
    match_play_turn(&m, &(Programs){.colony = &bot});

    int total;
    int n = profile_turn(&bot, &m.arena, SIDE_COLONY, m.reports, rows, &total);
    CHECK(n == 2 && strcmp(rows[0].fn->name, "soma") == 0 && strcmp(rows[1].fn->name, "on_turn_started") == 0);
    CHECK(rows[0].steps + rows[1].steps == total && rows[0].steps > rows[1].steps);
    CHECK(rows[0].hot_line == 3 || rows[0].hot_line == 4);
    /* both run once per rat; only on_turn_started asks for memory */
    CHECK(rows[0].calls == rows[1].calls && rows[0].calls > 0);
    CHECK(rows[0].allocs == 0 && rows[1].allocs == rows[1].calls);
    int order[VM_MAX_FUNCS];
    CHECK(profile_keep(rows, n, PROFILE_ALL, total, order) == n);
    CHECK(profile_keep(rows, n, PROFILE_ALLOCS, total, order) == 1 && order[0] == 1);
    CHECK(profile_keep(rows, n, PROFILE_HOT, total, order) == 1 && order[0] == 0);

    Breaks b = {0};
    BreakHit hit;
    CHECK(!breaks_hit(&b, &bot, &m.arena, m.reports, &hit));
    CHECK(breaks_toggle(&b, "bot.c", 8) && !breaks_hit(&b, &bot, &m.arena, m.reports, &hit)); /* never runs */
    CHECK(breaks_toggle(&b, "bot.c", 12) && breaks_hit(&b, &bot, &m.arena, m.reports, &hit));
    CHECK(m.arena.units[hit.unit].id == 2 && hit.which == 1 && strstr(hit.vars, "k=1225") != NULL);
    breaks_shift(&b, "bot.c", 9, 2);
    int lines[BREAKS_MAX];
    CHECK(breaks_in(&b, "bot.c", lines) == 2 && lines[0] == 8 && lines[1] == 14);
    breaks_shift(&b, "bot.c", 10, -4); /* its line was deleted */
    CHECK(breaks_in(&b, "bot.c", lines) == 1);
    CHECK(breaks_toggle(&b, "bot.c", 8) && b.count == 0);
    /* memory regions: the same one toggles, another adds, and all go at once */
    CHECK(breaks_watch(&b, false, 0, 3) && b.watch_count == 1);
    CHECK(breaks_watch(&b, true, 7, 7) && b.watch_count == 2);
    CHECK(breaks_watch(&b, false, 0, 3) && b.watch_count == 1);
    breaks_unwatch(&b);
    CHECK(b.watch_count == 0);
    static VmResult trace;
    trace.trace_count = 5;
    trace.trace[0].line = trace.trace[2].line = trace.trace[4].line = 8;
    trace.trace[0].file = 1;
    trace.trace[1].line = 3;
    lines[0] = 8;
    lines[1] = 3;
    CHECK(breaks_trace(&trace, lines, 2, -1, false) == 1);
    CHECK(breaks_trace(&trace, lines, 2, 1, false) == 2);
    CHECK(breaks_trace(&trace, lines, 2, 2, false) == 4);
    CHECK(breaks_trace(&trace, lines, 2, 4, true) == 2);
    CHECK(breaks_trace(&trace, lines, 2, 4, false) == -1);
    CHECK(breaks_trace(&trace, lines, 2, 1, true) == -1);
    bot_free(&bot);
    wt_free(&wt);
}

/* --- from the terminal -------------------------------------------------------------------------- */

static char seen[8192];

static void print(void *ctx, const char *text, ShellTone tone)
{
    (void)ctx;
    (void)tone;
    size_t n = strlen(seen);
    snprintf(seen + n, sizeof seen - n, "%s\n", text);
}

static const char *run(const char *line)
{
    static Shell sh = {.print = print, .width = 56, .height = 60, .in_arena = true};
    seen[0] = 0;
    CHECK(shell_run(&sh, project_arena(), line));
    return seen;
}

static void write_bot(const char *text)
{
    wt_write(&project_arena()->wt, "bot.c", text);
}

static void test_shell_versions(void)
{
    project_forget();
    CHECK(file_make_dir(SCRATCH) && saves_init(SCRATCH, "x", save_file_name) && saves_create(0, "a", 1));
    write_bot("um\ndois\n");
    CHECK(strstr(run("log"), "commit") != NULL);
    CHECK(strstr(run("commit   chega no ninho"), "1") != NULL);
    write_bot("um\ntres\n");
    CHECK(strstr(run("diff"), "-   2  dois\n+   2  tres\n") != NULL);
    project_save(project_arena());
    project_forget(); /* as when the game opens again */
    CHECK(strstr(run("log"), "chega no ninho") != NULL);
    run("restore 1");
    CHECK(strcmp(wt_read(&project_arena()->wt, "bot.c"), "um\ndois\n") == 0);
    run("restore 2"); /* what was there before is a version too */
    CHECK(strcmp(wt_read(&project_arena()->wt, "bot.c"), "um\ntres\n") == 0);
    CHECK(strstr(run("restore 9"), "não existe") != NULL);

    CHECK(strstr(run("export ../fora"), "24") != NULL);
    CHECK(strstr(run("export minha"), "trocas/minha.wt") != NULL);
    write_bot("outra coisa\n");
    run("import minha");
    CHECK(strcmp(wt_read(&project_arena()->wt, "bot.c"), "um\ntres\n") == 0);
    CHECK(strstr(run("import nada"), "nada.wt") != NULL);
    run("desafiar minha");
    battles_forget();
    char name[64];
    commander_name(battles()->foe, name, sizeof name);
    CHECK(battles()->foe.by == BY_VISITOR && strcmp(name, "Visita: minha") == 0);

    char path[SAVE_PATH_BYTES];
    CHECK(saves_shared_path("minha", path, sizeof path));
    file_remove_all(path);
    project_forget();
    battles_forget();
    CHECK(saves_delete(0)); /* the versions and the visitor go with it */
    CHECK(remove_dir(SCRATCH "/trocas") == 0 && remove_dir(SCRATCH "/saves/1") == 0); /* empty */
    saves_close();
    saves_init(NULL, "", save_file_name);
}

void test_versions(void)
{
    test_history();
    test_line_diff();
    test_bot_tests();
    test_profile_and_breaks();
    test_shell_versions();
}
