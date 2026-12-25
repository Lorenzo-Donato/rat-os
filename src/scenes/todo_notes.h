#ifndef RATOS_TODO_NOTES_H
#define RATOS_TODO_NOTES_H

#include "guide/coach.h"
#include "guide/live_code.h"
#include "scenes/editor_view.h"

/* Writes beside each TODO, on the screen only, whether it is still to do,
 * written, failing or done. NULL takes the notes away. */
void todo_notes(EditorView *ev, const LiveCode *live);

/* The color of each line of "what to do now", the same in every module. */
PaletteIndex now_color(NowKind kind);

#endif
