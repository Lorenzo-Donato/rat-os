#include "scenes/todo_notes.h"

void todo_notes(EditorView *ev, const LiveCode *live)
{
    static const PaletteIndex colors[TODO_STATES] = {PAL_AMBER, PAL_NOTE, PAL_AMBER, PAL_NOTE, PAL_SIGNAL, PAL_FAULT, PAL_SIGNAL};
    Todo todos[TODO_MOST];
    const int count = live != NULL ? live_todos(live, todos) : 0;
    ev->note_count = 0;
    for (int i = 0; i < count && i < EDITOR_NOTES; i++) {
        ev->notes[ev->note_count++] = (EditorNote){todos[i].line, todo_state_name(todos[i].state, false), todo_state_name(todos[i].state, true), colors[todos[i].state]};
    }
}

PaletteIndex now_color(NowKind kind)
{
    static const PaletteIndex colors[NOW_LINES] = {
        [NOW_TASK] = PAL_SIGNAL, [NOW_HOW] = PAL_SIGNAL, [NOW_WHERE] = PAL_NOTE, [NOW_SEEN] = PAL_PHOSPHOR, [NOW_WHY] = PAL_DIM, [NOW_CHECK] = PAL_AMBER,
    };
    return colors[kind];
}
