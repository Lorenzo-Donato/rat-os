#include "arena/trace.h"

#include <string.h>

static void add_lines(RunTrace *t, const BotReport *r)
{
    if (!r->ran || r->ally) {
        return;
    }
    for (int f = 0; f < VM_COVER_FILES; f++) {
        for (int i = 0; i < VM_COVER_LINES / 8; i++) {
            t->ran[f][i] |= r->lines.ran[f][i];
        }
    }
}

void trace_note(RunTrace *t, const Match *m, const BotProgram *bot)
{
    const Arena *a = &m->arena;
    if (bot->revision != t->revision) {
        *t = (RunTrace){.revision = bot->revision};
    }
    t->turns++;
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == SIDE_COLONY) {
            add_lines(t, &m->reports[i]);
        }
    }
    add_lines(t, &m->minds[SIDE_COLONY]);
    signs_note(&t->signs, a);
}

bool trace_ran(const RunTrace *t, int file, int line)
{
    return file >= 0 && file < VM_COVER_FILES && line >= 0 && line < VM_COVER_LINES && (t->ran[file][line / 8] >> (line % 8) & 1) != 0;
}
