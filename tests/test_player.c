#include "test.h"

#include <stdlib.h>
#include <string.h>

#include "arena/api_words.h"
#include "arena/bot.h"
#include "arena/fields.h"
#include "arena/word_card.h"
#include "arena/word_help.h"
#include "core/battles.h"
#include "core/brain.h"
#include "core/catalog.h"
#include "core/conquest.h"
#include "core/diagram.h"
#include "core/farm.h"
#include "core/files.h"
#include "core/guide.h"
#include "core/handbook.h"
#include "core/history.h"
#include "core/matches.h"
#include "core/mission.h"
#include "core/prefs.h"
#include "core/progress.h"
#include "core/project.h"
#include "core/saves.h"
#include "core/story.h"
#include "core/tutorial.h"
#include "scenes/arena/doc_pages.h"
#include "scenes/page_view.h"
#include "term/font.h"
#include "term/grid.h"
#include "term/utf8.h"
#include "vm/vm.h"

/* What surrounds the missions: saves, the tutorial and the handbook. */

#ifdef _WIN32
#include <direct.h>
#define remove_dir _rmdir
#else
#define remove_dir remove
#endif

static const char *const dir = "ratos_test_saves";

static bool drawable(const char *s)
{
    uint32_t cp;
    for (size_t used; (used = utf8_decode(s, &cp)) > 0; s += used) {
        if (cp != '\n' && !font_has_glyph(cp)) {
            fprintf(stderr, "  U+%04X is not in the font\n", (unsigned)cp);
            return false;
        }
    }
    return true;
}

static void write_in(const char *name, const char *text)
{
    char path[200];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    CHECK(file_write(path, text));
}

static void test_field_reset(void)
{
    Project p = {.loaded = true, .path = "test-reset.wt"};
    Worktree recovered;
    wt_init(&recovered);
    file_remove_all(p.path);
    file_remove_all("test-reset.hist");
    CHECK(wt_write(&p.wt, "bot.c", "edited") == WT_OK);
    CHECK(wt_write(&p.wt, "extra.c", "another file") == WT_OK);
    CHECK(project_restart_field(&p, field_battle()) < 0);
    CHECK(project_restart_field(&p, field_run()) < 0);
    CHECK(project_restart_field(&p, 0) == 1);
    CHECK(project_restart_field(&p, 0) == 0);
    CHECK(wt_load(&recovered, p.path));
    CHECK(recovered.count == 1 && strcmp(wt_read(&recovered, "bot.c"), *field_at(0)->starter) == 0);
    history_free(&p.history);
    p.history_loaded = false;
    const Version *v = history_find(project_history(&p), 1);
    CHECK(v && history_read(v, &recovered));
    CHECK(recovered.count == 2 && strcmp(wt_read(&recovered, "extra.c"), "another file") == 0);
    CHECK(wt_read(&recovered, "bot.c") && strcmp(wt_read(&recovered, "bot.c"), "edited") == 0);
    file_remove_all(p.path);
    file_remove_all("test-reset.hist");
    snprintf(p.path, sizeof p.path, "test-reset.wt/missing.wt");
    CHECK(wt_write(&p.wt, "bot.c", "keep this") == WT_OK);
    CHECK(project_restart_field(&p, 0) < 0);
    CHECK(strcmp(wt_read(&p.wt, "bot.c"), "keep this") == 0);
    history_free(&p.history);
    wt_free(&p.wt);
    wt_free(&recovered);
}

static void test_records(void)
{
    const char *path = "ratos_test_record.dat";
    char text[256];
    file_remove_all(path);
    CHECK(!file_read_record(path, text, sizeof text));
    /* Exercise both legacy line endings on every platform, without a backup. */
    static const char *const records[] = {
        "# RatOS farm\nunits=5\n", "# RatOS farm\r\nunits=5\r\n",
        "# RatOS campaign\nlast a\nmission a 1\n", "# RatOS campaign\r\nlast a\r\nmission a 1\r\n",
        "# RatOS save\nname=Ana\ncreated=100\n", "# RatOS save\r\nname=Ana\r\ncreated=100\r\n",
    };
    for (size_t i = 0; i < sizeof records / sizeof records[0]; ++i) {
        CHECK(file_write(path, records[i]));
        CHECK(file_read_record(path, text, sizeof text) && strcmp(text, records[i]) == 0);
        file_remove_all(path);
    }
    CHECK(file_write(path, "# RatOS farm\runits=5\n"));
    CHECK(!file_read_record(path, text, sizeof text));
    file_remove_all(path);
    CHECK(file_write_record(path, "units=1\n") && file_write_record(path, "units=2\n"));
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "units=2\n") != NULL);
    /* Flip each byte, including every header and checksum position. */
    CHECK(file_read(path, text, sizeof text));
    size_t len = strlen(text);
    for (size_t i = 0; i < len; ++i) {
        char damaged[256];
        FILE *bad = fopen(path, "wb");
        CHECK(bad != NULL);
        if (!bad) break;
        strcpy(damaged, text);
        damaged[i] ^= 1;
        CHECK(fwrite(damaged, 1, len, bad) == len);
        fclose(bad);
        CHECK(file_read_record(path, damaged, sizeof damaged) && strstr(damaged, "units=1\n"));
    }
    FILE *restore = fopen(path, "wb");
    CHECK(restore != NULL);
    if (!restore) return;
    fputs(text, restore);
    fclose(restore);
    /* cut short, or changed in the middle: the backup answers */
    char whole[256];
    CHECK(file_read(path, whole, sizeof whole));
    for (int cut = 0; cut < 2; cut++) {
        FILE *f = fopen(path, "wb");
        if (cut == 0) {
            whole[14] = '9';
        } else {
            whole[12] = 0;
        }
        fputs(whole, f);
        fclose(f);
        CHECK(file_read_record(path, text, sizeof text) && strstr(text, "units=1\n") != NULL);
    }
    /* A non-directory parent prevents opening the temporary file. */
    CHECK(!file_write_record("ratos_test_record.dat/child", "new\n"));
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "units=1\n"));
    /* Interrupted between writes, before rotation, and after rotation. */
    file_remove_all(path);
    CHECK(file_write("ratos_test_record.dat.tmp", "partial"));
    CHECK(!file_read_record(path, text, sizeof text));
    file_remove_all("ratos_test_record.dat.tmp");
    CHECK(file_write_record("ratos_test_record.dat.tmp", "first\n"));
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "first\n"));
    file_remove_all("ratos_test_record.dat.tmp");
    CHECK(file_write_record(path, "old\n"));
    CHECK(file_write("ratos_test_record.dat.tmp", "#sealed\npartial"));
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "old\n"));
    file_remove_all("ratos_test_record.dat.tmp");
    CHECK(file_write_record("ratos_test_record.dat.tmp", "next\n"));
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "old\n"));
    CHECK(rename(path, "ratos_test_record.dat.bak") == 0);
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "old\n"));
    CHECK(rename("ratos_test_record.dat.tmp", path) == 0);
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "next\n"));
    /* a file from an older version has no seal */
    FILE *f = fopen(path, "wb");
    fputs("# RatOS farm\nunits=7\n", f);
    fclose(f);
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "units=7") != NULL);
    file_remove_all(path);
    CHECK(!file_read_or_backup(path, text, sizeof text));
}

static void test_saves(void)
{
    char path[700];
    char text[200];
    CHECK(file_make_dir(dir));
    CHECK(saves_init(dir, "Antigo"));
    for (int i = 0; i < SAVE_SLOTS; i++) {
        saves_delete(i); /* left by a run that was interrupted */
    }
    CHECK(saves_enabled() && saves_latest() == -1 && saves_free_slot() == 0);
    CHECK(!save_file_path("x", path, sizeof path)); /* none is open */
    CHECK(!saves_open(0, 1) && !saves_create(SAVE_SLOTS, "x", 1));

    /* two games do not mix */
    CHECK(saves_create(0, "Ana = 1", 100) && saves_current() == 0);
    CHECK(save_file_path("missao1.c", path, sizeof path) && file_write(path, "int a;"));
    saves_info()->seconds = 125.7;
    CHECK(saves_write(200));
    CHECK(saves_create(1, "Bia", 300));
    CHECK(save_file_path("missao1.c", path, sizeof path) && !file_exists(path));
    CHECK(!saves_create(0, "Outra", 400)); /* never over a used slot */
    CHECK(saves_write(200) && saves_latest() == 1); /* a tie, or a clock set back */
    CHECK(saves_write(300));

    /* A failed open must not switch the live game to another slot. */
    CHECK(rename("ratos_test_saves/saves/1", "ratos_test_saves/saves/offline") == 0);
    CHECK(!saves_open(0, 999));
    CHECK(saves_current() == 1 && saves_slot(0)->played_at == 200);
    CHECK(rename("ratos_test_saves/saves/offline", "ratos_test_saves/saves/1") == 0);

    /* everything comes back from the disk */
    CHECK(saves_init(dir, "Antigo"));
    const SaveInfo *a = saves_slot(0);
    CHECK(a->used && strcmp(a->name, "Ana = 1") == 0 && a->created == 100 && a->played_at == 200);
    CHECK((int)a->seconds == 125);
    CHECK(saves_latest() == 1 && saves_free_slot() == 2 && saves_current() == -1);
    CHECK(saves_open(0, 500) && saves_latest() == 0);
    CHECK(save_file_path("missao1.c", path, sizeof path) && file_read(path, text, sizeof text));
    CHECK(strcmp(text, "int a;") == 0);

    CHECK(save_file_path("save.ini", path, sizeof path) && file_read_record(path, text, sizeof text));
    CHECK(strstr(text, "#sealed\n# RatOS save\nformat=2\n") == text);
    CHECK(file_write(path, "name=Ana = 1\ncreated=100\nseconds=125\n"));
    CHECK(saves_init(dir, "Antigo") && saves_open(0, 501));
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "format=2\nname=Ana = 1\n"));
    CHECK(saves_write(502));

    /* Intact checksum, wrong payload: recover the previous profile. */
    CHECK(file_write_record(path, "unrelated\n"));
    CHECK(saves_init(dir, "Antigo") && strcmp(saves_slot(0)->name, "Ana = 1") == 0);
    /* a damaged or missing save.ini does not free the slot */
    CHECK(saves_slot_path(0, "save.ini", path, sizeof path) && remove(path) == 0);
    CHECK(saves_init(dir, "Antigo") && strcmp(saves_slot(0)->name, "Ana = 1") == 0); /* from the .bak */
    file_remove_all(path);
    CHECK(saves_init(dir, "Antigo") && saves_slot(0)->used && strcmp(saves_slot(0)->name, "Save 1") == 0);
    write_in("saves/1/save.ini", "name\nseconds=-5\ntutorial=99999999999\n=\nlixo");
    CHECK(saves_init(dir, "Antigo") && saves_slot(0)->used);
    CHECK(saves_slot(0)->seconds >= 0);

    /* files from before the saves become one, and only once */
    write_in("missao1.c", "int antigo;");
    write_in("fazenda.dat", "units=5\n");
    CHECK(saves_init(dir, "Antigo"));
    CHECK(strcmp(saves_slot(2)->name, "Antigo") == 0);
    CHECK(saves_slot_path(2, "missao1.c", path, sizeof path) && file_read(path, text, sizeof text));
    CHECK(strcmp(text, "int antigo;") == 0);
    CHECK(saves_init(dir, "Antigo") && !saves_slot(3)->used);

    /* deleting clears the slot and closes the game if it was open */
    CHECK(saves_open(2, 550));
    for (int i = 0; i < field_count(); i++) { /* a deleted game leaves no code for the next one */
        field_file_name(i, text, sizeof text);
        CHECK(save_file_path(text, path, sizeof path) && file_write(path, "x") && file_write(path, "y"));
    }
    CHECK(saves_delete(2));
    for (int i = 0; i < field_count(); i++) {
        field_file_name(i, text, sizeof text);
        CHECK(saves_slot_path(2, text, path, sizeof path) && !file_exists(path));
        strcat(path, ".bak");
        CHECK(!file_exists(path));
    }
    CHECK(saves_create(2, "Antigo", 1));
    CHECK(saves_open(2, 600) && saves_delete(2) && saves_current() == -1 && !saves_slot(2)->used);
    CHECK(!file_exists(path));
    CHECK(saves_delete(0) && saves_delete(1));

    /* without a folder the game goes on in memory */
    CHECK(!saves_init(NULL, "x") && !saves_enabled() && !saves_create(0, "x", 1) && !saves_write(1));
    saves_info()->seconds = 3.0;
    CHECK(saves_info()->seconds > 2.0);
}

static void test_save_integrity(void)
{
    const char *box = "ratos_test_integrity";
    char path[700];
    char raw[1024];
    char future_raw[1024];
    CHECK(file_make_dir(box));
    CHECK(saves_init(box, "Antigo"));
    for (int i = 0; i < SAVE_SLOTS; i++) {
        saves_delete(i);
    }

    /* Future format save: recognized, never opened, never overwritten. */
    CHECK(saves_create(0, "Futuro", 1000));
    saves_close();
    CHECK(saves_current() == -1);
    CHECK(saves_slot_path(0, "save.ini", path, sizeof path));
    CHECK(file_write_record(path, "# RatOS save\nformat=99\nname=Futuro\ncreated=1000\nplayed_at=5000\nfuture_field=abc\n"));
    CHECK(file_read(path, future_raw, sizeof future_raw));
    CHECK(saves_init(box, "Antigo"));
    const SaveInfo *s0 = saves_slot(0);
    CHECK(s0->used && s0->incompatible && s0->format == 99 && strcmp(s0->name, "Futuro") == 0);
    CHECK(saves_latest() == -1 && saves_free_slot() == 1);
    CHECK(!saves_open(0, 6000) && saves_current() == -1);
    CHECK(!saves_create(0, "Sobrescrever", 6000));
    CHECK(file_read(path, raw, sizeof raw) && strcmp(raw, future_raw) == 0);

    /* Compatible slot alongside future slot: future slot stays untouched. */
    CHECK(saves_create(1, "Atual", 2000) && saves_latest() == 1);
    CHECK(saves_slot_path(0, "save.ini", path, sizeof path) && file_read(path, raw, sizeof raw));
    CHECK(strcmp(raw, future_raw) == 0);

    /* Empty files, unknown fields, out-of-bounds values and counter caps. */
    static Brain b;
    memset(&b, 0, sizeof b);
    CHECK(save_file_path("campanha.dat", path, sizeof path));
    CHECK(file_write(path, "") && !brain_load(path, &b));
    char camp_payload[1024];
    snprintf(camp_payload, sizeof camp_payload,
             "# RatOS campaign\nunknown_header 1 2 3\nlast inexistente\n"
             "mission %s 1000000 1000000 1000000 1000000 40 1000000 1 2 3 4\n"
             "mission %s 2147483647 0 0 0 10 1\n"
             "mission %s -5 1 1 1 10 1\n"
             "field %s 1000000 12\n"
             "field %s 0 99\n"
             "habit syntax 1000000\nhabit loop 2147483647\n",
             mission_at(0)->id, mission_at(1)->id, mission_at(2)->id,
             field_at(0)->scenario->id, field_at(1)->scenario->id);
    CHECK(file_write_record(path, camp_payload));
    CHECK(brain_load(path, &b));
    CHECK(b.missions[0].passes == 1000000 && b.missions[1].passes == 0 && b.missions[2].passes == 0);
    CHECK(b.fields[0].wins == 1000000 && b.fields[1].wins == 0);
    CHECK(b.habits[HABIT_SYNTAX] == 1000000 && b.habits[HABIT_LOOP] == 0);
    MissionReport pass = {.status = MISSION_PASSED, .steps = 30, .shape = 0xCAFEu};
    MissionReport fail = {.status = MISSION_WRONG_OUTPUT, .shape = 0xBEEFu};
    brain_record(&b, 0, &pass);
    brain_record(&b, 0, &fail);
    brain_record_win(&b, 0, 9);
    CHECK(b.missions[0].passes == 1000000 && b.missions[0].failures == 1000000);
    CHECK(b.fields[0].wins == 1000000 && b.fields[0].best_turns == 9);
    CHECK(b.habits[HABIT_SYNTAX] == 1000000);

    Farm farm = {0};
    CHECK(save_file_path("fazenda.dat", path, sizeof path));
    CHECK(file_write(path, "") && !farm_load(path, &farm));
    CHECK(file_write_record(path, "# RatOS farm\nunits=999999999\nruns=1000000\nunknown=42\nunits=120\n"));
    CHECK(farm_load(path, &farm) && farm.units == 120 && farm.runs == 1000000);
    farm_record(&farm, 0, 2, 86400);
    CHECK(farm.runs == 1000000);

    /* Consecutive recoveries and recovery notice propagation. */
    progress_forget();
    CHECK(save_file_path("campanha.dat", path, sizeof path));
    b.last = 2;
    CHECK(brain_save(path, &b));
    b.last = 3;
    CHECK(brain_save(path, &b));
    FILE *corrupt = fopen(path, "wb");
    CHECK(corrupt != NULL);
    if (corrupt != NULL) {
        fputs("corrompido", corrupt);
        fclose(corrupt);
    }
    CHECK(!saves_info()->recovered);
    CHECK(progress()->last == 2 && saves_info()->recovered);
    b.last = 4;
    CHECK(brain_save(path, &b));
    b.last = 5;
    CHECK(brain_save(path, &b));
    corrupt = fopen(path, "wb");
    CHECK(corrupt != NULL);
    if (corrupt != NULL) {
        fclose(corrupt); /* truncated to 0 bytes */
    }
    progress_forget();
    saves_info()->recovered = false;
    CHECK(progress()->last == 4 && saves_info()->recovered);

    /* Cross-file inconsistencies in battles & conquest. */
    battles_forget();
    conquest_forget();
    matches_forget();
    CHECK(save_file_path("batalhas.dat", path, sizeof path));
    /* foe = BY_SAVE 0 (incompatible future slot), ally = BY_SAVE 5 (empty slot) */
    CHECK(file_write_record(path,
                            "setup 32 0 2 0 99 5\nfoe 2 0\nally 2 5\nfree 1\n"
                            "runs 1000000 500 5\nsolo 1 1000000 10\nextra_line 9 9\n"));
    Battles *bt = battles();
    CHECK(bt->runs == 1000000 && bt->solo == 1000000);
    CHECK(!commander_exists((Commander){BY_SAVE, 0}) && !commander_exists((Commander){BY_SAVE, 5}));
    Battles next = battle_next();
    CHECK(next.foe.by == BY_RIVAL && next.ally.by == BY_NOBODY);

    /* Worktree & history .tmp recovery, trailing garbage rejection, and numbered .bad preservation. */
    Worktree wt, loaded_wt;
    wt_init(&wt);
    wt_init(&loaded_wt);
    CHECK(wt_write(&wt, "bot.c", "void on_turn_started(void) {}\n") == WT_OK);
    char wt_buf[512];
    size_t wt_len = wt_serialize(&wt, wt_buf, sizeof wt_buf - 16);
    CHECK(wt_len > 0);
    memcpy(wt_buf + wt_len, "GARBAGE\n", 9);
    CHECK(!wt_deserialize(&loaded_wt, wt_buf, wt_len + 8));

    char wt_path[700], tmp_path[710], bad0[710], bad1[710];
    snprintf(wt_path, sizeof wt_path, "%s/test_tmp.wt", box);
    snprintf(tmp_path, sizeof tmp_path, "%s.tmp", wt_path);
    CHECK(wt_save(&wt, tmp_path));
    CHECK(wt_load_or_backup(&loaded_wt, wt_path) && wt_read(&loaded_wt, "bot.c") != NULL);
    file_remove_all(wt_path);

    Versions h, loaded_h;
    history_init(&h);
    history_init(&loaded_h);
    CHECK(history_add(&h, &wt, "v1", 1234) == 1);
    snprintf(wt_path, sizeof wt_path, "%s/test_tmp.hist", box);
    snprintf(tmp_path, sizeof tmp_path, "%s.tmp", wt_path);
    CHECK(history_save(&h, tmp_path));
    CHECK(history_load(&loaded_h, wt_path) && loaded_h.count == 1);
    file_remove_all(wt_path);
    history_free(&h);
    history_free(&loaded_h);
    wt_free(&wt);
    wt_free(&loaded_wt);

    /* Consecutive unrecoverable project files keep .bad and .bad.1 instead of overwriting .bad. */
    project_forget();
    progress()->field = 0;
    char f0_name[64];
    field_file_name(0, f0_name, sizeof f0_name);
    CHECK(save_file_path(f0_name, wt_path, sizeof wt_path));
    snprintf(bad0, sizeof bad0, "%s.bad", wt_path);
    snprintf(bad1, sizeof bad1, "%s.bad.1", wt_path);
    remove(bad0);
    remove(bad1);
    CHECK(file_write(wt_path, "broken-first"));
    CHECK(project_arena()->lost);
    project_forget();
    CHECK(file_write(wt_path, "broken-second"));
    CHECK(project_arena()->lost);
    CHECK(file_read(bad0, raw, sizeof raw) && strcmp(raw, "broken-first") == 0);
    CHECK(file_read(bad1, raw, sizeof raw) && strcmp(raw, "broken-second") == 0);
    remove(bad0);
    remove(bad1);
    project_forget();

    /* Preferences backup recovery. */
    Preferences p_in = {.lang = LANG_EN, .settings = {.crt = false, .volume = 3}};
    Preferences p_out = {.lang = LANG_PT, .settings = {.crt = true, .volume = 9}};
    snprintf(wt_path, sizeof wt_path, "%s/settings.ini", box);
    CHECK(prefs_save(wt_path, &p_in));
    p_in.settings.volume = 7;
    CHECK(prefs_save(wt_path, &p_in));
    CHECK(remove(wt_path) == 0); /* primary gone; .bak answers */
    CHECK(prefs_load(wt_path, &p_out) && p_out.lang == LANG_EN && p_out.settings.volume == 3);
    file_remove_all(wt_path);

    /* Clean up isolated fixture completely. */
    progress_forget();
    battles_forget();
    conquest_forget();
    matches_forget();
    project_forget();
    for (int i = 0; i < SAVE_SLOTS; i++) {
        saves_delete(i);
        snprintf(wt_path, sizeof wt_path, "%s/saves/%d", box, i + 1);
        remove_dir(wt_path);
    }
    snprintf(wt_path, sizeof wt_path, "%s/saves", box);
    remove_dir(wt_path);
    snprintf(wt_path, sizeof wt_path, "%s/trocas", box);
    remove_dir(wt_path);
    remove_dir(box);
    saves_init(NULL, "x");
}

static bool speech_fits(Grid *g, const char *text, int cols, int rows)
{
    int used = grid_print_wrapped(g, 0, 0, cols, 40, text, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    if (used > rows || !drawable(text)) {
        fprintf(stderr, "  %d rows of %d: %s\n", used, rows, text);
        return false;
    }
    return true;
}

/* The same first line survives a redraw or a shorter viewport. */
static void test_reading(void)
{
    Grid g;
    CHECK(grid_init(&g, 20, 8));
    Style ink = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    const char *text = "A\nB\nC\nD\nE\nF\nG\nH\nI\nJ";
    CHECK(grid_print_wrapped(NULL, 0, 0, 12, 20, text, ink) == 10);
    for (int height = 5; height >= 1; height--) {
        grid_clear(&g, ink);
        grid_print_slice(&g, 1, 1, 12, 5, height, text, ink);
        CHECK(grid_at_const(&g, 1, 1)->cp == 'F');
        CHECK(grid_at_const(&g, 1, height)->cp == (uint32_t)('E' + height));
        CHECK(grid_at_const(&g, 1, height + 1)->cp == ' ');
    }
    grid_free(&g);
}

static void test_tutorial(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 40));
    Tutorial t;
    tutorial_start(&t, 0);
    while (tutorial_step(&t) != NULL) {
        const TutorialStep *s = tutorial_step(&t);
        /* a step that may happen anywhere must fit the smallest box */
        TutorialBox b = tutorial_box(&t, s->place == AT_ANY ? AT_STUDIO : s->place, 100, 30);
        int step = t.step;
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(s->text[lang] && *s->text[lang] && strlen(s->text[lang]) < 600);
            CHECK(speech_fits(&g, s->text[lang], b.w - 11, tutorial_waits(&t) ? 40 : b.h - 3));
            CHECK(speech_fits(&g, s->ask[lang], b.w - 13, 1));
            CHECK(speech_fits(&g, s->ask[lang], b.w - 4 - 12, 1)); /* folded */
            for (int i = 0; i < s->reaction_count; i++) {
                CHECK(speech_fits(&g, s->reactions[i].text[lang], b.w - 11, b.h - 3));
            }
        }
        CHECK(!tutorial_event(&t, TE_NEVER) && t.step == step);
        for (int i = 0; i < s->reaction_count; i++) {
            CHECK(tutorial_event(&t, s->reactions[i].when) && t.step == step);
            CHECK(tutorial_text(&t, LANG_PT) == s->reactions[i].text[LANG_PT]);
            CHECK(!tutorial_event(&t, s->reactions[i].when)); /* said once */
        }
        t.scroll = 3;
        CHECK(tutorial_event(&t, s->done) && t.step == step + 1 && t.reaction == 0 && t.scroll == 0);
    }
    CHECK(t.step == tutorial_count() && !t.on);
    CHECK(!tutorial_event(&t, TE_CONTINUE) && !tutorial_waits(&t));
    tutorial_start(&t, -7);
    CHECK(tutorial_step(&t) == NULL && tutorial_floor(&t, AT_STUDIO, 27) == 27);

    /* folded, the box gives the scene its rows back */
    tutorial_start(&t, 1);
    const TutorialBox wide = tutorial_box(&t, AT_STUDIO, 144, 48);
    CHECK(wide.w == 104 && wide.y == tutorial_floor(&t, AT_STUDIO, 45));
    const TutorialBox arena = tutorial_box(&t, AT_ARENA, 136, 42);
    CHECK(arena.x + arena.w == 136 && arena.y == tutorial_floor(&t, AT_ARENA, 40));
    int open = tutorial_floor(&t, AT_STUDIO, 27);
    t.folded = true;
    CHECK(tutorial_floor(&t, AT_STUDIO, 27) == 26 && open < 20);
    CHECK(tutorial_floor(&t, AT_ARENA, 28) == 27);
    grid_free(&g);
}

static void test_guide_and_tracks(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 40));

    /* All multi-track live tutorials fit cleanly in 100x30 and advance to completion */
    for (int trk = 0; trk < TRACK_COUNT; trk++) {
        Tutorial t;
        tutorial_start_track(&t, (TutorialTrack)trk, 0, trk != TRACK_CLASSIC);
        CHECK(tutorial_track_count((TutorialTrack)trk) > 0);
        int seen = 0;
        while (tutorial_step(&t) != NULL) {
            const TutorialStep *s = tutorial_step(&t);
            TutorialBox b = tutorial_box(&t, s->place == AT_ANY ? AT_STUDIO : s->place, 100, 30);
            for (int lang = 0; lang < LANG_COUNT; lang++) {
                CHECK(s->text[lang] && *s->text[lang] && strlen(s->text[lang]) < 600);
                CHECK(speech_fits(&g, s->text[lang], b.w - 11, tutorial_waits(&t) ? 40 : b.h - 3));
                CHECK(speech_fits(&g, s->ask[lang], b.w - 13, 1));
                CHECK(speech_fits(&g, s->ask[lang], b.w - 4 - 12, 1));
            }
            CHECK(tutorial_event(&t, s->done));
            seen++;
        }
        CHECK(seen == tutorial_track_count((TutorialTrack)trk) && !t.on);
    }

    /* Academy modules, diagrams, cards and interactive mini-challenges */
    CHECK(guide_module_count() == GUIDE_MODULES && GUIDE_MODULES == 10);
    int quiz_count = 0;
    int tour_count = 0;
    int sandbox_count = 0;
    int whiteboard_count = 0;
    for (int i = 0; i < guide_module_count(); i++) {
        const GuideModule *m = guide_module(i);
        CHECK(m != NULL && m->id != NULL && m->card_count > 0 && m->card_count <= GUIDE_MAX_CARDS);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(m->title[lang] && drawable(m->title[lang]));
            CHECK(m->subtitle[lang] && drawable(m->subtitle[lang]));
            CHECK(m->summary[lang] && drawable(m->summary[lang]));
        }
        for (int c = 0; c < m->card_count; c++) {
            const GuideCard *card = &m->cards[c];
            for (int lang = 0; lang < LANG_COUNT; lang++) {
                CHECK(card->heading[lang] && drawable(card->heading[lang]));
                CHECK(card->body[lang] && drawable(card->body[lang]));
                if (card->diagram[lang] != NULL) {
                    CHECK(drawable(card->diagram[lang]));
                }
            }
            if (card->has_whiteboard) {
                whiteboard_count++;
                CHECK(card->whiteboard > DIAG_NONE && card->whiteboard < DIAG_COUNT);
            }
            if (card->quiz.has_quiz) {
                quiz_count++;
                CHECK(card->quiz.correct >= 0 && card->quiz.correct < GUIDE_QUIZ_CHOICES);
                for (int lang = 0; lang < LANG_COUNT; lang++) {
                    CHECK(drawable(card->quiz.question[lang]));
                    CHECK(drawable(card->quiz.ok_reply[lang]));
                    CHECK(drawable(card->quiz.wrong_reply[lang]));
                    for (int k = 0; k < GUIDE_QUIZ_CHOICES; k++) {
                        CHECK(drawable(card->quiz.choices[k][lang]));
                    }
                }
            }
            if (card->launches_tour) {
                tour_count++;
                CHECK(card->tour >= 0 && card->tour < TRACK_COUNT);
                for (int lang = 0; lang < LANG_COUNT; lang++) {
                    CHECK(card->tour_cta[lang] && drawable(card->tour_cta[lang]));
                }
            }
            if (card->launches_sandbox) {
                sandbox_count++;
                for (int lang = 0; lang < LANG_COUNT; lang++) {
                    CHECK(card->tour_cta[lang] && drawable(card->tour_cta[lang]));
                }
            }
        }
    }
    CHECK(quiz_count >= 7 && tour_count == TRACK_COUNT && sandbox_count >= 1 && whiteboard_count >= 8);

    /* Familiarity check-in questions (Terminal, Editor, Coding) & all 3x3x3 recommendations */
    for (int q = 0; q < GUIDE_CHECKIN_QUESTIONS; q++) {
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(guide_checkin_question(q, (Lang)lang)));
            for (int lv = 0; lv < FAMILIARITY_LEVELS; lv++) {
                CHECK(drawable(guide_checkin_choice(q, lv, (Lang)lang)));
                CHECK(drawable(guide_level_short(q, lv, (Lang)lang)));
            }
        }
    }
    for (int tl = 0; tl < FAMILIARITY_LEVELS; tl++) {
        for (int el = 0; el < FAMILIARITY_LEVELS; el++) {
            for (int cl = 0; cl < FAMILIARITY_LEVELS; cl++) {
                GuideRecommendation rec = guide_recommend(tl, el, cl);
                CHECK(rec.start_module >= 0 && rec.start_module < GUIDE_MODULES);
                CHECK(rec.recommended != 0);
                for (int lang = 0; lang < LANG_COUNT; lang++) {
                    CHECK(rec.badge[lang] && drawable(rec.badge[lang]));
                    CHECK(rec.welcome[lang] && drawable(rec.welcome[lang]));
                }
            }
        }
    }
    CHECK(guide_recommend(0, 0, 0).start_module == GUIDE_MOD_PROGRAMMING);
    CHECK(guide_recommend(0, 0, 0).suggested_level == LEVEL_BEGINNER);
    CHECK((guide_recommend(0, 0, 0).recommended & (1u << GUIDE_MOD_EDITOR)) != 0);
    CHECK((guide_recommend(0, 0, 0).recommended & (1u << GUIDE_MOD_VISION)) != 0);
    CHECK(guide_recommend(2, 0, 1).start_module == GUIDE_MOD_EDITOR);
    CHECK(guide_recommend(2, 2, 2).start_module == GUIDE_MOD_ARENA);
    CHECK(guide_recommend(2, 2, 2).suggested_level == LEVEL_ADVANCED);

    /* Familiarity preferences round-trip through settings.ini */
    const char *path = "test-prefs-guide.ini";
    file_remove_all(path);
    Preferences out = {0};
    out.lang = LANG_PT;
    out.settings.onboarded = true;
    out.settings.term_level = 1;
    out.settings.editor_level = 2;
    out.settings.code_level = 2;
    CHECK(prefs_save(path, &out));
    Preferences in = {0};
    CHECK(prefs_load(path, &in));
    CHECK(in.settings.onboarded && in.settings.term_level == 1 && in.settings.editor_level == 2 &&
          in.settings.code_level == 2);
    file_remove_all(path);

    grid_free(&g);
}

/* --- handbook ------------------------------------------------------------------- */

static int32_t sample_input(void *ctx, const int32_t *args, int argc)
{
    (void)args;
    (void)argc;
    int *input = ctx;
    int value = *input;
    *input = -1;
    return value;
}

/* The indented lines of a page, as a program. */
static bool code_runs(const char *body, int input)
{
    static char code[8192];
    static VmResult result;
    static const VmHostFunc funcs[] = {{"ler", 0, false, sample_input}};
    const VmHost host = {funcs, 1, NULL, 0, &input, 0};
    bool whole = strstr(body, "int main(void)") != NULL;
    size_t n = (size_t)snprintf(code, sizeof code, "%s", whole ? "" : "#include <stdio.h>\n#include <stdlib.h>\nint main(void) {\n");
    while (*body != 0) {
        size_t len = strcspn(body, "\n");
        if (strncmp(body, "  ", 2) == 0) {
            n += (size_t)snprintf(code + n, sizeof code - n, "%.*s\n", (int)len, body);
        }
        body += len + (body[len] == '\n');
    }
    snprintf(code + n, sizeof code - n, "%s", whole ? "" : "return 0;\n}\n");
    VmFile file = {"pagina.c", code};
    int program = vm_compile(&file, 1, &host, &result);
    if (program) vm_call(program, "main", NULL, 0, 100000, &result);
    if (!program || !result.ok) {
        char line[VM_MSG_BYTES + 96];
        vm_format_diag(&result.diag, "", line, sizeof line);
        fprintf(stderr, "  %s\n", line);
        return false;
    }
    return true;
}

static bool code_lines_fit(const char *body)
{
    for (; *body != 0; body += strcspn(body, "\n"), body += *body == '\n') {
        char line[512];
        snprintf(line, sizeof line, "%.*s", (int)strcspn(body, "\n"), body);
        if (strncmp(line, "  ", 2) == 0 && utf8_length(line) > 62) {
            fprintf(stderr, "  too wide: %s\n", line);
            return false;
        }
    }
    return true;
}

/* shared() only reads a place; writing is share(i, value). A page that
 * assigns to shared() teaches a call that does not compile. */
static void no_shared_assignment(const char *body)
{
    for (const char *p = strstr(body, "shared("); p != NULL; p = strstr(p + 7, "shared(")) {
        const char *close = strchr(p, ')');
        if (close == NULL) {
            continue;
        }
        const char *q = close + 1;
        while (*q == ' ') {
            q++;
        }
        if (*q == '=' && q[1] != '=') {
            fprintf(stderr, "  shared() assigned; use share(): %s\n", p);
            CHECK(false);
        }
    }
}

static void test_handbook(void)
{
    int found[HANDBOOK_MOST_PAGES];
    const char *links[] = {"programacao", "ratos", "guia-arena", "guia-historia", "terminal", "travou", "arena", "teclas"};
    for (size_t k = 0; k < sizeof links / sizeof links[0]; k++) {
        CHECK(strcmp(handbook_page(handbook_index(links[k]))->id, links[k]) == 0);
    }
    CHECK(handbook_count() <= HANDBOOK_MOST_PAGES);
    for (int i = 0; i < handbook_count(); i++) {
        const HandbookPage *p = handbook_page(i);
        CHECK(handbook_index(p->id) == i);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(p->title[lang] && *p->title[lang] && p->body[lang] && *p->body[lang]);
            CHECK(drawable(p->title[lang]) && drawable(p->body[lang]) && code_lines_fit(p->body[lang]));
            CHECK(utf8_length(p->title[lang]) <= 30);
            no_shared_assignment(p->body[lang]);
            if (p->code && (!code_runs(p->body[lang], -1) || !code_runs(p->body[lang], 3))) {
                fprintf(stderr, "  handbook page %s, language %d\n", p->id, lang);
                CHECK(false);
            }
        }
    }
    CHECK(handbook_find("", LANG_PT, found) == handbook_count());
    CHECK(handbook_find("FUNCOES", LANG_PT, found) > 0 && found[0] == handbook_index("funcoes"));
    CHECK(handbook_find("malloc", LANG_EN, found) > 0 && found[0] == handbook_index("heap"));
    CHECK(handbook_find("gcc", LANG_PT, found) > 0);
    CHECK(handbook_find("gcc", LANG_EN, found) > 0);
    CHECK(handbook_find("xyzzy", LANG_PT, found) == 0);
}

/* The Arena's own pages, on F4, as wide as the handbook's. */
static void test_docs(void)
{
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int i = 0; i < arena_doc_count(); i++) {
            CHECK(drawable(arena_doc_title(i)) && utf8_length(arena_doc_title(i)) <= 30);
            CHECK(drawable(arena_doc_body(i)) && code_lines_fit(arena_doc_body(i)));
            no_shared_assignment(arena_doc_body(i));
        }
    }
    i18n_set_lang(LANG_PT);
}

static void row_text(const Grid *g, int y, int w, char *out, size_t size)
{
    size_t n = 0;
    out[0] = 0;
    for (int x = 0; x < w && n + 6 < size; x++) {
        char ch[8];
        utf8_encode(grid_at_const(g, x, y)->cp, ch);
        n += (size_t)snprintf(out + n, size - n, "%s", ch);
    }
}

/* A page longer than the window scrolls to its last line; the old fixed
 * grid stopped at 200 rows and cut the API catalog short. */
static void test_page_view(void)
{
    static char body[8192];
    size_t n = (size_t)snprintf(body, sizeof body, "# Titulo\n");
    for (int i = 0; i < 320; i++) {
        n += (size_t)snprintf(body + n, sizeof body - n, "linha %d do texto\n", i);
    }
    snprintf(body + n, sizeof body - n, "  int fim = 1;\n");
    Grid g;
    CHECK(grid_init(&g, 40, 10));
    grid_clear(&g, style_of(PAL_BG, PAL_BG, ATTR_NONE));
    int scroll = 0;
    page_view_draw(&g, 0, 0, 38, 8, body, &scroll);
    char row[128];
    row_text(&g, 0, 38, row, sizeof row);
    CHECK(strstr(row, "Titulo") != NULL);
    CHECK(scroll == 0);
    CHECK(grid_at_const(&g, 38, 7)->cp == 0x2193);
    scroll = 9999;
    page_view_draw(&g, 0, 0, 38, 8, body, &scroll);
    CHECK(scroll == 322 - 8);
    row_text(&g, 7, 38, row, sizeof row);
    CHECK(strstr(row, "int fim = 1;") != NULL);
    CHECK(grid_at_const(&g, 38, 0)->cp == 0x2191);
    grid_free(&g);
}

/* One table for the API, and every word gets a short help without a match. */
static void test_api_words(void)
{
    CHECK(api_words_complete());
    int count = 0;
    const ApiWord *words = api_words(&count);
    CHECK(count > 50);
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int i = 0; i < count; i++) {
            char help[512];
            if (!word_help_basic(words[i].name, help, sizeof help) || help[0] == 0 || strcmp(help, words[i].name) == 0) {
                fprintf(stderr, "  no basic help for %s\n", words[i].name);
                CHECK(false);
            }
        }
    }
    i18n_set_lang(LANG_PT);
    char help[512];
    CHECK(word_help_basic("FARM", help, sizeof help) && strstr(help, "fazenda") != NULL);
    CHECK(word_help_basic("SPIKE", help, sizeof help) && strstr(help, "espinho") != NULL);
    CHECK(word_help_basic("FLOW", help, sizeof help) && strstr(help, "Corrente") != NULL);
    CHECK(word_help_basic("CARTOGRAPHY", help, sizeof help) && strstr(help, "route()") != NULL);
    CHECK(word_help_basic("share", help, sizeof help) && strstr(help, "mural") != NULL);
    CHECK(!word_help_basic("nao_existe", help, sizeof help));
}

/* Copies the words separated by single spaces, whatever the line breaks. */
static void normalize(const char *in, char *out, size_t size)
{
    size_t n = 0;
    bool space = false;
    for (; *in != 0 && n + 2 < size; in++) {
        if (*in == ' ' || *in == '\n' || *in == '\r' || *in == '\t') {
            space = n > 0;
        } else {
            if (space) {
                out[n++] = ' ';
                space = false;
            }
            out[n++] = *in;
        }
    }
    out[n] = 0;
}

/* The catalog is made from the API: no word, and no help, may be missing from it. */
static void test_catalog(void)
{
    static char flat[64 * 1024];
    static char wanted[1024];
    int count = 0;
    const KnownWord *words = bot_words(&count);
    CHECK(count > 50);
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        const char *body = arena_doc_body(arena_doc_catalog());
        normalize(body, flat, sizeof flat);
        char help[512];
        for (int i = 0; i < count; i++) {
            if (strstr(body, words[i].name) == NULL) {
                fprintf(stderr, "  %s is missing from the catalog\n", words[i].name);
                CHECK(strstr(body, words[i].name) != NULL);
            }
            CHECK(word_help_basic(words[i].name, help, sizeof help));
            normalize(help, wanted, sizeof wanted);
            if (strstr(flat, wanted) == NULL) {
                fprintf(stderr, "  the catalog has no help for %s\n", words[i].name);
                CHECK(strstr(flat, wanted) != NULL);
            }
        }
    }
    i18n_set_lang(LANG_PT);
}

static void test_key_names(void)
{
    char out[200];
    i18n_key_names("F5 roda", out, sizeof out);
    CHECK(strcmp(out, "F5 roda") == 0);
    i18n_show_ctrl_keys(true);
    i18n_key_names("F5 roda (F6), F11 e Ctrl+F1..F4, 0xF5 e F7/F8", out, sizeof out);
    CHECK(strcmp(out, "^5 roda (^6), F11 e Ctrl+F1..F4, 0xF5 e ^7/^8") == 0);
    CHECK(strncmp(tr(S_STUDIO_HELP), "^5", 2) == 0);
    i18n_show_ctrl_keys(false);
    CHECK(strncmp(tr(S_STUDIO_HELP), "F5", 2) == 0);
}

/* Every API word gets a card; the ones with extra lines show them. */
static void test_word_card(void)
{
    char card[4096];
    CHECK(word_card("share", card, sizeof card) > 0);
    CHECK(strstr(card, "shared(0)") != NULL); /* the example */
    CHECK(strstr(card, "grab") != NULL);      /* what to read next */
    CHECK(word_card("shared", card, sizeof card) > 0 && strstr(card, "share(") != NULL);
    CHECK(word_card("move", card, sizeof card) > 0 && strstr(card, "move(") != NULL);
    /* where it is used, and the module it comes from */
    char want[96];
    snprintf(want, sizeof want, tr(S_CARD_MODULE), module_name(MOD_SPELLS));
    CHECK(word_card("cast", card, sizeof card) > 0 && strstr(card, want) != NULL);
    CHECK(word_card("on_spells", card, sizeof card) > 0 && strstr(card, tr(S_CARD_WHERE_RUN)) != NULL);
    CHECK(word_card("look", card, sizeof card) > 0 && strstr(card, tr(S_CARD_WHERE_RUN)) == NULL &&
          strstr(card, tr(S_CARD_WHERE_COLONY)) == NULL);
    CHECK(word_card("nao_existe", card, sizeof card) == 0 && card[0] == 0);
    int count = 0;
    const KnownWord *words = bot_words(&count);
    for (int i = 0; i < count; i++) {
        if (word_card(words[i].name, card, sizeof card) == 0) {
            fprintf(stderr, "  no card for %s\n", words[i].name);
            CHECK(word_card(words[i].name, card, sizeof card) > 0);
        }
    }
}

static void test_cp_catalog(void)
{
    static const char *const sols[CATALOG_PROBLEMS] = {
        /* 0: Two Sum */
        "#include <stdio.h>\nint main(void){int n=ler(),t=ler(),a[24];for(int i=0;i<n;i++)a[i]=ler();"
        "for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(a[i]+a[j]==t){printf(\"%d %d\\n\",i,j);return 0;}"
        "printf(\"-1 -1\\n\");return 0;}\n",
        /* 1: Stock */
        "#include <stdio.h>\nint main(void){int n=ler(),low=ler(),best=0;for(int i=1;i<n;i++){int p=ler();"
        "if(p-low>best)best=p-low;if(p<low)low=p;}printf(\"%d\\n\",best);return 0;}\n",
        /* 2: Valid Parentheses */
        "#include <stdio.h>\nint main(void){int n=ler(),s[24],top=0;for(int i=0;i<n;i++){int t=ler();"
        "if(t>0)s[top++]=t;else{if(top==0||s[top-1]!=-t){printf(\"0\\n\");return 0;}top--;}}"
        "printf(\"%d\\n\",top==0?1:0);return 0;}\n",
        /* 3: Binary Search */
        "#include <stdio.h>\nint main(void){int n=ler(),t=ler(),a[24];for(int i=0;i<n;i++)a[i]=ler();"
        "int lo=0,hi=n-1;while(lo<=hi){int m=lo+(hi-lo)/2;if(a[m]==t){printf(\"%d\\n\",m);return 0;}"
        "if(a[m]<t)lo=m+1;else hi=m-1;}printf(\"-1\\n\");return 0;}\n",
        /* 4: Kadane */
        "#include <stdio.h>\nint main(void){int n=ler(),cur=ler(),best=cur;for(int i=1;i<n;i++){int x=ler();"
        "cur=cur+x>x?cur+x:x;if(cur>best)best=cur;}printf(\"%d\\n\",best);return 0;}\n",
        /* 5: Single Number */
        "#include <stdio.h>\nint main(void){int n=ler(),x=0;for(int i=0;i<n;i++)x^=ler();printf(\"%d\\n\",x);return 0;}\n",
        /* 6: Climbing Stairs */
        "#include <stdio.h>\nint main(void){int n=ler(),a=1,b=1;for(int i=2;i<=n;i++){int c=a+b;a=b;b=c;}"
        "printf(\"%d\\n\",b);return 0;}\n",
        /* 7: Move Zeroes */
        "#include <stdio.h>\nint main(void){int n=ler(),a[24],pos=0;for(int i=0;i<n;i++){int x=ler();if(x!=0)a[pos++]=x;}"
        "while(pos<n)a[pos++]=0;for(int i=0;i<n;i++)printf(\"%d%c\",a[i],i+1==n?'\\n':' ');return 0;}\n",
        /* 8: Container With Most Water */
        "#include <stdio.h>\nint main(void){int n=ler(),h[24];for(int i=0;i<n;i++)h[i]=ler();"
        "int l=0,r=n-1,best=0;while(l<r){int mn=h[l]<h[r]?h[l]:h[r];int ar=mn*(r-l);if(ar>best)best=ar;"
        "if(h[l]<h[r])l++;else r--;}printf(\"%d\\n\",best);return 0;}\n",
        /* 9: Product Except Self */
        "#include <stdio.h>\nint main(void){int n=ler(),a[24],out[24];for(int i=0;i<n;i++)a[i]=ler();"
        "int p=1;for(int i=0;i<n;i++){out[i]=p;p*=a[i];}p=1;for(int i=n-1;i>=0;i--){out[i]*=p;p*=a[i];}"
        "for(int i=0;i<n;i++)printf(\"%d%c\",out[i],i+1==n?'\\n':' ');return 0;}\n",
        /* 10: House Robber */
        "#include <stdio.h>\nint main(void){int n=ler(),p2=0,p1=0;for(int i=0;i<n;i++){int t=p2+ler();"
        "int c=t>p1?t:p1;p2=p1;p1=c;}printf(\"%d\\n\",p1);return 0;}\n",
        /* 11: Coin Change */
        "#include <stdio.h>\nint main(void){int n=ler(),amt=ler(),c[8],dp[64];for(int i=0;i<n;i++)c[i]=ler();"
        "for(int a=0;a<=amt;a++)dp[a]=999999;dp[0]=0;for(int a=1;a<=amt;a++)for(int i=0;i<n;i++)"
        "if(c[i]<=a&&dp[a-c[i]]+1<dp[a])dp[a]=dp[a-c[i]]+1;printf(\"%d\\n\",dp[amt]>=999999?-1:dp[amt]);return 0;}\n",
        /* 12: LIS */
        "#include <stdio.h>\nint main(void){int n=ler(),a[24],dp[24],best=0;for(int i=0;i<n;i++)a[i]=ler();"
        "for(int i=0;i<n;i++){dp[i]=1;for(int j=0;j<i;j++)if(a[j]<a[i]&&dp[j]+1>dp[i])dp[i]=dp[j]+1;"
        "if(dp[i]>best)best=dp[i];}printf(\"%d\\n\",best);return 0;}\n",
        /* 13: Jump Game */
        "#include <stdio.h>\nint main(void){int n=ler(),reach=0;for(int i=0;i<n;i++){int j=ler();"
        "if(i>reach){printf(\"0\\n\");return 0;}if(i+j>reach)reach=i+j;}printf(\"1\\n\");return 0;}\n",
        /* 14: Subarray Sum Equals K */
        "#include <stdio.h>\nint main(void){int n=ler(),k=ler(),a[24],ans=0;for(int i=0;i<n;i++)a[i]=ler();"
        "for(int i=0;i<n;i++){int s=0;for(int j=i;j<n;j++){s+=a[j];if(s==k)ans++;}}printf(\"%d\\n\",ans);return 0;}\n",
        /* 15: Unique Paths */
        "#include <stdio.h>\nint main(void){int m=ler(),n=ler(),dp[16][16];"
        "for(int r=0;r<m;r++)for(int c=0;c<n;c++)dp[r][c]=(r==0||c==0)?1:dp[r-1][c]+dp[r][c-1];"
        "printf(\"%d\\n\",dp[m-1][n-1]);return 0;}\n",
        /* 16: Trapping Rain Water */
        "#include <stdio.h>\nint main(void){int n=ler(),h[24];for(int i=0;i<n;i++)h[i]=ler();"
        "int l=0,r=n-1,lm=0,rm=0,w=0;while(l<r){if(h[l]<h[r]){if(h[l]>=lm)lm=h[l];else w+=lm-h[l];l++;}"
        "else{if(h[r]>=rm)rm=h[r];else w+=rm-h[r];r--;}}printf(\"%d\\n\",w);return 0;}\n",
        /* 17: Edit Distance */
        "#include <stdio.h>\nint main(void){int la=ler(),lb=ler(),a[12],b[12],dp[16][16];"
        "for(int i=0;i<la;i++)a[i]=ler();for(int i=0;i<lb;i++)b[i]=ler();"
        "for(int i=0;i<=la;i++)dp[i][0]=i;for(int j=0;j<=lb;j++)dp[0][j]=j;"
        "for(int i=1;i<=la;i++)for(int j=1;j<=lb;j++){if(a[i-1]==b[j-1])dp[i][j]=dp[i-1][j-1];"
        "else{int m=dp[i-1][j]<dp[i][j-1]?dp[i-1][j]:dp[i][j-1];if(dp[i-1][j-1]<m)m=dp[i-1][j-1];dp[i][j]=1+m;}}"
        "printf(\"%d\\n\",dp[la][lb]);return 0;}\n",
        /* 18: Jump Game II */
        "#include <stdio.h>\nint main(void){int n=ler(),a[24];for(int i=0;i<n;i++)a[i]=ler();"
        "int j=0,end=0,far=0;for(int i=0;i<n-1;i++){if(i+a[i]>far)far=i+a[i];if(i==end){j++;end=far;}}"
        "printf(\"%d\\n\",j);return 0;}\n",
        /* 19: 0/1 Knapsack */
        "#include <stdio.h>\nint main(void){int n=ler(),cap=ler(),dp[32];for(int c=0;c<=cap;c++)dp[c]=0;"
        "for(int i=0;i<n;i++){int w=ler(),v=ler();for(int c=cap;c>=w;c--)if(dp[c-w]+v>dp[c])dp[c]=dp[c-w]+v;}"
        "printf(\"%d\\n\",dp[cap]);return 0;}\n",
    };
    CHECK(catalog_count() == CATALOG_PROBLEMS);
    int counts[CAT_DIFF_COUNT] = {0};
    for (int i = 0; i < catalog_count(); i++) {
        const CatalogProblem *cp = catalog_at(i);
        CHECK(cp != NULL && catalog_find(cp->mission.id) == i);
        counts[cp->diff]++;
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(cp->mission.title[lang]));
            CHECK(drawable(cp->mission.brief[lang]));
            CHECK(drawable(cp->mission.hint[lang]));
            CHECK(drawable(cp->example[lang]));
            VmDiag diag;
            CHECK(mission_compiles(&cp->mission, cp->starter_lang[lang], &diag));
        }
        MissionReport rep;
        mission_check(&cp->mission, sols[i], &rep);
        if (rep.status != MISSION_PASSED) {
            fprintf(stderr, "  catalog problem %d (%s) failed: status=%d %s\n", i, cp->mission.id, rep.status, rep.feedback);
        }
        CHECK(rep.status == MISSION_PASSED);
    }
    /* Exact 40% Easy / 40% Medium / 20% Hard pyramid */
    CHECK(counts[CAT_EASY] == 8 && counts[CAT_MEDIUM] == 8 && counts[CAT_HARD] == 4);

    /* Achievements & persistence */
    for (int i = 0; i < catalog_achievement_count(); i++) {
        const CatalogAchievement *a = catalog_achievement_at(i);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(a->title[lang]) && drawable(a->desc[lang]));
        }
    }
    CatalogProgress prog;
    memset(&prog, 0, sizeof prog);
    prog.active = -1;
    prog.filter_diff = -1;
    prog.filter_tag = -1;
    for (int i = 0; i < catalog_count(); i++) {
        catalog_record_pass(&prog, i, catalog_at(i)->mission.par - 1);
    }
    CHECK(catalog_solved_count(&prog, -1) == CATALOG_PROBLEMS);
    CHECK(catalog_achievement_unlocked_count(&prog) == CATALOG_ACHIEVEMENTS);
}

static void test_en_starters_and_guide(void)
{
    /* All 32 RatStudio missions have bilingual starters that compile cleanly in EN */
    for (int i = 0; i < mission_count(); i++) {
        const Mission *m = mission_at(i);
        const char *pt = mission_starter(m, LANG_PT);
        const char *en = mission_starter(m, LANG_EN);
        CHECK(pt != NULL && en != NULL && pt[0] != 0 && en[0] != 0);
        CHECK(strcmp(pt, en) != 0);
        VmDiag d_pt, d_en;
        bool ok_pt = mission_compiles(m, pt, &d_pt);
        bool ok_en = mission_compiles(m, en, &d_en);
        if (ok_pt != ok_en) {
            fprintf(stderr, "  starter compile mismatch for %s (pt=%d en=%d line=%d)\n", m->id, ok_pt, ok_en, d_en.line);
            CHECK(false);
        }
    }

    /* Story drama cutscenes, ASCII art, and bilingual starter projects */
    for (int i = 0; i < story_count(); i++) {
        const StoryDrama *d = story_drama_at(i);
        CHECK(d != NULL);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(d->win_next[lang]) && d->win_next[lang][0] != 0);
            CHECK(drawable(d->fail_next[lang]) && d->fail_next[lang][0] != 0);
            for (int b = 0; b < STORY_INTRO_BEATS; b++) {
                CHECK(drawable(d->intro[b].speaker) && drawable(d->intro[b].callsign[lang]) &&
                      drawable(d->intro[b].text[lang]));
            }
            CHECK(drawable(d->epilogue.speaker) && drawable(d->epilogue.callsign[lang]) &&
                  drawable(d->epilogue.text[lang]));
        }
        CHECK(drawable(story_art_at(i)));
        Worktree wt_pt, wt_en;
        wt_init(&wt_pt);
        wt_init(&wt_en);
        i18n_set_lang(LANG_PT);
        story_starter_project(i, &wt_pt);
        i18n_set_lang(LANG_EN);
        story_starter_project(i, &wt_en);
        const char *b_pt = wt_read(&wt_pt, "bot.c");
        const char *b_en = wt_read(&wt_en, "bot.c");
        CHECK(b_pt != NULL && b_en != NULL && strcmp(b_pt, b_en) != 0);
        wt_free(&wt_pt);
        wt_free(&wt_en);
    }
    i18n_set_lang(LANG_PT);

    /* Intelligent onboarding starting-point recommender */
    for (int term = 0; term < 3; term++) {
        for (int ed = 0; ed < 3; ed++) {
            for (int code = 0; code < 3; code++) {
                for (int diff = 0; diff < 4; diff++) {
                    GuideStartPlan plan = guide_start_plan(term, ed, code, diff, 0, 0, 0);
                    CHECK(plan.route >= GUIDE_ROUTE_TUTORIAL && plan.route <= GUIDE_ROUTE_CATALOG);
                    for (int lang = 0; lang < LANG_COUNT; lang++) {
                        CHECK(drawable(plan.where[lang]) && plan.where[lang][0] != 0);
                        CHECK(drawable(plan.rationale[lang]) && plan.rationale[lang][0] != 0);
                        CHECK(drawable(plan.next_tip[lang]) && plan.next_tip[lang][0] != 0);
                    }
                }
            }
        }
    }
    /* Editor-shy coder starts with the Fearless Editor Sandbox module */
    GuideStartPlan ed_new = guide_start_plan(1, 0, 1, 1, 0, 0, 0);
    CHECK(ed_new.route == GUIDE_ROUTE_TUTORIAL && ed_new.tutorial_module == GUIDE_MOD_EDITOR);
    /* Purist expert with Studio cleared should be nudged to Arena/Story/Catalog, not basic guide */
    GuideStartPlan expert = guide_start_plan(2, 2, 2, 3, 15, 0, 0);
    CHECK(expert.route == GUIDE_ROUTE_ARENA || expert.route == GUIDE_ROUTE_STORY || expert.route == GUIDE_ROUTE_CATALOG);
}

static void test_new_modes_persistence(void)
{
    /* Verify unified sealed-record persistence, backup recovery, legacy
     * migration, and future-version protection for both Catalog and Story. */
    char path[SAVE_PATH_BYTES];
    char raw[4096];

    CHECK(file_make_dir(dir));
    CHECK(saves_init(dir, "Antigo"));
    for (int i = 0; i < SAVE_SLOTS; i++) {
        saves_delete(i);
    }
    CHECK(saves_create(0, "Persist", 1000));

    /* 1. Catalog sealed save + reload */
    catalog_forget();
    CatalogProgress *cp = catalog_progress();
    catalog_record_pass(cp, 0, 120);
    CHECK(save_file_path("catalogo.dat", path, sizeof path));
    CHECK(file_read_record(path, raw, sizeof raw) && strstr(raw, "#sealed\n# RatOS catalog\nversion 1\n") == raw);

    catalog_forget();
    cp = catalog_progress();
    CHECK(cp->entry[0].solved && cp->entry[0].best_steps == 120 && !cp->incompatible);

    /* 2. Catalog corruption recovers from .bak and flags saves_info()->recovered */
    catalog_record_pass(cp, 1, 95); /* saves once, rotating prob 0 into .bak */
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        fputs("#sealed\nCORRUPTED PAYLOAD\n", f);
        fclose(f);
    }
    saves_info()->recovered = false;
    catalog_forget();
    cp = catalog_progress();
    CHECK(cp->entry[0].solved && !cp->entry[1].solved && saves_info()->recovered);

    /* 3. Catalog legacy unsealed file migrates cleanly */
    file_remove_all(path);
    CHECK(file_write(path, "done cp_two_sum 88 1\n"));
    catalog_forget();
    cp = catalog_progress();
    CHECK(cp->entry[0].solved && cp->entry[0].best_steps == 88 && cp->entry[0].under_par);

    /* 4. Catalog future version rejected without overwriting */
    file_remove_all(path);
    CHECK(file_write_record(path, "# RatOS catalog\nversion 99\ndone cp_two_sum 10 1\n"));
    catalog_forget();
    cp = catalog_progress();
    CHECK(cp->incompatible && !cp->entry[0].solved);
    CHECK(!catalog_save()); /* must refuse to overwrite future format */
    CHECK(file_read_record(path, raw, sizeof raw) && strstr(raw, "version 99\n") != NULL);

    /* 5. Story sealed save + reload + backup recovery + future version protection */
    story_forget();
    StoryProgress *sp = story_progress();
    story_record_win(sp, 0, 12, 5);
    CHECK(save_file_path("historia.dat", path, sizeof path));
    CHECK(file_read_record(path, raw, sizeof raw) && strstr(raw, "#sealed\n# RatOS story\nversion 1\n") == raw);

    story_forget();
    sp = story_progress();
    CHECK(sp->cleared == 1 && sp->rec[0].best_turns == 12 && !sp->incompatible);

    story_record_win(sp, 1, 18, 4); /* saves once, rotating cleared=1 into .bak */
    f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        fputs("garbage", f);
        fclose(f);
    }
    saves_info()->recovered = false;
    story_forget();
    sp = story_progress();
    CHECK(sp->cleared == 1 && sp->rec[0].best_turns == 12 && saves_info()->recovered);

    file_remove_all(path);
    CHECK(file_write_record(path, "# RatOS story\nversion 99\ncleared 5\n"));
    story_forget();
    sp = story_progress();
    CHECK(sp->incompatible && sp->cleared == 0);
    CHECK(!story_save()); /* must refuse to overwrite future format */
    CHECK(file_read_record(path, raw, sizeof raw) && strstr(raw, "version 99\n") != NULL);

    catalog_forget();
    story_forget();
    saves_delete(0);
    saves_close();
}

static void test_facts_stress(void)
{
    /* 1. Deeply nested parentheses + triple nested loops must not blow the stack */
    char deep[4096];
    int pos = snprintf(deep, sizeof deep,
                       "#include <stdio.h>\nint main(void) {\n"
                       "  int x = ");
    for (int i = 0; i < 40; i++) pos += snprintf(deep + pos, sizeof deep - (size_t)pos, "(1 + ");
    pos += snprintf(deep + pos, sizeof deep - (size_t)pos, "1");
    for (int i = 0; i < 40; i++) pos += snprintf(deep + pos, sizeof deep - (size_t)pos, ")");
    for (int i = 0; i < 120; i++) pos += snprintf(deep + pos, sizeof deep - (size_t)pos, " + 1");
    snprintf(deep + pos, sizeof deep - (size_t)pos,
             ";\n  int s = 0;\n"
             "  for (int i = 0; i < 2; i++)\n"
             "    for (int j = 0; j < 2; j++)\n"
             "      for (int k = 0; k < 2; k++) s += x;\n"
             "  printf(\"%%d\\n\", s);\n  return 0;\n}\n");
    VmResult r;
    vm_run(deep, &r);
    CHECK(r.ok);
    VmFacts f;
    vm_facts(0, &f);
    CHECK(f.nested_loops && !f.recursive && f.loops == 3 && f.prints_variable);

    /* 2. 10-function mutual recursion cycle (f0 -> f1 -> ... -> f9 -> f0) */
    const char *mutual =
        "#include <stdio.h>\n"
        "int f0(int n); int f1(int n); int f2(int n); int f3(int n); int f4(int n);\n"
        "int f5(int n); int f6(int n); int f7(int n); int f8(int n); int f9(int n);\n"
        "int f0(int n) { return n <= 0 ? 0 : f1(n - 1); }\n"
        "int f1(int n) { return n <= 0 ? 1 : f2(n - 1); }\n"
        "int f2(int n) { return n <= 0 ? 2 : f3(n - 1); }\n"
        "int f3(int n) { return n <= 0 ? 3 : f4(n - 1); }\n"
        "int f4(int n) { return n <= 0 ? 4 : f5(n - 1); }\n"
        "int f5(int n) { return n <= 0 ? 5 : f6(n - 1); }\n"
        "int f6(int n) { return n <= 0 ? 6 : f7(n - 1); }\n"
        "int f7(int n) { return n <= 0 ? 7 : f8(n - 1); }\n"
        "int f8(int n) { return n <= 0 ? 8 : f9(n - 1); }\n"
        "int f9(int n) { return n <= 0 ? 9 : f0(n - 1); }\n"
        "int main(void) { int v = f0(12); printf(\"%d\\n\", v); return 0; }\n";
    vm_run(mutual, &r);
    CHECK(r.ok && strcmp(r.output, "2\n") == 0);
    vm_facts(0, &f);
    CHECK(f.recursive && !f.nested_loops && f.functions == 11);
}

static void test_diagrams(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 32));
    for (int d = DIAG_TYPES; d < DIAG_COUNT; d++) {
        DiagramId id = (DiagramId)d;
        int frames = diagram_frame_count(id);
        CHECK(frames >= 2 && frames <= 6);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            Lang l = (Lang)lang;
            const char *title = diagram_title(id, l);
            CHECK(title && *title && drawable(title));
            for (int f = 0; f < frames; f++) {
                const char *cap = diagram_caption(id, f, l);
                CHECK(cap && *cap && drawable(cap));
                /* Full whiteboard render (Academy): verify every glyph drawn is in the font */
                grid_clear(&g, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
                diagram_draw_full(&g, 2, 2, 86, 10, id, f, l);
                int non_space = 0;
                for (int y = 2; y < 12; y++) {
                    for (int x = 2; x < 88; x++) {
                        uint32_t cp = grid_at_const(&g, x, y)->cp;
                        if (cp != ' ' && cp != 0) {
                            non_space++;
                            if (!font_has_glyph(cp)) {
                                fprintf(stderr, "  diagram %d frame %d full: missing glyph U+%04X\n", d, f, (unsigned)cp);
                                CHECK(false);
                            }
                        }
                    }
                }
                CHECK(non_space > 25);

                /* Compact render (RatStudio Ctrl+E panel): also verify font glyphs */
                grid_clear(&g, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
                diagram_draw_compact(&g, 1, 1, 36, 6, id, f, l);
                int compact_non_space = 0;
                for (int y = 1; y < 7; y++) {
                    for (int x = 1; x < 37; x++) {
                        uint32_t cp = grid_at_const(&g, x, y)->cp;
                        if (cp != ' ' && cp != 0) {
                            compact_non_space++;
                            if (!font_has_glyph(cp)) {
                                fprintf(stderr, "  diagram %d frame %d compact: missing glyph U+%04X\n", d, f, (unsigned)cp);
                                CHECK(false);
                            }
                        }
                    }
                }
                CHECK(compact_non_space > 12);
            }
        }
    }
    /* Key mission -> whiteboard mappings */
    CHECK(diagram_for_mission("tipos") == DIAG_TYPES);
    CHECK(diagram_for_mission("soma_v") == DIAG_ARRAYS);
    CHECK(diagram_for_mission("grade") == DIAG_MATRIX);
    CHECK(diagram_for_mission("endereco") == DIAG_POINTERS);
    CHECK(diagram_for_mission("duplica") == DIAG_DYNAMIC);
    CHECK(diagram_for_mission("mapa_din") == DIAG_MATRIX);
    CHECK(diagram_for_mission("pilha") == DIAG_MEMORY_MAP);
    CHECK(diagram_for_mission("labirinto") == DIAG_BFS);
    CHECK(diagram_for_mission("mdc") == DIAG_TRADEOFFS);
    CHECK(diagram_for_mission("inexistente") == DIAG_NONE);
    grid_free(&g);
}

void test_player(void)
{
    test_field_reset();
    test_records();
    test_saves();
    test_save_integrity();
    test_new_modes_persistence();
    test_facts_stress();
    test_reading();
    test_tutorial();
    test_guide_and_tracks();
    test_diagrams();
    test_handbook();
    test_docs();
    test_page_view();
    test_api_words();
    test_catalog();
    test_cp_catalog();
    test_en_starters_and_guide();
    test_word_card();
    test_key_names();
    CHECK(bot_words_complete());
}
