#include "memories/native.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const loads[NATIVE_LOADS] = NATIVE_LOAD_NAMES;
static const char *const allocators[NATIVE_ALLOCATORS] = NATIVE_ALLOCATOR_NAMES;

/* Much more than any load takes, even on a slow computer. */
#define PATIENCE_SECONDS 60

bool native_fits(int load, int allocator)
{
    switch (allocator) {
    case NATIVE_ARENA: return load == NATIVE_BURST;
    case NATIVE_POOL: return load == NATIVE_SAME;
    default: return true;
    }
}

/* --- what memlab says -------------------------------------------------------------- */

/* A line is a word and its value. */
static bool read_line(const char *line, NativeResult *r, int *sizes)
{
    char word[16];
    char value[48];
    if (sscanf(line, "%15s %47[^\r\n]", word, value) != 2) {
        return false;
    }
    if (strcmp(word, "allocator") == 0) {
        snprintf(r->version, sizeof r->version, "%.*s", (int)sizeof r->version - 1, value);
    } else if (strcmp(word, "ns") == 0) {
        r->ns = strtod(value, NULL);
    } else if (strcmp(word, "live") == 0) {
        r->live = strtoll(value, NULL, 10);
    } else if (strcmp(word, "peak") == 0) {
        r->peak = strtoll(value, NULL, 10);
    } else if (strcmp(word, "after") == 0) {
        r->after = strtoll(value, NULL, 10);
    } else if (strcmp(word, "size") == 0 && *sizes < NATIVE_SIZES) {
        r->size[(*sizes)++] = (int)strtol(value, NULL, 10);
    } else if (strcmp(word, "missing") == 0) {
        r->state = NATIVE_MISSING;
    } else {
        return false;
    }
    return true;
}

bool native_read(const char *text, NativeResult *out)
{
    NativeResult r = {.state = NATIVE_DONE};
    int sizes = 0;
    bool first = true;
    while (*text != 0) {
        char line[96];
        const size_t n = strcspn(text, "\n");
        snprintf(line, sizeof line, "%.*s", (int)(n < sizeof line ? n : sizeof line - 1), text);
        line[strcspn(line, "\r")] = 0;
        text += n + (text[n] == '\n');
        if (first ? strcmp(line, "memlab 1") != 0 : strcmp(line, "end") != 0 && !read_line(line, &r, &sizes)) {
            return false;
        }
        if (!first && strcmp(line, "end") == 0) {
            const bool whole = r.state == NATIVE_MISSING || sizes == NATIVE_SIZES || (r.ns > 0 && r.live > 0);
            *out = whole ? r : *out;
            return whole;
        }
        first = false;
    }
    return false;
}

/* --- running it --------------------------------------------------------------------- */

void native_open(NativeLab *lab, const char *folder)
{
#ifdef _WIN32
    snprintf(lab->program, sizeof lab->program, "%smemlab.exe", folder);
#else
    snprintf(lab->program, sizeof lab->program, "%smemlab", folder);
#endif
}

/* Starts the next allocator that is waiting, or ends the round. */
static void next(NativeLab *lab)
{
    for (lab->allocator = 0; lab->allocator < NATIVE_ALLOCATORS; lab->allocator++) {
        NativeResult *r = &lab->result[lab->load][lab->allocator];
        if (r->state != NATIVE_WAITING) {
            continue;
        }
        const char *const args[] = {loads[lab->load], allocators[lab->allocator], NULL};
        if (process_start(&lab->process, lab->program, args)) {
            r->state = NATIVE_RUNNING;
            return;
        }
        r->state = NATIVE_FAILED;
    }
    lab->running = false;
}

void native_start(NativeLab *lab, int load)
{
    native_stop(lab);
    lab->load = load;
    lab->running = true;
    for (int a = 0; a < NATIVE_ALLOCATORS; a++) {
        lab->result[load][a] = (NativeResult){.state = native_fits(load, a) ? NATIVE_WAITING : NATIVE_UNFIT};
    }
    next(lab);
}

void native_step(NativeLab *lab)
{
    if (!lab->running) {
        return;
    }
    if (process_running(&lab->process)) {
        if (process_seconds(&lab->process) < PATIENCE_SECONDS) {
            return;
        }
        process_stop(&lab->process);
    }
    NativeResult *r = &lab->result[lab->load][lab->allocator];
    if (lab->process.exit_code != 0 || !native_read(lab->process.text, r)) {
        *r = (NativeResult){.state = NATIVE_FAILED};
    }
    next(lab);
}

void native_stop(NativeLab *lab)
{
    if (!lab->running) {
        return;
    }
    process_stop(&lab->process);
    lab->running = false;
    for (int a = 0; a < NATIVE_ALLOCATORS; a++) {
        NativeResult *r = &lab->result[lab->load][a];
        if (r->state == NATIVE_WAITING || r->state == NATIVE_RUNNING) {
            r->state = NATIVE_IDLE;
        }
    }
}
