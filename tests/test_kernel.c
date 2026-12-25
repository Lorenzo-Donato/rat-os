/* The RatKernel folder: what comes ready, the player's parts, and what is
 * kept when the folder is written again. Starting it in QEMU is the work
 * of tests/kernel_boot.py. */
#include <stdio.h>
#include <string.h>

#include "core/files.h"
#include "core/mission.h"
#include "core/saves.h"
#include "kernel/build.h"
#include "kernel/stamps.h"
#include "kernel_parts.h"
#include "test.h"

static const char *const answers[KERNEL_PARTS] = KERNEL_ANSWERS;
static const char *const folder = "ratos_test_kernel";
static KernelBuild built; /* large */
static char text[KERNEL_FILE_BYTES];

/* Every file reads as one language, with no mark left over. */
static void test_files(void)
{
    int count[LANG_COUNT] = {0};
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        bool messages = false;
        for (int i = 0; i < kernel_embedded_count; i++) {
            char name[KERNEL_NAME_BYTES];
            if (!kernel_file(i, (Lang)lang, name, sizeof name, text, sizeof text)) {
                continue;
            }
            count[lang]++;
            messages = messages || strcmp(name, "messages.h") == 0;
            CHECK(strstr(text, "@pt") == NULL && strstr(text, "@en") == NULL && strchr(text, '\r') == NULL);
            CHECK(strlen(text) > 100 && text[strlen(text) - 1] == '\n');
            for (int part = 0; part < KERNEL_PARTS; part++) { /* the answers are not given away */
                char own[KERNEL_NAME_BYTES];
                kernel_part_file(part, own, sizeof own);
                CHECK(strcmp(name, own) != 0);
            }
        }
        CHECK(messages);
    }
    CHECK(count[LANG_PT] == count[LANG_EN] && count[LANG_PT] == kernel_embedded_count - 2);
}

static void test_parts(void)
{
    VmDiag diag;
    for (int i = 0; i < KERNEL_PARTS; i++) {
        const Mission *m = mission_at(kernel_part_mission(i));
        CHECK(m->need == NEED_FREESTANDING);
        CHECK(kernel_part_state(i, NULL) == KERNEL_PART_EMPTY);
        CHECK(kernel_part_state(i, m->starter) == KERNEL_PART_FAILS);
        CHECK(kernel_part_state(i, answers[i]) == KERNEL_PART_READY);
    }
    CHECK(kernel_parts_link(answers, &diag));
    /* a helper with the same name in two parts passes both missions, and
     * only shows when they come together */
    const char *const clash[KERNEL_PARTS] = {"int extra(void) { return 1; }\n" CELL_ANSWER, WRITE_ANSWER,
                                             "int extra(void) { return 2; }\n" NUMBER_ANSWER,
                                             SCROLL_ANSWER, PANIC_ANSWER, ENTRY_ANSWER, CLOCK_ANSWER, KEY_ANSWER,
                                             PAGES_ANSWER, FRAME_ANSWER, KMALLOC_ANSWER, KFREE_ANSWER,
                                             PREPARE_ANSWER, NEXT_ANSWER, EDIT_ANSWER, SPLIT_ANSWER, RUN_ANSWER,
                                             MAP_ANSWER, TRANSLATE_ANSWER, FAULT_ANSWER, REQUEST_ANSWER, LOAD_ANSWER};
    CHECK(kernel_part_state(0, clash[0]) == KERNEL_PART_READY && kernel_part_state(2, clash[2]) == KERNEL_PART_READY);
    CHECK(!kernel_parts_link(clash, &diag) && strstr(diag.msg, "extra") != NULL);
    /* with only the first parts, or with a hole in the middle */
    const char *partial[KERNEL_PARTS] = {CELL_ANSWER, WRITE_ANSWER};
    CHECK(kernel_parts_link(partial, &diag));
    partial[KERNEL_PARTS - 1] = LOAD_ANSWER;
    CHECK(kernel_parts_link(partial, &diag));
    /* right answers that a kernel could not have */
    static MissionReport rep;
    static const char *const hosted[] = {"#include <string.h>\n" CELL_ANSWER, "#include <stdio.h>\n" CELL_ANSWER,
        "#include \"video.h\"\nuint16_t celula(char c, int cor) { char s[2] = \"a\"; return cor << 8 | (unsigned char)c | (strlen(s) - 1); }\n"};
    for (int i = 0; i < 3; i++) {
        mission_check(mission_at(kernel_part_mission(0)), hosted[i], &rep);
        CHECK(rep.status == MISSION_MISSING_CONCEPT);
    }
    mission_check(mission_at(kernel_part_mission(0)), "#include <stdint.h>\n#include <stddef.h>\n" CELL_ANSWER, &rep);
    CHECK(rep.status == MISSION_PASSED);
}

static void path_of(const char *name, char *out, size_t size)
{
    snprintf(out, size, "%s/%s", folder, name);
}

static void clean(void)
{
    char path[200];
    char name[KERNEL_NAME_BYTES];
    for (int i = 0; i < kernel_embedded_count; i++) {
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            if (kernel_file(i, (Lang)lang, name, sizeof name, text, sizeof text)) {
                path_of(name, path, sizeof path);
                file_remove_all(path);
            }
        }
    }
    for (int i = 0; i < KERNEL_PARTS; i++) {
        kernel_part_file(i, name, sizeof name);
        path_of(name, path, sizeof path);
        file_remove_all(path);
    }
    path_of(STAMPS_FILE, path, sizeof path);
    file_remove_all(path);
    remove(folder);
}

static void test_folder(void)
{
    char path[200];
    char bak[220];
    clean();
    kernel_write(folder, answers, LANG_PT, &built);
    CHECK(built.state == KERNEL_WRITTEN && built.kept == 0);
    path_of("celula.c", path, sizeof path);
    CHECK(file_read(path, text, sizeof text) && strcmp(text, CELL_ANSWER) == 0);
    /* the player's change to the kernel stays, and is told */
    path_of("kernel.c", path, sizeof path);
    CHECK(file_write(path, "/* mine */\n"));
    const char *const newer[KERNEL_PARTS] = {"/* 2 */\n" CELL_ANSWER, WRITE_ANSWER, NUMBER_ANSWER, SCROLL_ANSWER, PANIC_ANSWER, ENTRY_ANSWER, CLOCK_ANSWER, KEY_ANSWER,
                                             PAGES_ANSWER, FRAME_ANSWER, KMALLOC_ANSWER, KFREE_ANSWER,
                                             PREPARE_ANSWER, NEXT_ANSWER, EDIT_ANSWER, SPLIT_ANSWER, RUN_ANSWER,
                                             MAP_ANSWER, TRANSLATE_ANSWER, FAULT_ANSWER, REQUEST_ANSWER, LOAD_ANSWER};
    kernel_write(folder, newer, LANG_PT, &built);
    CHECK(built.state == KERNEL_WRITTEN && built.kept == 1 && strcmp(built.kept_name, "kernel.c") == 0);
    CHECK(file_read(path, text, sizeof text) && strcmp(text, "/* mine */\n") == 0);
    /* what the player never touched follows the game: here, its language */
    path_of("panic.c", path, sizeof path);
    CHECK(file_read(path, text, sizeof text));
    size_t before = strlen(text);
    kernel_write(folder, newer, LANG_EN, &built);
    CHECK(built.state == KERNEL_WRITTEN && built.kept == 1);
    CHECK(file_read(path, text, sizeof text) && strlen(text) != before);
    /* with no stamps, as in a folder from an older game, nothing is lost */
    path_of(STAMPS_FILE, path, sizeof path);
    CHECK(file_exists(path));
    file_remove_all(path);
    kernel_write(folder, newer, LANG_PT, &built);
    CHECK(built.state == KERNEL_WRITTEN && built.kept > 1);
    /* a part follows RatStudio, and the old one is beside it */
    path_of("celula.c", path, sizeof path);
    CHECK(file_read(path, text, sizeof text) && strcmp(text, newer[0]) == 0);
    snprintf(bak, sizeof bak, "%s.bak", path);
    CHECK(file_read(bak, text, sizeof text) && strcmp(text, CELL_ANSWER) == 0);
    /* a part that is not ready any more leaves the good one there */
    const char *const less[KERNEL_PARTS] = {CELL_ANSWER, WRITE_ANSWER};
    kernel_write(folder, less, LANG_PT, &built);
    CHECK(built.state == KERNEL_WRITTEN);
    path_of("carrega.c", path, sizeof path);
    CHECK(file_read(path, text, sizeof text) && strcmp(text, LOAD_ANSWER) == 0);
    clean();
    kernel_write(folder, less, LANG_PT, &built);
    CHECK(built.state == KERNEL_WRITTEN && !file_exists(path));
    /* the last approved part kept in the folder still counts in the link check */
    const char *const helper = "int auxiliar(void) { return 2; }\n" CELL_ANSWER;
    const char *const third = "int auxiliar(void) { return 1; }\n" NUMBER_ANSWER;
    const char *const older[KERNEL_PARTS] = {CELL_ANSWER, WRITE_ANSWER, third};
    kernel_write(folder, older, LANG_PT, &built);
    CHECK(built.state == KERNEL_WRITTEN);
    const char *const kept_clash[KERNEL_PARTS] = {helper, WRITE_ANSWER};
    kernel_write(folder, kept_clash, LANG_PT, &built);
    CHECK(built.state == KERNEL_CLASH && strstr(built.diag.msg, "auxiliar") != NULL);
    path_of("celula.c", path, sizeof path);
    CHECK(file_read(path, text, sizeof text) && strcmp(text, CELL_ANSWER) == 0);
    path_of("numero.c", path, sizeof path);
    CHECK(file_read(path, text, sizeof text) && strcmp(text, third) == 0);
    clean();
    kernel_write("ratos_no_such/folder", answers, LANG_PT, &built);
    CHECK(built.state == KERNEL_NOT_WRITTEN);
    clean();
}

static void test_save(void)
{
    kernel_build(LANG_PT, &built);
    CHECK(built.state == KERNEL_NO_SAVE);
}

void test_kernel(void)
{
    test_files();
    test_parts();
    test_folder();
    test_save();
}
