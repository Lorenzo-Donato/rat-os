/* Rat Worktree: paths, operations, limits and the saved archive. */
#include <stdlib.h>
#include <string.h>

#include "core/worktree.h"
#include "test.h"

static bool resolves(const char *cwd, const char *in, const char *want)
{
    char out[WT_PATH_BYTES];
    return wt_resolve(cwd, in, out, sizeof out) == WT_OK && strcmp(out, want) == 0;
}

static bool refused(const char *cwd, const char *in)
{
    char out[WT_PATH_BYTES];
    return wt_resolve(cwd, in, out, sizeof out) == WT_BAD_PATH;
}

void test_worktree(void)
{
    /* paths resolve inside the project and never above it */
    CHECK(resolves("", "src/main.c", "src/main.c"));
    CHECK(resolves("src", "main.c", "src/main.c"));
    CHECK(resolves("src", "../include/a.h", "include/a.h"));
    CHECK(resolves("src", "/tests", "tests"));
    CHECK(resolves("src/x", "./../..", ""));
    CHECK(resolves("", "a//b/", "a/b"));
    CHECK(refused("", ".."));
    CHECK(refused("src", "../../etc"));
    CHECK(refused("", "C:\\Windows"));
    CHECK(refused("", "a b"));
    CHECK(refused("", "a/b/c/d/e/f"));
    CHECK(refused("", "um_nome_longo_demais_para_o_rato.c"));

    Worktree wt;
    wt_init(&wt);
    CHECK(wt_write(&wt, "bot.c", "int main(void) { return 0; }\n") == WT_OK);
    CHECK(wt_mkdir(&wt, "src") == WT_OK);
    CHECK(wt_mkdir(&wt, "src") == WT_EXISTS);
    CHECK(wt_write(&wt, "src/worker.c", "void work(void) { }\n") == WT_OK);
    CHECK(wt_touch(&wt, "src/soldier.c") == WT_OK);
    CHECK(wt_touch(&wt, "src/soldier.c") == WT_OK);   /* touching again keeps it */
    CHECK(wt_write(&wt, "nada/x.c", "") == WT_NO_PARENT);
    CHECK(wt_write(&wt, "src", "x") == WT_IS_DIR);
    CHECK(wt_write(&wt, "../fora.c", "x") == WT_BAD_PATH);
    CHECK(wt_mkdir(&wt, "src-old") == WT_OK);

    /* a folder comes right before what it holds */
    CHECK(strcmp(wt.nodes[1].path, "src") == 0);
    CHECK(strcmp(wt.nodes[2].path, "src/soldier.c") == 0);
    CHECK(strcmp(wt.nodes[4].path, "src-old") == 0);
    int kids[8];
    CHECK(wt_list(&wt, "src", kids, 8) == 2);
    CHECK(wt_list(&wt, "", kids, 8) == 3);
    CHECK(strcmp(wt_read(&wt, "src/worker.c"), "void work(void) { }\n") == 0);
    CHECK(wt_read(&wt, "src") == NULL && wt_is_dir(&wt, "src") && wt_is_dir(&wt, ""));
    CHECK(strcmp(wt_basename("src/worker.c"), "worker.c") == 0);

    /* moving a folder moves what it holds; never into itself */
    CHECK(wt_move(&wt, "src", "src/inner") == WT_INTO_ITSELF);
    CHECK(wt_move(&wt, "src", "agents") == WT_OK);
    CHECK(wt_read(&wt, "agents/worker.c") != NULL && wt_find(&wt, "src/worker.c") < 0);
    CHECK(wt_move(&wt, "bot.c", "agents/main.c") == WT_OK);
    CHECK(wt_move(&wt, "agents/main.c", "agents/worker.c") == WT_EXISTS);

    /* removing a folder needs it empty, or recursive */
    CHECK(wt_remove(&wt, "agents", false) == WT_NOT_EMPTY);
    CHECK(wt_remove(&wt, "agents/soldier.c", false) == WT_OK);
    CHECK(wt_remove(&wt, "agents/soldier.c", false) == WT_NOT_FOUND);
    size_t before = wt.total;
    CHECK(before > 0);

    /* limits: one file, all bytes, node count */
    char *big = malloc(WT_FILE_MAX + 2);
    memset(big, 'x', WT_FILE_MAX + 1);
    big[WT_FILE_MAX + 1] = 0;
    CHECK(wt_write(&wt, "big.c", big) == WT_TOO_BIG);
    free(big);
    CHECK(wt.total == before);
    Worktree many;
    wt_init(&many);
    char name[16];
    WtError last = WT_OK;
    for (int i = 0; i <= WT_MAX_NODES && last == WT_OK; i++) {
        snprintf(name, sizeof name, "f%d.c", i);
        last = wt_touch(&many, name);
    }
    CHECK(last == WT_FULL && many.count == WT_MAX_NODES);
    wt_free(&many);

    /* the archive round-trips, including tricky text */
    CHECK(wt_write(&wt, "agents/main.c", "linha 1\nF fake 3\nEND\n\n") == WT_OK);
    const char *path = "ratos_test_worktree.wt";
    CHECK(wt_save(&wt, path));
    CHECK(wt_save(&wt, path));   /* a second save keeps a .bak */
    Worktree back;
    wt_init(&back);
    CHECK(wt_load(&back, path));
    CHECK(back.count == wt.count && back.total == wt.total);
    CHECK(strcmp(wt_read(&back, "agents/main.c"), "linha 1\nF fake 3\nEND\n\n") == 0);

    /* a damaged archive changes nothing; the backup still loads */
    FILE *f = fopen(path, "wb");
    fputs("RATWT 1\nF ../../etc/passwd 3\nabc\nEND\n", f);
    fclose(f);
    CHECK(!wt_load(&back, path));
    CHECK(back.count == wt.count);
    Worktree recovered;
    wt_init(&recovered);
    CHECK(wt_load_or_backup(&recovered, path));
    CHECK(wt_read(&recovered, "agents/worker.c") != NULL);
    const char *truncated = "RATWT 1\nF a.c 100\nabc";
    CHECK(!wt_deserialize(&back, truncated, strlen(truncated)));
    const char *no_end = "RATWT 1\nD src\n";
    CHECK(!wt_deserialize(&back, no_end, strlen(no_end)));
    remove(path);
    char bak[64];
    snprintf(bak, sizeof bak, "%s.bak", path);
    remove(bak);

    wt_free(&recovered);
    wt_free(&back);
    wt_free(&wt);
}
