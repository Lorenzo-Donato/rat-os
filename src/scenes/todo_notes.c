#include "scenes/todo_notes.h"

#include <stdio.h>

#include "core/i18n.h"

void todo_notes(EditorView *ev, const LiveCode *live)
{
    static const PaletteIndex colors[TODO_STATES] = {PAL_AMBER, PAL_NOTE, PAL_AMBER, PAL_NOTE, PAL_SIGNAL, PAL_FAULT, PAL_SIGNAL};
    Todo todos[TODO_MOST];
    static char texts[EDITOR_NOTES][2][64]; /* one editor is drawn at a time */
    const int count = live != NULL ? live_todos(live, todos) : 0;
    ev->note_count = 0;
    for (int i = 0; i < count && i < EDITOR_NOTES; i++) {
        const Todo *t = &todos[i];
        const char *text = todo_state_name(t->state, false), *brief = todo_state_name(t->state, true);
        if (t->state == TODO_RAN && t->goal > 0) {
            char count_text[56];
            todo_count(t, count_text, sizeof count_text);
            snprintf(texts[i][0], sizeof texts[i][0], tr(S_NW_COUNTING), count_text);
            snprintf(texts[i][1], sizeof texts[i][1], tr(S_NW_COUNTING_SHORT), t->now, t->goal);
            text = texts[i][0];
            brief = texts[i][1];
        }
        ev->notes[ev->note_count++] = (EditorNote){t->line, text, brief, colors[t->state]};
    }
}

PaletteIndex now_color(NowKind kind)
{
    static const PaletteIndex colors[NOW_LINES] = {
        [NOW_TASK] = PAL_SIGNAL, [NOW_HOW] = PAL_SIGNAL, [NOW_WHERE] = PAL_NOTE, [NOW_SEEN] = PAL_PHOSPHOR, [NOW_WHY] = PAL_DIM, [NOW_CHECK] = PAL_AMBER,
    };
    return colors[kind];
}
