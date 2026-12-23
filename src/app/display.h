#ifndef RATOS_APP_DISPLAY_H
#define RATOS_APP_DISPLAY_H

#include <stdbool.h>

#include "app/app.h"
#include "fx/crt.h"
#include "raylib.h"
#include "term/grid.h"
#include "term/render.h"

/* Everything between the grid and the window: the font, the CRT and where
 * the picture lands. */

typedef struct {
    TermRenderer renderer;
    Rectangle picture;
    float curvature;
    RenderTexture2D screen;
    Crt crt;
    float rest;      /* 0 to 1: how much the CRT gives way to the text */
} Display;

bool display_init(Display *d);
void display_layout(App *app, Display *d);
void display_free(Display *d);
void display_draw(Display *d, const App *app, const char *screenshot);
GridPointer display_pointer(const Grid *g, const Display *d);

#endif
