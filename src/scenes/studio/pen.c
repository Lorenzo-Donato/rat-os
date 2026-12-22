#include "scenes/studio/pen.h"

Style pen_ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

void pen_text(Pen *pen, int max_lines, const char *text, PaletteIndex color)
{
    int room = pen->last - pen->y + 1;
    if (room > 0) {
        pen->y += grid_print_wrapped(pen->g, panel_x(pen->g) + 2, pen->y, panel_text_w(pen->g),
                                     max_lines < room ? max_lines : room, text, pen_ink(color));
    }
}

bool pen_section(Pen *pen, const char *title, const char *text, PaletteIndex color)
{
    /* below the screen nothing is drawn, but the rows are still counted */
    int rows = grid_print_wrapped(pen->g, 0, pen->g->rows, panel_text_w(pen->g), 100, text, pen_ink(color));
    if (pen->y + 1 + rows > pen->last) {
        return false;
    }
    pen->y++;
    pen_text(pen, 1, title, PAL_DIM);
    pen_text(pen, rows, text, color);
    return true;
}
