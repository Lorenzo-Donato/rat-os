#include "core/saves.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/drills.h"
#include "arena/fields.h"
#include "core/catalog.h"
#include "core/difficulty.h"
#include "core/files.h"
#include "core/mission.h"
#include "core/story.h"
#include "memories/memories.h"

#define ROOT_BYTES 512

static char root[ROOT_BYTES];        /* empty while saving is off */
static SaveInfo slots[SAVE_SLOTS];
static SaveInfo scratch = {.level = SAVE_LEVEL}; /* stands for the save when none is open */
static int current = -1;

/* --- paths ---------------------------------------------------------------------- */

bool saves_slot_path(int slot, const char *name, char *buf, size_t size)
{
    return root[0] != 0 && slot >= 0 && slot < SAVE_SLOTS &&
           snprintf(buf, size, "%s/saves/%d/%s", root, slot + 1, name) < (int)size;
}

bool save_file_path(const char *name, char *buf, size_t size)
{
    return saves_slot_path(current, name, buf, size);
}

/* Every file a save may hold, by index. False past the last. Each may
 * have a .bak beside it. */
static bool known_file(int i, char *out, size_t size)
{
    static const char *const fixed[] = {
        "save.ini", "campanha.dat", "fazenda.dat", "batalhas.dat", "arena-campeao.wt",
        "arena-visita.wt", "conquista.dat", "run.dat", "partidas.dat", "replay.txt",
        "historia.dat", "catalogo.dat", "memorias.dat", "treino-api.dat", "run-ultima.dat", "run-anterior.dat",
        "manual.dat",
    };
    const int count = (int)(sizeof fixed / sizeof fixed[0]);
    const int missions = mission_count();
    const int fields = field_total();
    const int chapters = story_count();
    const int catalog = catalog_count();
    if (i < count) {
        snprintf(out, size, "%s", fixed[i]);
    } else if (i < count + missions) {
        mission_file_name(i - count, out, size);
    } else if (i < count + missions + fields) {
        field_file_name(i - count - missions, out, size);
    } else if (i < count + missions + 2 * fields) {
        field_history_name(i - count - missions - fields, out, size);
    } else if (i < count + missions + 2 * fields + chapters) {
        story_file_name(i - count - missions - 2 * fields, out, size);
    } else if (i < count + missions + 2 * fields + chapters + catalog) {
        catalog_file_name(i - count - missions - 2 * fields - chapters, out, size);
    } else if (i < count + missions + 2 * fields + chapters + catalog + MEMORIES_EXERCISES) {
        memories_file_name(i - count - missions - 2 * fields - chapters - catalog, out, size);
    } else if (i < count + missions + 2 * fields + chapters + catalog + MEMORIES_EXERCISES + drill_count()) {
        drill_file_name(i - count - missions - 2 * fields - chapters - catalog - MEMORIES_EXERCISES, out, size);
    } else {
        return false;
    }
    return true;
}

bool saves_shared_path(const char *name, char *buf, size_t size)
{
    char folder[ROOT_BYTES + 16];
    snprintf(folder, sizeof folder, "%s/trocas", root);
    return root[0] != 0 && file_make_dir(folder) && snprintf(buf, size, "%s/%s.wt", folder, name) < (int)size;
}

bool saves_kernel_path(char *buf, size_t size)
{
    return root[0] != 0 && saves_current() >= 0 && snprintf(buf, size, "%s/ratkernel-%d", root, saves_current() + 1) < (int)size;
}

static bool has_file(int slot, const char *name)
{
    char path[ROOT_BYTES + 128];
    char backup[80], pending[80];
    snprintf(pending, sizeof pending, "%s.tmp", name);
    snprintf(backup, sizeof backup, "%s.bak", name);
    return (saves_slot_path(slot, pending, path, sizeof path) && file_exists(path)) ||
           (saves_slot_path(slot, name, path, sizeof path) && file_exists(path)) ||
           (saves_slot_path(slot, backup, path, sizeof path) && file_exists(path));
}

/* --- save.ini ------------------------------------------------------------------- */

enum { MAX_PLAY_SECONDS = 1000000000 }; /* > 31 years; fits in int minutes */
#define MAX_UNIX_TIME 32503680000LL     /* year 3000 */

static bool strict_ll(const char *value, long long min, long long max, long long *out)
{
    if (value == NULL || value[0] == 0 || value[0] == ' ' || value[0] == '\t' || value[0] == '+') {
        return false;
    }
    char *end = NULL;
    errno = 0;
    long long v = strtoll(value, &end, 10);
    if (errno != 0 || end == value || (*end != 0 && *end != '\r' && *end != '\n') || v < min || v > max) {
        return false;
    }
    *out = v;
    return true;
}

static bool read_format_tag(const char *body, int *out)
{
    const char *tag = !strncmp(body, "format=", 7) ? body + 7 : NULL;
    if (tag == NULL) {
        const char *line = strstr(body, "\nformat=");
        tag = line != NULL ? line + 8 : NULL;
    }
    if (tag == NULL) {
        *out = 1;
        return true;
    }
    long long fmt = 0;
    if (!strict_ll(tag, 1, 1000000, &fmt)) {
        return false;
    }
    *out = (int)fmt;
    return true;
}

static void set_name(SaveInfo *info, const char *name)
{
    size_t len = strcspn(name, "\r\n");
    if (len == 0) {
        return;
    }
    snprintf(info->name, sizeof info->name, "%s", name);
    info->name[strcspn(info->name, "\r\n")] = 0;
}

static void read_entry(SaveInfo *info, const char *key, const char *value)
{
    long long number = 0;
    if (strcmp(key, "format") == 0 && strict_ll(value, 1, 1000000, &number)) {
        info->format = (int)number;
        info->incompatible = number > SAVE_FORMAT;
    } else if (strcmp(key, "name") == 0) {
        set_name(info, value);
    } else if (strcmp(key, "created") == 0 && strict_ll(value, 0, MAX_UNIX_TIME, &number)) {
        info->created = number;
    } else if (strcmp(key, "played_at") == 0 && strict_ll(value, 0, MAX_UNIX_TIME, &number)) {
        info->played_at = number;
    } else if (strcmp(key, "seconds") == 0 && strict_ll(value, 0, MAX_PLAY_SECONDS, &number)) {
        info->seconds = (double)number;
    } else if (strcmp(key, "level") == 0 && strict_ll(value, 0, LEVEL_COUNT - 1, &number)) {
        info->level = (int)number;
    }
}

static bool write_info(int slot)
{
    const SaveInfo *s = &slots[slot];
    char path[ROOT_BYTES + 64];
    char text[512];
    if (s->incompatible) {
        return false;
    }
    snprintf(text, sizeof text, "# RatOS save\nformat=%d\nname=%s\ncreated=%lld\nplayed_at=%lld\nseconds=%lld\nlevel=%d\n",
             SAVE_FORMAT, s->name, s->created, s->played_at, (long long)s->seconds, s->level);
    return saves_slot_path(slot, "save.ini", path, sizeof path) && file_write_record(path, text);
}

static bool slot_metadata(void *ctx, char *text)
{
    (void)ctx;
    const char *body = !strncmp(text, "#sealed\n", 8) ? text + 8 : text;
    int fmt = 1;
    if (!read_format_tag(body, &fmt)) return false;
    if (fmt > SAVE_FORMAT) {
        return !strncmp(text, "#sealed\n", 8);
    }
    const char *name = !strncmp(body, "name=", 5) ? body : strstr(body, "\nname=");
    const char *created = strstr(body, "\ncreated=");
    if (!name || !created || !strspn(created + 9, "0123456789")) return false;
    name += *name == '\n' ? 6 : 5;
    return strcspn(name, "\r\n") > 0;
}

/* A slot is used if any of its files is there, so a lost save.ini never
 * makes the game write over somebody's progress. */
static void read_slot(int slot)
{
    char name[64];
    char path[ROOT_BYTES + 128];
    SaveInfo *info = &slots[slot];
    memset(info, 0, sizeof *info);
    info->level = SAVE_LEVEL;
    info->format = 1;
    for (int i = 0; !info->used && known_file(i, name, sizeof name); i++) {
        info->used = has_file(slot, name);
    }
    char text[1024];
    if (!info->used) {
        return;
    }
    snprintf(info->name, sizeof info->name, "Save %d", slot + 1);
    int source = 0;
    if (!saves_slot_path(slot, "save.ini", path, sizeof path) ||
        !file_load_record_from(path, text, sizeof text, slot_metadata, NULL, &source)) {
        info->recovered = true;
        return;
    }
    info->recovered = source > 0;
    for (char *line = strtok(text, "\r\n"); line != NULL; line = strtok(NULL, "\r\n")) {
        char *eq = strchr(line, '=');
        if (eq != NULL && line[0] != '#') {
            *eq = 0;
            read_entry(info, line, eq + 1);
        }
    }
}

/* --- slots ---------------------------------------------------------------------- */

static bool make_slot_dir(int slot)
{
    char path[ROOT_BYTES + 32];
    snprintf(path, sizeof path, "%s/saves/%d", root, slot + 1);
    return file_make_dir(path);
}

/* Before there were saves, the files lived directly in the folder. */
static void adopt_legacy(const char *name)
{
    char file[64];
    char from[ROOT_BYTES + 128];
    char to[ROOT_BYTES + 128];
    int slot = saves_free_slot();
    bool moved = false;
    for (int i = 0; slot >= 0 && known_file(i, file, sizeof file); i++) {
        snprintf(from, sizeof from, "%s/%s", root, file);
        if (file_exists(from) && make_slot_dir(slot) && saves_slot_path(slot, file, to, sizeof to)) {
            moved = rename(from, to) == 0 || moved;
        }
    }
    if (moved) {
        read_slot(slot);
        set_name(&slots[slot], name);
        write_info(slot);
    }
}

static void forget_scratch(void)
{
    memset(&scratch, 0, sizeof scratch);
    scratch.level = SAVE_LEVEL;
}

bool saves_init(const char *dir, const char *legacy_name)
{
    char path[ROOT_BYTES + 16];
    current = -1;
    memset(slots, 0, sizeof slots);
    forget_scratch();
    root[0] = 0;
    if (dir == NULL || strlen(dir) >= sizeof root) {
        return false;
    }
    snprintf(path, sizeof path, "%s/saves", dir);
    if (!file_make_dir(path)) {
        return false;
    }
    snprintf(root, sizeof root, "%s", dir);
    for (int i = 0; i < SAVE_SLOTS; i++) {
        read_slot(i);
    }
    adopt_legacy(legacy_name);
    return true;
}

bool saves_enabled(void)
{
    return root[0] != 0;
}

const SaveInfo *saves_slot(int slot)
{
    return &slots[slot];
}

int saves_latest(void)
{
    if (current >= 0 && !slots[current].incompatible) {
        return current; /* whatever the clock says */
    }
    int latest = -1;
    for (int i = 0; i < SAVE_SLOTS; i++) {
        if (slots[i].used && !slots[i].incompatible && (latest < 0 || slots[i].played_at > slots[latest].played_at)) {
            latest = i;
        }
    }
    return latest;
}

int saves_free_slot(void)
{
    for (int i = 0; i < SAVE_SLOTS; i++) {
        if (!slots[i].used) {
            return i;
        }
    }
    return -1;
}

int saves_current(void)
{
    return current;
}

bool saves_create(int slot, const char *name, long long now)
{
    if (root[0] == 0 || slot < 0 || slot >= SAVE_SLOTS || slots[slot].used || !make_slot_dir(slot)) {
        return false;
    }
    SaveInfo fresh = {.used = true, .format = SAVE_FORMAT, .created = now, .played_at = now, .level = SAVE_LEVEL};
    slots[slot] = fresh;
    set_name(&slots[slot], name);
    if (!write_info(slot)) {
        slots[slot].used = false;
        return false;
    }
    current = slot;
    return true;
}

bool saves_open(int slot, long long now)
{
    if (root[0] == 0 || slot < 0 || slot >= SAVE_SLOTS || !slots[slot].used || slots[slot].incompatible) {
        return false;
    }
    int previous = current;
    current = slot;
    if (saves_write(now)) return true;
    current = previous;
    return false;
}

void saves_close(void)
{
    current = -1;
    forget_scratch();
}

bool saves_delete(int slot)
{
    char name[64];
    char path[ROOT_BYTES + 128];
    if (root[0] == 0 || slot < 0 || slot >= SAVE_SLOTS) {
        return false;
    }
    for (int i = 0; known_file(i, name, sizeof name); i++) {
        if (saves_slot_path(slot, name, path, sizeof path)) {
            file_remove_all(path);
        }
    }
    read_slot(slot);
    if (current == slot) {
        current = -1;
    }
    return !slots[slot].used;
}

SaveInfo *saves_info(void)
{
    return current >= 0 ? &slots[current] : &scratch;
}

void saves_note_recovery(void)
{
    saves_info()->recovered = true;
}

bool saves_write(long long now)
{
    if (current < 0 || slots[current].incompatible) {
        return false;
    }
    long long previous = slots[current].played_at;
    slots[current].played_at = now;
    if (write_info(current)) return true;
    slots[current].played_at = previous;
    return false;
}
