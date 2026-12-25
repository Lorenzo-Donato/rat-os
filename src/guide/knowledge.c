#include "guide/knowledge.h"

#include <stdio.h>
#include <string.h>

#include "core/files.h"
#include "core/saves.h"
#include "guide/topics.h"

#define RECORD_FILE "manual.dat"
#define RECORD_BYTES 4096

/* Every page id fits in 31 letters. */
_Static_assert(TOPICS_MOST * 40 + 64 < RECORD_BYTES, "the record may not fit");

typedef struct {
    bool seen[TOPICS_MOST];
    bool newer;
} Record;

static Record record;
static bool loaded;
static bool unsaved;         /* the last write failed: the next one tries again */
static Activity open_now;
static bool any_open;
static int news = -1;

/* --- manual.dat ----------------------------------------------------------------- */

static bool read_line(Record *r, const char *line)
{
    char page[32];
    int version = 0;
    if (line[0] == 0 || line[0] == '#' || strncmp(line, "end ", 4) == 0) {
        return true;
    }
    if (sscanf(line, "version %d", &version) == 1) {
        r->newer = r->newer || version > KNOWLEDGE_FORMAT;
        return version == KNOWLEDGE_FORMAT;
    }
    if (sscanf(line, "seen %31s", page) == 1) {
        const int topic = topic_find(page); /* a page that is gone is no mistake */
        if (topic >= 0) {
            r->seen[topic] = true;
        }
        return true;
    }
    return false;
}

static bool read_record(void *ctx, char *text)
{
    Record *r = ctx;
    memset(r->seen, 0, sizeof r->seen);
    if (strstr(text, "# RatOS handbook\n") == NULL) {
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

static void load(void)
{
    char path[SAVE_PATH_BYTES];
    char text[RECORD_BYTES];
    if (loaded) {
        return;
    }
    loaded = true;
    memset(&record, 0, sizeof record);
    if (!save_file_path(RECORD_FILE, path, sizeof path)) {
        return;
    }
    int source = 0;
    if (!file_load_record_from(path, text, sizeof text, read_record, &record, &source)) {
        memset(record.seen, 0, sizeof record.seen); /* what a refused copy left */
    } else if (source > 0) {
        saves_note_recovery();
    }
}

static void save(void)
{
    char path[SAVE_PATH_BYTES];
    char text[RECORD_BYTES];
    if (record.newer || !save_file_path(RECORD_FILE, path, sizeof path)) {
        return;
    }
    int used = snprintf(text, sizeof text, "# RatOS handbook\nversion %d\n", KNOWLEDGE_FORMAT);
    for (int i = 0; i < topic_count(); i++) {
        if (record.seen[i]) {
            used += snprintf(text + used, sizeof text - (size_t)used, "seen %s\n", topic_page(i));
        }
    }
    unsaved = !file_write_record(path, text);
}

/* --- questions ------------------------------------------------------------------ */

static Knowledge topic_knowledge(int topic)
{
    Activity all[TOPIC_ACTIVITIES_MOST];
    const int count = topic_activities(topic, all);
    Knowledge k = {.topic = true};
    bool tried = record.seen[topic];
    int solid = 0;
    for (int i = 0; i < count; i++) {
        tried = tried || activity_tried(all[i]);
        k.done += activity_done(all[i]);
        solid += activity_solid(all[i]);
        k.current = k.current || (any_open && all[i].kind == open_now.kind && all[i].index == open_now.index);
    }
    const int enough = count < KNOWLEDGE_CONSOLIDATED ? count : KNOWLEDGE_CONSOLIDATED;
    k.state = solid >= enough ? KNOWLEDGE_MASTERED
              : k.done > 0    ? KNOWLEDGE_PRACTICED
              : tried         ? KNOWLEDGE_DISCOVERED
                              : KNOWLEDGE_NEW;
    return k;
}

Knowledge knowledge_of(const char *page)
{
    load();
    const int topic = topic_find(page);
    return topic >= 0 ? topic_knowledge(topic) : (Knowledge){0};
}

void knowledge_present(ActivityKind kind, int index)
{
    load();
    open_now = (Activity){kind, index};
    any_open = true;
    bool changed = unsaved;
    for (int i = topic_count() - 1; i >= 0; i--) { /* the first page is the news */
        if (record.seen[i] || !topic_teaches(i, open_now)) {
            continue;
        }
        if (topic_knowledge(i).state == KNOWLEDGE_NEW) {
            news = i;
        }
        record.seen[i] = true;
        changed = true;
    }
    if (changed) {
        save();
    }
}

const char *knowledge_page_now(ActivityKind kind)
{
    for (int i = 0; any_open && open_now.kind == kind && i < topic_count(); i++) {
        if (topic_teaches(i, open_now)) {
            return topic_page(i);
        }
    }
    return NULL;
}

const char *knowledge_news(void)
{
    const char *page = news >= 0 ? topic_page(news) : NULL;
    news = -1;
    return page;
}

bool knowledge_incompatible(void)
{
    load();
    return record.newer;
}

void knowledge_forget(void)
{
    loaded = unsaved = any_open = false;
    news = -1;
}
