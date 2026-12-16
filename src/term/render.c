#include "term/render.h"

#include <math.h>

#include "term/font.h"

#define ATLAS_COLS 32

Color palette_color(PaletteIndex index, bool high_contrast)
{
    Rgb rgb = palette_rgb(index, high_contrast);
    Color c = {rgb.r, rgb.g, rgb.b, 255};
    return c;
}

bool term_renderer_init(TermRenderer *renderer)
{
    int count = font_glyph_count();
    int rows = (count + ATLAS_COLS - 1) / ATLAS_COLS;
    Image image = GenImageColor(ATLAS_COLS * FONT_CELL_W, rows * FONT_CELL_H, BLANK);
    for (int g = 0; g < count; g++) {
        const uint8_t *bits = font_glyph_rows(g);
        int ox = (g % ATLAS_COLS) * FONT_CELL_W;
        int oy = (g / ATLAS_COLS) * FONT_CELL_H;
        for (int y = 0; y < FONT_CELL_H; y++) {
            for (int x = 0; x < FONT_CELL_W; x++) {
                if (bits[y] & (0x80 >> x)) {
                    ImageDrawPixel(&image, ox + x, oy + y, WHITE);
                }
            }
        }
    }
    renderer->atlas = LoadTextureFromImage(image);
    renderer->atlas_cols = ATLAS_COLS;
    UnloadImage(image);
    SetTextureFilter(renderer->atlas, TEXTURE_FILTER_POINT);
    return renderer->atlas.id != 0;
}

void term_renderer_free(TermRenderer *renderer)
{
    UnloadTexture(renderer->atlas);
    renderer->atlas.id = 0;
}

/* Cheap deterministic hash, so trembling looks random but replays identically. */
static unsigned hash3(int x, int y, int t)
{
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)t * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

void term_renderer_draw(const TermRenderer *renderer, const Grid *grid, const RenderOptions *options)
{
    bool blink_off = !options->reduce_motion && fmod(options->time, 1.0) >= 0.55;
    int shake_tick = (int)(options->time * 12.0);

    ClearBackground(palette_color(PAL_BG, options->high_contrast));

    for (int y = 0; y < grid->rows; y++) {
        for (int x = 0; x < grid->cols; x++) {
            const Cell *cell = grid_at_const(grid, x, y);
            PaletteIndex fg = (PaletteIndex)cell->style.fg;
            PaletteIndex bg = (PaletteIndex)cell->style.bg;
            if (cell->style.attr & ATTR_REVERSE) {
                PaletteIndex tmp = fg;
                fg = bg;
                bg = tmp;
            }

            float px = (float)(x * FONT_CELL_W);
            float py = (float)(y * FONT_CELL_H);
            if (bg != PAL_BG) {
                DrawRectangle((int)px, (int)py, FONT_CELL_W, FONT_CELL_H, palette_color(bg, options->high_contrast));
            }

            if (cell->cp == ' ' || cell->cp == 0) {
                continue;
            }
            if ((cell->style.attr & ATTR_BLINK) && blink_off) {
                continue;
            }
            if ((cell->style.attr & ATTR_SHAKE) && !options->reduce_motion) {
                unsigned h = hash3(x, y, shake_tick);
                if ((h & 3u) == 0) { /* trembles a quarter of the time */
                    px += (float)((int)((h >> 2) % 3u) - 1);
                    py += (float)((int)((h >> 4) % 3u) - 1);
                }
            }

            int glyph = font_glyph_index(cell->cp);
            Rectangle src = {
                (float)((glyph % renderer->atlas_cols) * FONT_CELL_W),
                (float)((glyph / renderer->atlas_cols) * FONT_CELL_H),
                (float)FONT_CELL_W,
                (float)FONT_CELL_H,
            };
            Vector2 at = {px, py};
            DrawTextureRec(renderer->atlas, src, at, palette_color(fg, options->high_contrast));
        }
    }
}
