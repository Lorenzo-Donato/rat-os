#include "core/saves.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/fields.h"
#include "core/files.h"
#include "core/mission.h"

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
    static const char *const fixed[] = {"save.ini", "campanha.dat", "fazenda.dat", "batalhas.dat", "arena-campeao.wt", "arena-visita.wt", "conquista.dat", "run.dat", "partidas.dat", "replay.txt"};
    const int count = (int)(sizeof fixed / sizeof fixed[0]);
    const int missions = mission_count();
    if (i < count) {
        snprintf(out, size, "%s", fixed[i]);
    } else if (i < count + missions) {
        mission_file_name(i - count, out, size);
    } else if (i < count + missions + field_total()) {
        field_file_name(i - count - missions, out, size);
    } else if (i < count + missions + 2 * field_total()) {
        field_history_name(i - count - missions - field_total(), out, size);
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

static void set_name(SaveInfo *info, const char *name)
{
    snprintf(info->name, sizeof info->name, "%s", name);
    info->name[strcspn(info->name, "\r\n")] = 0;
}

static void read_entry(SaveInfo *info, const char *key, const char *value)
{
    long long number = strtoll(value, NULL, 10);
    number = number < 0 ? 0 : number;
    if (strcmp(key, "name") == 0) {
        set_name(info, value);
    } else if (strcmp(key, "created") == 0) {
        info->created = number;
    } else if (strcmp(key, "played_at") == 0) {
        info->played_at = number;
    } else if (strcmp(key, "seconds") == 0) {
        info->seconds = (double)number;
    } else if (strcmp(key, "level") == 0) {
        info->level = (int)(number % 16);
    }
}

static bool write_info(int slot)
{
    const SaveInfo *s = &slots[slot];
    char path[ROOT_BYTES + 64];
    char text[512];
    snprintf(text, sizeof text, "# RatOS save\nformat=2\nname=%s\ncreated=%lld\nplayed_at=%lld\nseconds=%lld\nlevel=%d\n",
             s->name, s->created, s->played_at, (long long)s->seconds, s->level);
    return saves_slot_path(slot, "save.ini", path, sizeof path) && file_write_record(path, text);
}

static bool slot_metadata(void *ctx, char *text)
{
    (void)ctx;
    const char *body = !strncmp(text, "#sealed\n", 8) ? text + 8 : text;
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
    for (int i = 0; !info->used && known_file(i, name, sizeof name); i++) {
        info->used = has_file(slot, name);
    }
    char text[1024];
    if (!info->used) {
        return;
    }
    snprintf(info->name, sizeof info->name, "Save %d", slot + 1);
    if (!saves_slot_path(slot, "save.ini", path, sizeof path) || !file_load_record(path, text, sizeof text, slot_metadata, NULL)) {
        return;
    }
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
    if (current >= 0) {
        return current; /* whatever the clock says */
    }
    int latest = -1;
    for (int i = 0; i < SAVE_SLOTS; i++) {
        if (slots[i].used && (latest < 0 || slots[i].played_at > slots[latest].played_at)) {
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
    SaveInfo fresh = {.used = true, .created = now, .played_at = now, .level = SAVE_LEVEL};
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
    if (root[0] == 0 || slot < 0 || slot >= SAVE_SLOTS || !slots[slot].used) {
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

bool saves_write(long long now)
{
    if (current < 0) {
        return false;
    }
    long long previous = slots[current].played_at;
    slots[current].played_at = now;
    if (write_info(current)) return true;
    slots[current].played_at = previous;
    return false;
}
