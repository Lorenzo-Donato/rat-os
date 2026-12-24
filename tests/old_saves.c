/* Matches saved by the game before version 5, taken up by this one. The
 * files in tests/saves were written by the build of 20/12/2026 for Linux
 * x86-64; the ones of versions 1 and 2 have what those versions kept.
 *
 * It is a program of its own, small enough to run in an emulator of other
 * machines: usage: old_saves FOLDER */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/match_save.h"

enum { ROOM = 1 << 20 };

static int failed;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            printf("FAIL %s:%d: %s\n", name, __LINE__, #cond); \
            failed++; \
        } \
    } while (0)

static bool read_file(const char *folder, const char *name, char *out)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%s", folder, name);
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    const size_t n = fread(out, 1, ROOM - 1, f);
    fclose(f);
    size_t kept = 0;
    for (size_t i = 0; i < n; i++) { /* git may write CRLF on Windows */
        if (out[i] != '\r') {
            out[kept++] = out[i];
        }
    }
    out[kept] = 0;
    return kept > 0;
}

static void count(void *ctx, const Match *m)
{
    (void)m;
    ++*(int *)ctx;
}

/* What the generator left in the memory of the first rat, both signs. */
static bool remembers(const Match *m)
{
    bool same = m->arena.colony[SIDE_COLONY].shared[5] == -123456789;
    for (int k = 0; k < ARENA_MEMORY; k++) {
        same = same && m->arena.units[0].memory[k] == (k % 2 ? -1 : 1) * (1000003 * k + 7);
    }
    return same;
}

static void test_file(const char *folder, const char *name, int turns, int rules, bool run)
{
    static char text[ROOM], again[ROOM];
    static Match m; /* large */
    unsigned hash = 0;
    int told = 0;
    if (!read_file(folder, name, text)) {
        printf("FAIL %s: cannot be read\n", name);
        failed++;
        return;
    }
    CHECK(sscanf(text, "match %*d %*u %*u %*u %*d %x", &hash) == 1);
    CHECK(match_load(&m, text, count, &told));
    CHECK(told == turns && m.arena.turn == turns && arena_hash(&m.arena) == hash);
    CHECK(m.arena.field.enabled == rules && m.arena.run == run && remembers(&m));
    /* kept again, it is of the current version, and the same match */
    const size_t n = match_save(&m, again, sizeof again);
    CHECK(n < sizeof again && strncmp(again, "match 5\n", 8) == 0);
    CHECK(match_load(&m, again, NULL, NULL) && arena_hash(&m.arena) == hash && remembers(&m));
    /* another version, another end, a digit that is none, or cut short */
    char *version = text + 6;
    const char was = *version;
    *version = '9';
    CHECK(!match_load(&m, text, NULL, NULL));
    *version = was;
    char *end = strchr(text, '\n');
    char *mark = strstr(text, " 0 ") - 1; /* the last digit of the hash */
    CHECK(mark < end);
    const char digit = *mark;
    *mark = digit == '0' ? '1' : '0';
    CHECK(!match_load(&m, text, NULL, NULL));
    *mark = digit;
    CHECK(match_load(&m, text, NULL, NULL));
    char *world = strchr(end + 1, '\n') + 1;
    const char first = *world;
    *world = 'x';
    CHECK(!match_load(&m, text, NULL, NULL));
    *world = first;
    text[strlen(text) - 1] = 0;
    strrchr(text, '\n')[1] = 0;
    CHECK(!match_load(&m, text, NULL, NULL));
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: old_saves FOLDER\n");
        return 2;
    }
    test_file(argv[1], "match1-run.txt", 50, 0, true);
    test_file(argv[1], "match2-livre.txt", 45, 1, false);
    test_file(argv[1], "match4-run.txt", 60, 0, true);
    test_file(argv[1], "match4-livre.txt", 45, 3, false);
    printf("old saves: %d failed\n", failed);
    return failed != 0;
}
