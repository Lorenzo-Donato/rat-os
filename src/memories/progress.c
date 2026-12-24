#include "memories/progress.h"

#include <stdio.h>
#include <string.h>

#include "core/files.h"
#include "core/saves.h"
#include "memories/judge.h"

#define RECORD_BYTES 8192
#define RECORD_FILE "memorias.dat"
#define MAX_COST 1000000

static MemoryProgress progress;
static bool loaded;

static void clear(MemoryProgress *p)
{
    memset(p, 0, sizeof *p);
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        p->entry[i].best = -1;
    }
}

/* --- reading -------------------------------------------------------------------- */

typedef struct {
    MemoryProgress parsed;
    bool newer;
} Reading;

/* One line of the record. False if it is not from this format. */
static bool read_line(Reading *r, const char *line)
{
    char id[32];
    int number = 0;
    if (line[0] == 0 || line[0] == '#' || strncmp(line, "end ", 4) == 0) {
        return true;
    }
    if (sscanf(line, "version %d", &number) == 1) {
        r->newer = r->newer || number > MEMORIES_FORMAT;
        return number == MEMORIES_FORMAT;
    }
    if (sscanf(line, "last %31s", id) == 1) {
        const int i = memories_find(id);
        r->parsed.last = i < 0 ? 0 : i;
        return true;
    }
    if (sscanf(line, "done %31s %d", id, &number) == 2 && number >= -1 && number <= MAX_COST) {
        const int i = memories_find(id); /* an exercise that is gone is no mistake */
        if (i >= 0) {
            r->parsed.entry[i] = (MemoryEntry){true, number};
        }
        return true;
    }
    return false;
}

static bool read_record(void *ctx, char *text)
{
    Reading *r = ctx;
    clear(&r->parsed);
    if (strstr(text, "# RatOS memories\n") == NULL) {
        return false;
    }
    while (*text != 0) {
        char *end = text + strcspn(text, "\n");
        const bool more = *end != 0;
        *end = 0;
        if (!read_line(r, text)) {
            return false;
        }
        text = more ? end + 1 : end;
    }
    return true;
}

MemoryProgress *memories_progress(void)
{
    char path[SAVE_PATH_BYTES];
    char text[RECORD_BYTES];
    if (loaded) {
        return &progress;
    }
    loaded = true;
    clear(&progress);
    static Reading reading;
    int source = 0;
    memset(&reading, 0, sizeof reading);
    if (save_file_path(RECORD_FILE, path, sizeof path)) {
        if (file_load_record_from(path, text, sizeof text, read_record, &reading, &source)) {
            progress = reading.parsed;
            if (source > 0) {
                saves_note_recovery();
            }
        }
        progress.incompatible = reading.newer;
    }
    return &progress;
}

void memories_forget(void)
{
    loaded = false;
}

/* --- writing -------------------------------------------------------------------- */

bool memories_save(void)
{
    char path[SAVE_PATH_BYTES];
    char text[RECORD_BYTES];
    if (!loaded || progress.incompatible || !save_file_path(RECORD_FILE, path, sizeof path)) {
        return false;
    }
    int used = snprintf(text, sizeof text, "# RatOS memories\nversion %d\nlast %s\n", MEMORIES_FORMAT,
                        memories_at(progress.last)->mission.id);
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        if (progress.entry[i].done) {
            used += snprintf(text + used, sizeof text - (size_t)used, "done %s %d\n", memories_at(i)->mission.id,
                             progress.entry[i].best);
        }
    }
    progress.write_failed = !file_write_record(path, text);
    return !progress.write_failed;
}
/* Every id fits in 31 letters, so a full record is far below the limit. */
_Static_assert(MEMORIES_EXERCISES * 48 + 96 < RECORD_BYTES, "the record may not fit");

bool memories_record(int exercise, const MissionReport *rep)
{
    MemoryEntry *e = &memories_progress()->entry[exercise];
    const bool first = !e->done;
    const bool passed = rep->status == MISSION_PASSED;
    e->done = true;
    const int cost = memories_cost(memories_at(exercise), rep);
    if (passed && (e->best < 0 || cost < e->best)) {
        e->best = cost;
    }
    memories_save();
    return first;
}

/* --- questions ------------------------------------------------------------------ */

int memories_done_in(const MemoryProgress *p, int chapter)
{
    int done = 0;
    const int first = memories_first(chapter);
    for (int i = first; i < first + memories_chapter(chapter)->count; i++) {
        done += p->entry[i].done;
    }
    return done;
}

int memories_done(const MemoryProgress *p)
{
    int done = 0;
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        done += p->entry[i].done;
    }
    return done;
}

int memories_next(const MemoryProgress *p, int after)
{
    for (int k = 1; k <= MEMORIES_EXERCISES; k++) {
        const int i = (after + k) % MEMORIES_EXERCISES;
        if (!p->entry[i].done) {
            return i;
        }
    }
    return -1;
}
