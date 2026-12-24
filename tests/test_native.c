/* The native laboratory: what memlab prints, how it is run, and that every
 * allocator serves every load it says it does. */
#include "test.h"

#include <string.h>

#include "memories/native.h"

static NativeLab lab; /* large */

static void test_reading(void)
{
    NativeResult r = {.state = NATIVE_IDLE};
    CHECK(native_read("memlab 1\r\nallocator jemalloc 5.4.0\r\nns 12.5\r\nlive 100\r\npeak 300\r\nafter 200\r\nend\r\n", &r));
    CHECK(r.state == NATIVE_DONE && strcmp(r.version, "jemalloc 5.4.0") == 0 && r.ns > 12.4 && r.ns < 12.6);
    CHECK(r.live == 100 && r.peak == 300 && r.after == 200);
    CHECK(native_read("memlab 1\nallocator system\nsize 24\nsize 24\nsize 104\nsize 200\nsize 1000\nsize 5000\nend\n", &r));
    CHECK(r.state == NATIVE_DONE && r.size[0] == 24 && r.size[5] == 5000);
    CHECK(native_read("memlab 1\nallocator jemalloc\nmissing here\nend\n", &r) && r.state == NATIVE_MISSING);

    static const char *const bad[] = {
        "",
        "end\n",
        "memlab 2\nallocator system\nns 1\nlive 1\nend\n",
        "memlab 1\nallocator system\nns 12\nlive 100\n",          /* cut */
        "memlab 1\nallocator system\nend\n",                       /* measured nothing */
        "memlab 1\nallocator system\nsize 24\nsize 24\nend\n",     /* sizes missing */
        "memlab 1\nallocator system\nns 12\nlive 100\nboo 1\nend\n",
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        r.state = NATIVE_IDLE;
        CHECK(!native_read(bad[i], &r) && r.state == NATIVE_IDLE);
    }
}

/* Runs to the end; the laboratory itself gives up on a program that hangs. */
static void finish(void)
{
    while (lab.running) {
        native_step(&lab);
    }
}

static void test_loads(void)
{
    static const char folder[] = RATOS_MEMLAB_DIR "/";
    memset(&lab, 0, sizeof lab);
    native_open(&lab, folder);
    for (int load = 0; load < NATIVE_LOADS; load++) {
        native_start(&lab, load);
        CHECK(lab.running && lab.result[load][NATIVE_SYSTEM].state == NATIVE_RUNNING);
        finish();
        for (int a = 0; a < NATIVE_ALLOCATORS; a++) {
            const NativeResult *r = &lab.result[load][a];
            const bool ok = native_fits(load, a)
                ? r->state == NATIVE_DONE || (a == NATIVE_JEMALLOC && r->state == NATIVE_MISSING)
                : r->state == NATIVE_UNFIT;
            CHECK(ok);
            if (!ok) {
                fprintf(stderr, "  load %d, allocator %d: state %d\n", load, a, r->state);
            }
        }
        /* everyone was asked for the same */
        const NativeResult *real = &lab.result[load][NATIVE_JEMALLOC];
        CHECK(real->state != NATIVE_DONE || real->live == lab.result[load][NATIVE_SYSTEM].live);
    }
#ifdef RATOS_JEMALLOC
    /* the classes of the real one: those chapter 14 has the player work out */
    const NativeResult *real = &lab.result[NATIVE_CLASSES][NATIVE_JEMALLOC];
    static const int classes[NATIVE_SIZES] = {8, 32, 112, 224, 1024, 5120};
    CHECK(real->state == NATIVE_DONE && strncmp(real->version, "jemalloc 5.", 11) == 0);
    CHECK(memcmp(real->size, classes, sizeof classes) == 0);
#endif
}

static void test_going_wrong(void)
{
    /* leaving in the middle */
    native_start(&lab, NATIVE_HOLES);
    native_stop(&lab);
    CHECK(!lab.running && !lab.process.started && lab.result[NATIVE_HOLES][NATIVE_SYSTEM].state == NATIVE_IDLE);

    /* a program that refuses, and one that is not there */
    static const char *const nonsense[] = {"nothing", "system", NULL};
    Process p = {0};
    CHECK(process_start(&p, lab.program, nonsense));
    while (process_running(&p)) {
    }
    CHECK(p.exit_code == 2);
    native_open(&lab, "no/such/folder/");
    native_start(&lab, NATIVE_SAME);
    finish();
    CHECK(lab.result[NATIVE_SAME][NATIVE_SYSTEM].state == NATIVE_FAILED && lab.result[NATIVE_SAME][NATIVE_ARENA].state == NATIVE_UNFIT);
}

void test_native(void)
{
    test_reading();
    test_loads();
    test_going_wrong();
}
