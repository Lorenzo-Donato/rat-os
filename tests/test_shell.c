#include "test.h"

#include <string.h>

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

void test_shell(void)
{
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
    CHECK(strcmp(seen, "cat: ?\n") == 0);
    run("mv a.c");
    CHECK(strcmp(seen, "mv: ?\n") == 0);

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
    CHECK(strcmp(run("dance"), "(unknown)") == 0);
    wt_free(&project.wt);
}
