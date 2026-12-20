#include "arena/profile.h"

#include <stdlib.h>
#include <string.h>

/* The steps of each line, all rats together; and the calls and heap blocks
 * of each function. */
static int line_steps[VM_COVER_FILES][VM_COVER_LINES];
static int fn_calls[VM_MAX_FUNCS];
static int fn_allocs[VM_MAX_FUNCS];

static void add_up(const Arena *a, Side side, const BotReport reports[ARENA_MAX_UNITS], int *total)
{
    memset(line_steps, 0, sizeof line_steps);
    memset(fn_calls, 0, sizeof fn_calls);
    memset(fn_allocs, 0, sizeof fn_allocs);
    *total = 0;
    for (int u = 0; u < a->unit_count; u++) {
        if (a->units[u].side != side || !reports[u].ran || reports[u].ally) {
            continue;
        }
        *total += reports[u].steps;
        for (int f = 0; f < VM_COVER_FILES; f++) {
            for (int l = 0; l < VM_COVER_LINES; l++) {
                line_steps[f][l] += reports[u].lines.steps[f][l];
            }
        }
        for (int f = 0; f < VM_MAX_FUNCS; f++) {
            fn_calls[f] += reports[u].lines.calls[f];
            fn_allocs[f] += reports[u].lines.allocs[f];
        }
    }
}

/* The line where the next function of the same file starts. */
static int end_of(const BotProgram *bot, const VmFunction *fn)
{
    int end = VM_COVER_LINES;
    for (int i = 0; i < bot->func_count; i++) {
        const VmFunction *o = &bot->funcs[i];
        if (o->file_index == fn->file_index && o->line > fn->line && o->line < end) {
            end = o->line;
        }
    }
    return end;
}

static int more_steps(const void *a, const void *b)
{
    const ProfileRow *x = a;
    const ProfileRow *y = b;
    return x->steps != y->steps ? (x->steps < y->steps) - (x->steps > y->steps) : strcmp(x->fn->name, y->fn->name);
}

int profile_turn(const BotProgram *bot, const Arena *a, Side side, const BotReport reports[ARENA_MAX_UNITS],
                 ProfileRow out[VM_MAX_FUNCS], int *total)
{
    int rows = 0;
    add_up(a, side, reports, total);
    for (int i = 0; i < bot->func_count; i++) {
        const VmFunction *fn = &bot->funcs[i];
        ProfileRow row = {.fn = fn, .calls = fn_calls[i], .allocs = fn_allocs[i]};
        int end = fn->file_index < VM_COVER_FILES ? end_of(bot, fn) : 0;
        for (int l = fn->line; l < end; l++) {
            int steps = line_steps[fn->file_index][l];
            row.steps += steps;
            if (steps > row.hot_steps) {
                row.hot_steps = steps;
                row.hot_line = l;
            }
        }
        if (row.steps > 0) {
            out[rows++] = row;
        }
    }
    qsort(out, (size_t)rows, sizeof out[0], more_steps);
    return rows;
}

int profile_keep(const ProfileRow *rows, int count, ProfileFilter which, int total, int *out)
{
    int n = 0;
    for (int i = 0; i < count; i++) {
        const bool keep = which == PROFILE_ALL ? true
                        : which == PROFILE_ALLOCS ? rows[i].allocs > 0
                                                  : total > 0 && rows[i].steps * 10 >= total;
        if (keep) {
            out[n++] = i;
        }
    }
    return n;
}
