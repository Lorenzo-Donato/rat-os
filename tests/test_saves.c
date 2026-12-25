/* Saves: slots, records, settings and files that were cut or changed. */
#include <string.h>

#include "arena/fields.h"
#include "battle/battles.h"
#include "progress/brain.h"
#include "battle/conquest.h"
#include "core/farm.h"
#include "core/files.h"
#include "core/history.h"
#include "battle/matches.h"
#include "core/mission.h"
#include "core/prefs.h"
#include "progress/progress.h"
#include "progress/project.h"
#include "core/saves.h"
#include "test.h"
#include "player_tests.h"
#include "progress/save_files.h"

#ifdef _WIN32
#include <direct.h>
#define remove_dir _rmdir
#else
#define remove_dir remove
#endif

const char *const player_dir = "ratos_test_saves";

static int reset_file(Project *p, int field, const char *path)
{
    static char given[WT_FILE_MAX + 1];
    return project_given(field, path, given, sizeof given) ? project_put_back(p, path, given) : -1;
}

static void write_in(const char *name, const char *text)
{
    char path[200];
    snprintf(path, sizeof path, "%s/%s", player_dir, name);
    CHECK(file_write(path, text));
}

void test_field_reset(void)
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
    CHECK(wt_write(&p.wt, "extra.c", "keep me") == WT_OK);
    CHECK(wt_write(&p.wt, "bot.c", "latest edit") == WT_OK);
    CHECK(reset_file(&p, 0, "bot.c") == 2);
    CHECK(reset_file(&p, 0, "bot.c") == 0);
    CHECK(wt_load(&recovered, p.path));
    CHECK(strcmp(wt_read(&recovered, "bot.c"), field_starter(0)) == 0);
    CHECK(strcmp(wt_read(&recovered, "extra.c"), "keep me") == 0);
    history_free(&p.history);
    p.history_loaded = false;
    v = history_find(project_history(&p), 2);
    CHECK(v && history_read(v, &recovered));
    CHECK(strcmp(wt_read(&recovered, "bot.c"), "latest edit") == 0);
    CHECK(reset_file(&p, field_battle(), "bot.c") > 0);
    CHECK(reset_file(&p, field_run(), "bot.c") > 0);
    CHECK(strcmp(wt_read(&p.wt, "extra.c"), "keep me") == 0);
    CHECK(wt_write(&p.wt, "lib.c", "broken") == WT_OK);
    CHECK(reset_file(&p, field_battle(), "lib.c") > 0 && strcmp(wt_read(&p.wt, "lib.c"), "broken") != 0);
    CHECK(reset_file(&p, field_battle(), "extra.c") < 0 && strcmp(wt_read(&p.wt, "extra.c"), "keep me") == 0);
    file_remove_all(p.path);
    file_remove_all("test-reset.hist");
    snprintf(p.path, sizeof p.path, "test-reset.wt/missing.wt");
    CHECK(wt_write(&p.wt, "bot.c", "keep this") == WT_OK);
    CHECK(reset_file(&p, 0, "bot.c") < 0);
    CHECK(project_restart_field(&p, 0) < 0);
    CHECK(strcmp(wt_read(&p.wt, "bot.c"), "keep this") == 0);
    history_free(&p.history);
    wt_free(&p.wt);
    wt_free(&recovered);
}

/* Leaving a scene saves it, changed or not: only a change costs the disk. */
static void test_unchanged(void)
{
    const char *path = "ratos_test_same.dat";
    char text[32];
    file_remove_all(path);
    const int before = file_work().writes;
    CHECK(file_write(path, "one") && file_work().writes == before + 1);
    CHECK(file_write(path, "one") && file_work().writes == before + 2);   /* leaves the .bak */
    CHECK(file_write(path, "one") && file_work().writes == before + 2);
    CHECK(file_write(path, "on") && file_work().writes == before + 3);    /* a prefix is a change */
    CHECK(file_write(path, "on\n") && file_work().writes == before + 4);
    CHECK(file_read(path, text, sizeof text) && strcmp(text, "on\n") == 0);
    CHECK(file_read("ratos_test_same.dat.bak", text, sizeof text) && strcmp(text, "on") == 0);
    FILE *f = fopen(path, "wb");   /* damaged from outside */
    CHECK(f != NULL && fputs("o?\n", f) >= 0 && fclose(f) == 0);
    CHECK(file_write(path, "on\n") && file_work().writes == before + 5);
    CHECK(file_read(path, text, sizeof text) && strcmp(text, "on\n") == 0);
    file_remove_all(path);
}

void test_records(void)
{
    test_unchanged();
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

void test_saves(void)
{
    char path[700];
    char text[200];
    CHECK(file_make_dir(player_dir));
    CHECK(saves_init(player_dir, "Antigo", save_file_name));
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
    CHECK(saves_init(player_dir, "Antigo", save_file_name));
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
    CHECK(saves_init(player_dir, "Antigo", save_file_name) && saves_open(0, 501));
    CHECK(file_read_record(path, text, sizeof text) && strstr(text, "format=2\nname=Ana = 1\n"));
    CHECK(saves_write(502));

    /* Intact checksum, wrong payload: recover the previous profile. */
    CHECK(file_write_record(path, "unrelated\n"));
    CHECK(saves_init(player_dir, "Antigo", save_file_name) && strcmp(saves_slot(0)->name, "Ana = 1") == 0);
    /* a damaged or missing save.ini does not free the slot */
    CHECK(saves_slot_path(0, "save.ini", path, sizeof path) && remove(path) == 0);
    CHECK(saves_init(player_dir, "Antigo", save_file_name) && strcmp(saves_slot(0)->name, "Ana = 1") == 0); /* from the .bak */
    file_remove_all(path);
    CHECK(saves_init(player_dir, "Antigo", save_file_name) && saves_slot(0)->used && strcmp(saves_slot(0)->name, "Save 1") == 0);
    write_in("saves/1/save.ini", "name\nseconds=-5\ntutorial=99999999999\n=\nlixo");
    CHECK(saves_init(player_dir, "Antigo", save_file_name) && saves_slot(0)->used);
    CHECK(saves_slot(0)->seconds >= 0);

    /* files from before the saves become one, and only once */
    write_in("missao1.c", "int antigo;");
    write_in("fazenda.dat", "units=5\n");
    CHECK(saves_init(player_dir, "Antigo", save_file_name));
    CHECK(strcmp(saves_slot(2)->name, "Antigo") == 0);
    CHECK(saves_slot_path(2, "missao1.c", path, sizeof path) && file_read(path, text, sizeof text));
    CHECK(strcmp(text, "int antigo;") == 0);
    CHECK(saves_init(player_dir, "Antigo", save_file_name) && !saves_slot(3)->used);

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
    CHECK(!saves_init(NULL, "x", save_file_name) && !saves_enabled() && !saves_create(0, "x", 1) && !saves_write(1));
    saves_info()->seconds = 3.0;
    CHECK(saves_info()->seconds > 2.0);
}

void test_save_integrity(void)
{
    const char *box = "ratos_test_integrity";
    char path[700];
    char raw[1024];
    char future_raw[1024];
    CHECK(file_make_dir(box));
    CHECK(saves_init(box, "Antigo", save_file_name));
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
    CHECK(saves_init(box, "Antigo", save_file_name));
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
    saves_init(NULL, "x", save_file_name);
}
