#include "progress/brain.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "core/files.h"

#define QUESTION_AFTER 2    /* failures in a row */
#define TELL_AFTER 3
#define HINT_AFTER 4
#define REVIEW_AFTER 4
#define SOLID_MASTERY 80    /* below this, a concept is worth a review */
#define HABIT_AFTER 3
#define FILE_BYTES 24576 /* room for BRAIN_MISSIONS with the largest numbers */
#define COUNT_CAP 1000000

/* HABIT_COUNT for what says nothing about a habit. */
static Habit habit_of(const MissionReport *rep)
{
    switch (mission_mistake(rep)) {
    case MISTAKE_SYNTAX: return HABIT_SYNTAX;
    case MISTAKE_LOGIC: return HABIT_OUTPUT;
    case MISTAKE_FORMAT: return HABIT_FORMAT;
    case MISTAKE_MEMORY: return HABIT_MEMORY;
    case MISTAKE_ENDLESS: return HABIT_LOOP;
    case MISTAKE_RUNTIME: return HABIT_RUNTIME;
    default: return HABIT_COUNT;
    }
}

static void record_failure(Brain *b, MissionRecord *r, const MissionReport *rep)
{
    if (rep->shape != 0 && rep->shape == r->failed) {
        return;
    }
    r->failed = rep->shape;
    Habit habit = habit_of(rep);
    if (r->failures < COUNT_CAP) {
        r->failures++;
    }
    if (habit < HABIT_COUNT && b->habits[habit] < COUNT_CAP) {
        b->habits[habit]++;
    }
    if (habit != HABIT_FORMAT) { /* a missing space is no doubt about the concept */
        if (r->failures_in_row < COUNT_CAP) {
            r->failures_in_row++;
        }
        if (r->passes == 0 && r->failures_before < COUNT_CAP) {
            r->failures_before++;
        }
    }
}

static bool solved_before(const MissionRecord *r, uint32_t shape)
{
    for (int i = 0; i < BRAIN_SOLUTIONS; i++) {
        if (shape != 0 && r->solved[i] == shape) {
            return true;
        }
    }
    return false;
}

void brain_record(Brain *b, int mission, const MissionReport *rep)
{
    MissionRecord *r = &b->missions[mission];
    if (rep->status != MISSION_PASSED) {
        record_failure(b, r, rep);
        return;
    }
    if (r->passes < COUNT_CAP) {
        r->passes++;
    }
    r->failed = 0;
    r->failures_in_row = 0;
    if (!solved_before(r, rep->shape)) {
        int slot = r->solutions % BRAIN_SOLUTIONS;
        if (r->solutions < COUNT_CAP) {
            r->solutions++;
        }
        r->solved[slot] = rep->shape;
    }
    if (r->best_steps == 0 || rep->steps < r->best_steps) {
        r->best_steps = rep->steps;
    }
}

void brain_record_win(Brain *b, int field, int turns)
{
    FieldRecord *r = &b->fields[field];
    if (r->wins < COUNT_CAP) {
        r->wins++;
    }
    if (r->best_turns == 0 || turns < r->best_turns) {
        r->best_turns = turns;
    }
}

/* A first pass after many failures counts less; solving it again in
 * another way repairs it. Running the same program again does not. */
static int mission_mastery(const MissionRecord *r)
{
    if (r->passes == 0) {
        return 0;
    }
    int doubt = r->failures_before * 10 - (r->solutions - 1) * 20;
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

bool brain_solid(const Brain *b, int mission)
{
    return mission_mastery(&b->missions[mission]) >= SOLID_MASTERY;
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

HelpLevel brain_help(const Brain *b, int mission)
{
    int failures = b->missions[mission].failures_in_row;
    return failures >= HINT_AFTER       ? HELP_HINT
           : failures >= TELL_AFTER     ? HELP_TELL
           : failures >= QUESTION_AFTER ? HELP_QUESTION
                                        : HELP_NONE;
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

static const char *const habit_keys[HABIT_COUNT] = {"syntax", "output", "loop", "memory", "runtime", "format"};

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
        put(text, sizeof text, "mission %s %d %d %d %d %d %d", mission_at(i)->id, r->passes, r->failures,
            r->failures_before, r->failures_in_row, r->best_steps, r->solutions);
        for (int k = 0; k < BRAIN_SOLUTIONS; k++) {
            put(text, sizeof text, " %x", (unsigned)r->solved[k]);
        }
        put(text, sizeof text, "\n");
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

static void load_mission(const char *line, Brain *b)
{
    char name[32];
    MissionRecord r;
    unsigned solved[BRAIN_SOLUTIONS] = {0};
    memset(&r, 0, sizeof r);
    int got = sscanf(line, "mission %31s %d %d %d %d %d %d %x %x %x %x", name, &r.passes, &r.failures,
                     &r.failures_before, &r.failures_in_row, &r.best_steps, &r.solutions, &solved[0], &solved[1],
                     &solved[2], &solved[3]);
    if (got < 6) {
        return;
    }
    if (got == 6) {
        r.solutions = r.passes; /* from before solutions were told apart */
    }
    for (int i = 0; i < BRAIN_SOLUTIONS; i++) {
        r.solved[i] = solved[i];
    }
    const int numbers[] = {r.passes, r.failures, r.failures_before, r.failures_in_row, r.best_steps, r.solutions};
    for (size_t i = 0; i < sizeof numbers / sizeof numbers[0]; i++) {
        if (numbers[i] < 0 || numbers[i] > 1000000) {
            return;
        }
    }
    int i = mission_find(name);
    if (i >= 0) {
        b->missions[i] = r;
    }
}

static void load_line(const char *line, Brain *b)
{
    char name[32];
    int count;
    FieldRecord won;
    if (sscanf(line, "field-last %31s", name) == 1) {
        int i = field_find(name);
        b->field = i >= 0 ? i : 0;
    } else if (sscanf(line, "field %31s %d %d", name, &won.wins, &won.best_turns) == 3) {
        int i = field_find(name);
        if (i >= 0 && won.wins >= 0 && won.wins <= COUNT_CAP && won.best_turns >= 0 && won.best_turns <= COUNT_CAP &&
            (won.wins > 0 || won.best_turns == 0)) {
            b->fields[i] = won;
        }
    } else if (strncmp(line, "mission ", 8) == 0) {
        load_mission(line, b);
    } else if (sscanf(line, "habit %31s %d", name, &count) == 2) {
        for (int i = 0; i < HABIT_COUNT; i++) {
            if (strcmp(name, habit_keys[i]) == 0 && count >= 0 && count <= COUNT_CAP) {
                b->habits[i] = count;
            }
        }
    } else if (sscanf(line, "last %31s", name) == 1) {
        int i = mission_find(name);
        b->last = i >= 0 ? i : 0;
    }
}

bool brain_load_from(const char *path, Brain *b, int *source)
{
    static char text[FILE_BYTES];
    if (!file_load_record_from(path, text, sizeof text, NULL, NULL, source)) {
        return false;
    }
    for (char *line = strtok(text, "\r\n"); line != NULL; line = strtok(NULL, "\r\n")) {
        load_line(line, b);
    }
    return true;
}

bool brain_load(const char *path, Brain *b)
{
    return brain_load_from(path, b, NULL);
}
