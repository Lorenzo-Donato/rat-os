#ifndef RATOS_EDITOR_PARTS_H
#define RATOS_EDITOR_PARTS_H

#include "app/app.h"
#include "core/buffer.h"
#include "scenes/editor_view.h"

/* What the files of the editor share. */

int editor_rows_between(const Buffer *b, int first, int last, int cols);
void editor_pointer_input(EditorView *ev, const App *app);

#endif
