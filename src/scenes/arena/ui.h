#ifndef RATOS_ARENA_UI_H
#define RATOS_ARENA_UI_H

#include "scenes/arena/session.h"
#include "term/grid.h"

/* The look and the small texts the Arena's workspaces share. */

enum { ST_FRAME, ST_TEXT, ST_DIM, ST_WARM, ST_FAULT, ST_BAR, ST_BAR_DIM, ST_SEL };

const Style *arena_styles(void);   /* indexed by ST_* */

/* A color over the background, and the background over the color. */
Style arena_ink(PaletteIndex color);
Style arena_stamp(PaletteIndex color);

/* "move(EAST)", or "-" when the rat asked for nothing. */
void arena_intent_text(const Intent *in, char *out, size_t size);

/* An operation's color, the same on the map and in the code. */
PaletteIndex arena_op_color(ActionKind kind);

/* How an event is written: trouble, good news, steps, or the rest. */
Style arena_event_style(EventKind kind);

/* The build's error or summary and its warnings, in a window. */
void arena_draw_build(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

#endif
