/* The list of the API training, the code around each exercise and what
 * the save keeps of it. */
#include "arena/drills.h"

#include <stdio.h>
#include <string.h>

#include "arena/drill_parts.h"
#include "core/files.h"
#include "core/saves.h"

#define SETS 9
#define SAVE_NAME "treino-api.dat"
#define PROGRESS_FORMAT 1
#define SAVE_BYTES 8192
#define DRILLS_MAX 160

/* In the order they are practiced, a file of exercises after the other. */
static DrillSet set_at(int i)
{
    switch (i) {
    case 0: return drill_set_rat();
    case 1: return drill_set_nest();
    case 2: return drill_set_works();
    case 3: return drill_set_items();
    case 4: return drill_set_rounds();
    case 5: return drill_set_events();
    case 6: return drill_set_field();
    case 7: return drill_set_news();
    default: return drill_set_modules();
    }
}

int drill_count(void)
{
    int n = 0;
    for (int i = 0; i < SETS; i++) {
        n += set_at(i).count;
    }
    return n < DRILLS_MAX ? n : DRILLS_MAX;
}

const Drill *drill_at(int i)
{
    for (int s = 0; s < SETS; s++) {
        const DrillSet set = set_at(s);
        if (i >= 0 && i < set.count) {
            return &set.drills[i];
        }
        i -= set.count;
    }
    return &set_at(0).drills[0];
}

int drill_find(const char *id)
{
    for (int i = 0; i < drill_count(); i++) {
        if (strcmp(drill_at(i)->id, id) == 0) {
            return i;
        }
    }
    return -1;
}

const char *drill_group_name(DrillGroup g)
{
    static const StrId names[DRILL_GROUPS] = {
        S_DR_G_RAT, S_DR_G_EYES, S_DR_G_HANDS, S_DR_G_NEST, S_DR_G_MEMORY, S_DR_G_WORKS, S_DR_G_COLONY,
        S_DR_G_ITEMS, S_DR_G_TRAPS, S_DR_G_ROUNDS, S_DR_G_FIELD, S_DR_G_TASKS, S_DR_G_NEWS, S_DR_G_MODULES,
    };
    return g >= 0 && g < DRILL_GROUPS ? tr(names[g]) : "?";
}

bool drill_word(const Drill *d, int i, char *out, size_t size)
{
    const char *p = d->words;
    for (; i > 0 && *p != 0; i--) {
        p += strcspn(p, " ");
        p += *p == ' ';
    }
    snprintf(out, size, "%.*s", (int)strcspn(p, " "), p);
    return out[0] != 0;
}

/* --- the code ---------------------------------------------------------------------- */

static void add(char *out, size_t size, const char *text, size_t length)
{
    const size_t used = strlen(out);
    snprintf(out + used, size - used, "%.*s", (int)length, text);
}

static void add_text(char *out, size_t size, const char *text)
{
    add(out, size, text, strlen(text));
}

/* A program needs on_turn_started, even when the exercise is not there. */
static void add_rest(const Drill *d, char *out, size_t size)
{
    if (d->given != NULL) {
        add_text(out, size, "\n");
        add_text(out, size, d->given);
    } else if (strstr(d->answer, "on_turn_started") == NULL) {
        add_text(out, size, "\nvoid on_turn_started(void)\n{\n}\n");
    }
}

void drill_answer(const Drill *d, char *out, size_t size)
{
    snprintf(out, size, "%s", d->answer);
    add_rest(d, out, size);
}

/* The functions of the answer that the game calls, empty. */
void drill_starter(const Drill *d, char *out, size_t size)
{
    static const char *const todo[LANG_COUNT] = {"    // TODO: escreva aqui\n", "    // TODO: write here\n"};
    out[0] = 0;
    for (const char *line = d->answer; *line != 0;) {
        const size_t length = strcspn(line, "\n") + 1;
        const bool number = strncmp(line, "int on_", 7) == 0;
        if (number || strncmp(line, "void on_", 8) == 0) {
            add_text(out, size, out[0] != 0 ? "\n" : "");
            add(out, size, line, length);
            add_text(out, size, "{\n");
            add_text(out, size, todo[i18n_lang()]);
            add_text(out, size, number ? "    return 0;\n}\n" : "}\n");
        }
        line += length;
    }
    add_rest(d, out, size);
}

/* --- progress ------------------------------------------------------------------------- */

typedef struct {
    bool solved[DRILLS_MAX];
    bool newer;        /* a later version wrote it: never overwritten */
} Progress;

static Progress progress;
static bool loaded;

static bool read_line(Progress *p, const char *line, bool *known)
{
    int version;
    char id[40];
    if (strcmp(line, "# RatOS treino-api") == 0) {
        *known = true;
    } else if (line[0] == 0 || line[0] == '#' || strncmp(line, "end ", 4) == 0) {
        return true;
    } else if (sscanf(line, "version %d", &version) == 1) {
        p->newer = version > PROGRESS_FORMAT;
        return version == PROGRESS_FORMAT;
    } else if (sscanf(line, "done %39s", id) == 1) {
        const int i = drill_find(id);
        if (i >= 0) {
            p->solved[i] = true;
        }
    } else {
        return false;
    }
    return true;
}

static bool read_record(void *ctx, char *text)
{
    Progress *out = ctx;
    const bool newer = out->newer;
    Progress read = {0};
    bool known = false;
    for (char *line = text; line != NULL;) {
        char *end = strchr(line, '\n');
        if (end != NULL) {
            *end = 0;
        }
        line[strcspn(line, "\r")] = 0;
        if (!read_line(&read, line, &known)) {
            out->newer = newer || read.newer;
            return false;
        }
        line = end != NULL ? end + 1 : NULL;
    }
    read.newer = newer; /* an older .bak is shown, but nothing goes over the newer file */
    *out = read;
    return known;
}

static void load(void)
{
    if (loaded) {
        return;
    }
    loaded = true;
    memset(&progress, 0, sizeof progress);
    char path[SAVE_PATH_BYTES];
    static char text[SAVE_BYTES];
    int source = 0;
    if (save_file_path(SAVE_NAME, path, sizeof path) &&
        file_load_record_from(path, text, sizeof text, read_record, &progress, &source) && source > 0) {
        saves_note_recovery();
    }
}

bool drill_solved(int i)
{
    load();
    return i >= 0 && i < DRILLS_MAX && progress.solved[i];
}

int drill_solved_count(void)
{
    int n = 0;
    for (int i = 0; i < drill_count(); i++) {
        n += drill_solved(i);
    }
    return n;
}

bool drill_record(int i)
{
    load();
    if (i < 0 || i >= drill_count()) {
        return false;
    }
    if (progress.solved[i]) {
        return true;
    }
    progress.solved[i] = true;
    char path[SAVE_PATH_BYTES];
    if (progress.newer) {
        return false;
    }
    if (!save_file_path(SAVE_NAME, path, sizeof path)) {
        return true; /* playing without saves */
    }
    static char text[SAVE_BYTES];
    int used = snprintf(text, sizeof text, "# RatOS treino-api\nversion %d\n", PROGRESS_FORMAT);
    for (int k = 0; k < drill_count(); k++) {
        if (progress.solved[k]) {
            used += snprintf(text + used, sizeof text - (size_t)used, "done %s\n", drill_at(k)->id);
        }
    }
    return file_write_record(path, text);
}

void drill_forget(void)
{
    loaded = false;
}

void drill_file_name(int i, char *out, size_t size)
{
    snprintf(out, size, "api-%s.c", drill_at(i)->id);
}
