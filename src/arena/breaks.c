#include "arena/breaks.h"

#include <stdio.h>
#include <string.h>

static void drop(Breaks *b, int i)
{
    memmove(&b->at[i], &b->at[i + 1], sizeof b->at[0] * (size_t)(b->count - i - 1));
    b->count--;
}

bool breaks_toggle(Breaks *b, const char *path, int line)
{
    for (int i = 0; i < b->count; i++) {
        if (b->at[i].line == line && strcmp(b->at[i].path, path) == 0) {
            drop(b, i);
            return true;
        }
    }
    if (b->count == BREAKS_MAX) {
        return false;
    }
    snprintf(b->at[b->count].path, sizeof b->at[0].path, "%s", path);
    b->at[b->count++].line = line;
    return true;
}

bool breaks_watch(Breaks *b, bool shared, int from, int to)
{
    for (int i = 0; i < b->watch_count; i++) {
        if (b->watch[i].shared == shared && b->watch[i].from == from && b->watch[i].to == to) {
            memmove(&b->watch[i], &b->watch[i + 1], sizeof b->watch[0] * (size_t)(b->watch_count - i - 1));
            b->watch_count--;
            return true;
        }
    }
    if (b->watch_count == BREAKS_WATCH_MAX) {
        return false;
    }
    b->watch[b->watch_count++] = (MemWatch){shared, from, to};
    return true;
}

void breaks_unwatch(Breaks *b)
{
    b->watch_count = 0;
}

void breaks_shift(Breaks *b, const char *path, int line, int by)
{
    for (int i = b->count - 1; i >= 0; i--) {
        if (b->at[i].line <= line || strcmp(b->at[i].path, path) != 0) {
            continue;
        }
        b->at[i].line += by;
        if (b->at[i].line <= line) {
            drop(b, i); /* its line was deleted */
        }
    }
}

int breaks_in(const Breaks *b, const char *path, int out[BREAKS_MAX])
{
    int n = 0;
    for (int i = 0; i < b->count; i++) {
        if (strcmp(b->at[i].path, path) == 0) {
            out[n++] = b->at[i].line;
        }
    }
    return n;
}

int breaks_trace(const VmResult *vm, const int *lines, int count, int from, bool backward)
{
    int dir = backward ? -1 : 1;
    for (int i = from + dir; i >= 0 && i < vm->trace_count; i += dir) {
        const VmSnapshot *step = &vm->trace[i];
        if (step->file != 0) continue;
        for (int j = 0; j < count; j++) {
            if (step->line == lines[j]) return i;
        }
    }
    return -1;
}

static void find_step(const BotReport *r, int file, int line, BreakHit *out)
{
    out->step = -1;
    out->vars = r->acted_in == file && r->intent.line == line ? r->seen : "";
    for (int k = 0; k < r->trail_count; k++) {
        if (r->trail[k].file == file && r->trail[k].line == line) {
            out->step = k;
            out->vars = r->trail[k].vars;
            return;
        }
    }
}

bool breaks_hit(const Breaks *b, const BotProgram *bot, const Arena *a, const BotReport reports[ARENA_MAX_UNITS], BreakHit *out)
{
    for (int i = 0; i < b->count; i++) {
        int file;
        if (bot_source(bot, b->at[i].path, &file) == NULL) {
            continue;
        }
        for (int u = 0; u < a->unit_count; u++) {
            if (a->units[u].side == SIDE_COLONY && reports[u].ran && !reports[u].ally && vm_line_ran(&reports[u].lines, file, b->at[i].line)) {
                out->which = i;
                out->unit = u;
                find_step(&reports[u], file, b->at[i].line, out);
                return true;
            }
        }
    }
    return false;
}
