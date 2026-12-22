#include "test.h"

#include <stdio.h>
#include <string.h>

#include "shell/line.h"
#include "shell/shell.h"

/* The last lines the shell printed, joined by '\n'. */
static char seen[4096];
static ShellTone last_tone;

static void collect(void *ctx, const char *text, ShellTone tone)
{
    (void)ctx;
    last_tone = tone;
    strncat(seen, text, sizeof seen - strlen(seen) - 2);
    strcat(seen, "\n");
}

static Shell sh = {.print = collect, .width = 56, .height = 60};
static Project project; /* no path: nothing is written to disk */

static const char *run(const char *line)
{
    seen[0] = 0;
    if (!shell_run(&sh, &project, line)) {
        strcpy(seen, "(unknown)");
    }
    return seen;
}

static const char *desk_command(int i)
{
    static const char *const names[] = {"ajuda", "arena", "estudio"};
    return i < 3 ? names[i] : NULL;
}

static const char *complete(const char *line)
{
    static char text[256];
    snprintf(text, sizeof text, "%s", line);
    seen[0] = 0;
    shell_complete(&sh, &project, text, sizeof text);
    return text;
}

static const char *explain(const char *line)
{
    seen[0] = 0;
    shell_explain(&sh, &project, line);
    return seen;
}

/* ~ and the project are one tree for cd, and nothing above ~ exists. */
static void test_home_and_back(void)
{
    run("cd arena");
    CHECK(strcmp(run("cd .."), "") == 0);
    CHECK(!sh.in_arena);
    CHECK(strcmp(run("cd .."), "") == 0);
    CHECK(!sh.in_arena);
    run("cd arena/src");
    CHECK(strcmp(run("pwd"), "~/arena/src\n") == 0);
    run("cd ../..");
    CHECK(!sh.in_arena);
    run("cd arena/src/../src");
    CHECK(strcmp(run("ls ../.."), "arena/\n") == 0);
    CHECK(strcmp(run("cat ../../arena/b.c"), "dois\n") == 0);
    CHECK(strcmp(run("cat ~/arena/b.c"), "dois\n") == 0);
    CHECK(strcmp(run("cat /b.c"), "dois\n") == 0);
    run("cd ../../..");
    CHECK(last_tone == TONE_ERROR && strcmp(sh.cwd, "src") == 0);
    run("cat ../../../etc/passwd");
    CHECK(last_tone == TONE_ERROR);
    run("mv b.c ~");
    CHECK(wt_find(&project.wt, "b.c") >= 0);
    run("cd");
    run("touch solto.c"); /* ~ holds only arena/: no file appears out of sight */
    CHECK(strstr(seen, "cd arena") != NULL && wt_find(&project.wt, "solto.c") < 0);
    run("rm -r arena");
    CHECK(wt_find(&project.wt, "b.c") >= 0);
}

static void test_edit_and_explain(void)
{
    run("cd arena");
    CHECK(strcmp(run("edit b.c"), "") == 0 && strcmp(sh.edit, "b.c") == 0);
    sh.edit[0] = 0;
    run("edit src");
    CHECK(last_tone == TONE_ERROR && sh.edit[0] == 0);
    run("edit src/novo.c");
    CHECK(strcmp(sh.edit, "src/novo.c") == 0 && wt_read(&project.wt, "src/novo.c") != NULL);
    run("rm src/novo.c");

    CHECK(strcmp(run("./b.c"), "(unknown)") == 0);
    CHECK(strstr(explain("./b.c"), "build") != NULL && strstr(seen, "edit b.c") != NULL);
    CHECK(strstr(explain("nada.c"), "não existe") != NULL);
    CHECK(strstr(explain("./a.out"), "build") != NULL);
    CHECK(strstr(explain("sl"), "dizer ls?") != NULL);
    CHECK(strstr(explain("biuld"), "dizer build?") != NULL);
    CHECK(strstr(explain("estudo"), "dizer estudio?") != NULL);
    CHECK(strstr(explain("xyzzy"), "ajuda") != NULL);
    CHECK(strstr(explain("int main(void) {"), "estudio") != NULL);
    CHECK(strstr(explain("move(EAST);"), "F2") != NULL);
}

static void test_tab(void)
{
    run("cd");
    CHECK(strcmp(complete("cd a"), "cd arena/") == 0);
    CHECK(strcmp(complete("cd arena/s"), "cd arena/src/") == 0);
    CHECK(strcmp(complete("cat arena/b"), "cat arena/b.c ") == 0);
    CHECK(strcmp(complete("cd arena/b"), "cd arena/b") == 0); /* cd wants folders */
    CHECK(strcmp(complete("tre"), "tree ") == 0);
    CHECK(strcmp(complete("est"), "estudio ") == 0);
    CHECK(strcmp(complete("c"), "c") == 0 && strstr(seen, "cat") != NULL && strstr(seen, "cd") != NULL);
    CHECK(strcmp(complete("comp"), "compil") == 0); /* compile, compilar */
    CHECK(strcmp(complete("cat nada/x"), "cat nada/x") == 0);
    CHECK(strcmp(complete("cat ../../x"), "cat ../../x") == 0);
}

static void test_line_input(void)
{
    static LineInput l;
    char out[LINE_BYTES];
    line_insert(&l, 'a');
    line_insert(&l, 0xE7); /* ç */
    line_insert(&l, 'b');
    line_move(&l, -1);
    line_backspace(&l);
    CHECK(strcmp(l.text, "ab") == 0 && l.at == 1);
    line_delete(&l);
    CHECK(strcmp(l.text, "a") == 0);
    line_enter(&l, out);
    CHECK(strcmp(out, "a") == 0 && l.text[0] == 0);
    line_set(&l, "a");
    line_enter(&l, out); /* a repeated line is kept once */
    line_set(&l, "  ");
    line_enter(&l, out); /* and a blank one, never */
    CHECK(l.past_count == 1);
    line_set(&l, "ls");
    line_enter(&l, out);
    line_set(&l, "rascunho");
    line_recall(&l, 1);
    CHECK(strcmp(l.text, "ls") == 0);
    line_recall(&l, 1);
    CHECK(strcmp(l.text, "a") == 0);
    line_recall(&l, 1);
    CHECK(strcmp(l.text, "a") == 0);
    line_recall(&l, -1);
    line_recall(&l, -1);
    CHECK(strcmp(l.text, "rascunho") == 0);
    for (int i = 0; i < LINE_HISTORY + 5; i++) {
        snprintf(out, sizeof out, "linha %d", i);
        line_set(&l, out);
        line_enter(&l, out);
    }
    CHECK(l.past_count == LINE_HISTORY);
    for (int i = 0; i < LINE_BYTES + 10; i++) {
        line_insert(&l, 0xE9);
    }
    CHECK(strlen(l.text) < LINE_BYTES && strlen(l.text) % 2 == 0);
}

void test_shell(void)
{
    sh.other = desk_command;
    wt_init(&project.wt);
    char prompt[128];

    /* ~ is above the project; ~/arena is its root */
    CHECK(strcmp(run("pwd"), "~\n") == 0);
    CHECK(strcmp(run("ls"), "arena/\n") == 0);
    run("cd arena/");
    CHECK(sh.in_arena);
    run("cd");
    CHECK(!sh.in_arena);
    run("cd ~/arena");
    CHECK(sh.in_arena);
    CHECK(strcmp(run("pwd"), "~/arena\n") == 0);

    CHECK(strcmp(run("mkdir src"), "") == 0);
    CHECK(strcmp(run("touch a.c"), "") == 0);
    CHECK(strcmp(run("ls"), "a.c  src/  \n") == 0 || strcmp(run("ls"), "src/  a.c  \n") == 0);
    run("mv a.c src");
    CHECK(wt_find(&project.wt, "src/a.c") >= 0);
    run("cd src");
    CHECK(strcmp(run("pwd"), "~/arena/src\n") == 0);
    shell_prompt(&sh, prompt, sizeof prompt);
    CHECK(strstr(prompt, "~/arena/src$ ") != NULL);

    /* "rm -r" alone must not delete the folder we are in */
    run("rm -r");
    CHECK(last_tone == TONE_ERROR);
    CHECK(wt_is_dir(&project.wt, "src"));

    /* nothing escapes the project */
    run("cat ../../etc/passwd");
    CHECK(last_tone == TONE_ERROR);
    run("cat");
    CHECK(strcmp(seen, "cat: falta dizer em quê. Exemplo: cat bot.c\n") == 0);
    run("mv a.c");
    CHECK(strstr(seen, "Exemplo: mv") != NULL);

    CHECK(wt_write(&project.wt, "src/a.c", "um\n\ntres") == WT_OK);
    CHECK(strcmp(run("cat a.c"), "um\n\ntres\n") == 0);
    CHECK(strstr(run("tree"), "a.c") != NULL);
    run("cd ..");
    run("cd a.c");
    CHECK(last_tone == TONE_ERROR);
    run("rm src");
    CHECK(wt_is_dir(&project.wt, "src")); /* not empty */
    run("rm -r src");
    CHECK(!wt_is_dir(&project.wt, "src"));
    run("build");
    CHECK(last_tone == TONE_ERROR); /* no on_turn_started */
    CHECK(strstr(run("gcc"), "RatVM") && strstr(seen, "GCC"));
    CHECK(last_tone == TONE_ERROR);
    CHECK(strcmp(run("dance"), "(unknown)") == 0);
    run("mkdir src");
    CHECK(wt_write(&project.wt, "b.c", "dois") == WT_OK);
    test_home_and_back();
    test_edit_and_explain();
    test_tab();
    test_line_input();
    run("cd");
    CHECK(wt_write(&project.wt, "bot.c", "original") == WT_OK);
    strcpy(project.path, "missing-ratos-directory/project.wt");
    run("rm arena/bot.c");
    CHECK(wt_read(&project.wt, "bot.c") != NULL);
    run("rm arena/bot.c"); /* retry saving even if this version is already in memory */
    CHECK(wt_read(&project.wt, "bot.c") != NULL);
    project.path[0] = 0;
    CHECK(strstr(run("rm arena/bot.c"), "restore 1") != NULL);
    CHECK(!wt_read(&project.wt, "bot.c"));
    run("restore 1");
    const char *restored = wt_read(&project.wt, "bot.c");
    CHECK(restored && strcmp(restored, "original") == 0);
    history_free(&project.history);
    wt_free(&project.wt);
}
