#include "core/brain.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "core/files.h"

#define HINT_AFTER 2        /* failures in a row */
#define REVIEW_AFTER 4
#define SOLID_MASTERY 80    /* below this, a concept is worth a review */
#define HABIT_AFTER 3
#define FILE_BYTES 12288

static Habit habit_of(const MissionReport *rep)
{
    if (rep->status == MISSION_LEAKED) {
        return HABIT_MEMORY;
    }
    if (rep->status != MISSION_VM_ERROR) {
        return HABIT_OUTPUT;
    }
    switch (rep->vm.diag.kind) {
    case VM_ERR_COMPILE: return HABIT_SYNTAX;
    case VM_ERR_STEPS: return HABIT_LOOP;
    case VM_ERR_MEMORY: return HABIT_MEMORY;
    default: return HABIT_RUNTIME;
    }
}

void brain_record(Brain *b, int mission, const MissionReport *rep)
{
    MissionRecord *r = &b->missions[mission];
    if (rep->status != MISSION_PASSED) {
        r->failures++;
        r->failures_in_row++;
        r->failures_before += r->passes == 0;
        b->habits[habit_of(rep)]++;
        return;
    }
    r->passes++;
    r->failures_in_row = 0;
    if (r->best_steps == 0 || rep->steps < r->best_steps) {
        r->best_steps = rep->steps;
    }
}

void brain_record_win(Brain *b, int field, int turns)
{
    FieldRecord *r = &b->fields[field];
    r->wins++;
    if (r->best_turns == 0 || turns < r->best_turns) {
        r->best_turns = turns;
    }
}

/* A first pass after many failures counts less; passing again repairs it. */
static int mission_mastery(const MissionRecord *r)
{
    if (r->passes == 0) {
        return 0;
    }
    int doubt = r->failures_before * 10 - (r->passes - 1) * 20;
    return 100 - (doubt < 0 ? 0 : doubt > 50 ? 50 : doubt);
}

int brain_mastery(const Brain *b, Concept c)
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < mission_count(); i++) {
        if (mission_at(i)->concept == c) {
            sum += mission_mastery(&b->missions[i]);
            count++;
        }
    }
    return count > 0 ? sum / count : 0;
}

static int first_open(const Brain *b)
{
    for (int i = 0; i < mission_count(); i++) {
        if (b->missions[i].passes == 0) {
            return i;
        }
    }
    return -1;
}

/* The shakiest mission of an earlier concept, or -1 if all are solid. */
static int weakest_before(const Brain *b, int mission)
{
    int weakest = -1;
    int lowest = SOLID_MASTERY;
    for (int i = 0; i < mission; i++) {
        int m = mission_mastery(&b->missions[i]);
        if (mission_at(i)->concept != mission_at(mission)->concept && m < lowest) {
            lowest = m;
            weakest = i;
        }
    }
    return weakest;
}

Advice brain_advice(const Brain *b)
{
    int next = first_open(b);
    if (next < 0) {
        return (Advice){ADVICE_DONE, 0, -1};
    }
    if (b->missions[next].failures_in_row >= REVIEW_AFTER) {
        int review = weakest_before(b, next);
        if (review >= 0) {
            return (Advice){ADVICE_REVIEW, next, review};
        }
    }
    return (Advice){ADVICE_NEXT, next, -1};
}

bool brain_wants_hint(const Brain *b, int mission)
{
    return b->missions[mission].failures_in_row >= HINT_AFTER;
}

Habit brain_habit(const Brain *b)
{
    int top = 0;
    for (int i = 1; i < HABIT_COUNT; i++) {
        if (b->habits[i] > b->habits[top]) {
            top = i;
        }
    }
    return b->habits[top] >= HABIT_AFTER ? (Habit)top : HABIT_COUNT;
}

/* --- file --------------------------------------------------------------------- */

static const char *const habit_keys[HABIT_COUNT] = {"syntax", "output", "loop", "memory", "runtime"};

/* Adds a line to the text being built. */
static void put(char *text, size_t size, const char *fmt, ...)
{
    size_t used = strlen(text);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text + used, size - used, fmt, ap);
    va_end(ap);
}

bool brain_save(const char *path, const Brain *b)
{
    static char text[FILE_BYTES];
    snprintf(text, sizeof text, "# RatOS campaign\nlast %s\n", mission_at(b->last)->id);
    for (int i = 0; i < mission_count(); i++) {
        const MissionRecord *r = &b->missions[i];
        put(text, sizeof text, "mission %s %d %d %d %d %d\n", mission_at(i)->id, r->passes, r->failures,
            r->failures_before, r->failures_in_row, r->best_steps);
    }
    for (int i = 0; i < HABIT_COUNT; i++) {
        put(text, sizeof text, "habit %s %d\n", habit_keys[i], b->habits[i]);
    }
    put(text, sizeof text, "field-last %s\n", field_at(b->field)->scenario->id);
    for (int i = 0; i < field_count(); i++) {
        put(text, sizeof text, "field %s %d %d\n", field_at(i)->scenario->id, b->fields[i].wins, b->fields[i].best_turns);
    }
    return file_write_record(path, text);
}

static void load_line(const char *line, Brain *b)
{
    char name[32];
    MissionRecord r;
    int count;
    FieldRecord won;
    if (sscanf(line, "field-last %31s", name) == 1) {
        int i = field_find(name);
        b->field = i >= 0 ? i : 0;
    } else if (sscanf(line, "field %31s %d %d", name, &won.wins, &won.best_turns) == 3) {
        int i = field_find(name);
        if (i >= 0 && won.wins >= 0 && won.best_turns >= 0) {
            b->fields[i] = won;
        }
    } else if (sscanf(line, "mission %31s %d %d %d %d %d", name, &r.passes, &r.failures, &r.failures_before,
               &r.failures_in_row, &r.best_steps) == 6) {
        int i = mission_find(name);
        bool sane = r.passes >= 0 && r.failures >= 0 && r.failures_before >= 0 && r.failures_in_row >= 0 &&
                    r.best_steps >= 0 && r.failures_before <= 1000000 && r.passes <= 1000000;
        if (i >= 0 && sane) {
            b->missions[i] = r;
        }
    } else if (sscanf(line, "habit %31s %d", name, &count) == 2) {
        for (int i = 0; i < HABIT_COUNT; i++) {
            if (strcmp(name, habit_keys[i]) == 0 && count >= 0) {
                b->habits[i] = count;
            }
        }
    } else if (sscanf(line, "last %31s", name) == 1) {
        int i = mission_find(name);
        b->last = i >= 0 ? i : 0;
    }
}

bool brain_load(const char *path, Brain *b)
{
    static char text[FILE_BYTES];
    if (!file_read_record(path, text, sizeof text)) {
        return false;
    }
    for (char *line = strtok(text, "\r\n"); line != NULL; line = strtok(NULL, "\r\n")) {
        load_line(line, b);
    }
    return true;
}
