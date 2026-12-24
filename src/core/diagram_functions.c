/* The whiteboards on functions, drawings and threads, at full size. */
#include <stdio.h>

#include "core/diagram_pen.h"

static void say(Grid *g, const Board *b, int x, int y, const char *s, PaletteIndex color)
{
    pen_print(g, b->x + x, b->y + y, s, diagram_ink(color), b->x, b->y, b->w, b->h);
}

static void frame(Grid *g, const Board *b, int x, int w, const char *title, PaletteIndex color)
{
    pen_box(g, b->x + x, b->y + 1, w, 4, title, color, b->x, b->y, b->w, b->h);
}

static void rat(Grid *g, const Board *b)
{
    pen_rat_artist(g, b->x + b->w - 9, b->y + 1, b->frame, b->x, b->y, b->w, b->h);
}

void draw_full_functions(Grid *g, const Board *b)
{
    const bool en = b->lang == LANG_EN;
    if (b->frame == 0) {
        frame(g, b, 2, 15, en ? "system" : "sistema", PAL_DIM);
        say(g, b, 4, 2, "$ ./missao", PAL_DIM);
        frame(g, b, 23, 21, "int main(void)", PAL_AMBER);
        say(g, b, 25, 2, "a = area(3, 4);", PAL_AMBER);
        say(g, b, 25, 3, "return 0;", PAL_PHOSPHOR);
        frame(g, b, 50, 21, "int area(l, a)", PAL_SIGNAL);
        say(g, b, 52, 2, "l = 3   a = 4", PAL_SIGNAL);
        say(g, b, 52, 3, "return l * a;", PAL_PHOSPHOR);
        pen_arrow_h(g, b->x + 18, b->x + 22, b->y + 2, PAL_AMBER, b->x, b->y, b->w, b->h);
        pen_arrow_h(g, b->x + 45, b->x + 49, b->y + 2, PAL_SIGNAL, b->x, b->y, b->w, b->h);
        say(g, b, 2, 5, en ? "back: 12 to main, then 0 to the system" : "volta: 12 para a main, depois 0 para o sistema", PAL_DIM);
    } else if (b->frame == 1) {
        frame(g, b, 2, 26, "return 0;", PAL_SIGNAL);
        say(g, b, 4, 2, en ? "it went well" : "deu tudo certo", PAL_SIGNAL);
        say(g, b, 4, 3, en ? "the script goes on" : "o script continua", PAL_PHOSPHOR);
        frame(g, b, 32, 28, "return 1;", PAL_FAULT);
        say(g, b, 34, 2, en ? "there was an error" : "houve um erro", PAL_FAULT);
        say(g, b, 34, 3, en ? "each error, a number" : "cada erro, um número", PAL_PHOSPHOR);
        rat(g, b);
    } else {
        say(g, b, 2, 1, en ? "call                 1   2   3" : "chamada              1   2   3", PAL_DIM);
        say(g, b, 2, 2, "int n = 0;           1   1   1", PAL_FAULT);
        say(g, b, 2, 3, "static int n = 0;    1   2   3", PAL_SIGNAL);
        say(g, b, 38, 2, en ? "on the stack" : "na pilha", PAL_DIM);
        say(g, b, 38, 3, en ? "with the globals" : "com as globais", PAL_PHOSPHOR);
        say(g, b, 2, 5, en ? "the value after n++ in each call" : "o valor depois do n++ em cada chamada", PAL_DIM);
        rat(g, b);
    }
}

void draw_full_patterns(Grid *g, const Board *b)
{
    static const char *const stairs[4] = {"*", "**", "***", "****"};
    static const char *const pyramid[4] = {"   *", "  ***", " *****", "*******"};
    const bool en = b->lang == LANG_EN;
    const bool first = b->frame == 0;
    for (int i = 0; i < 4; i++) {
        char row[64];
        if (first) {
            snprintf(row, sizeof row, en ? "line %d: %d star(s)" : "linha %d: %d asterisco(s)", i + 1, i + 1);
        } else {
            snprintf(row, sizeof row, en ? "i=%d  spaces %d  stars %d" : "i=%d  espaços %d  asteriscos %d", i, 3 - i, 2 * i + 1);
        }
        say(g, b, 4, 1 + i, first ? stairs[i] : pyramid[i], PAL_SIGNAL);
        say(g, b, 15, 1 + i, row, PAL_PHOSPHOR);
    }
    say(g, b, 48, 2, first ? "for i  1..n" : "n - 1 - i", PAL_AMBER);
    say(g, b, 48, 3, first ? "  for j  1..i" : "2 * i + 1", PAL_AMBER);
    rat(g, b);
}

void draw_full_threads(Grid *g, const Board *b)
{
    const bool en = b->lang == LANG_EN;
    if (b->frame == 0) {
        say(g, b, 2, 1, "main  ───── create ──────────── join ─────", PAL_SIGNAL);
        say(g, b, 2, 2, "               └──── thread ─────┘", PAL_AMBER);
        say(g, b, 2, 4, en ? "between the two, nobody knows who is ahead" : "entre os dois, ninguém sabe quem está na frente", PAL_DIM);
    } else if (b->frame == 1) {
        say(g, b, 2, 1, en ? "A   reads 5     writes 6" : "A   lê 5        grava 6", PAL_SIGNAL);
        say(g, b, 2, 2, en ? "B     reads 5     writes 6" : "B     lê 5        grava 6", PAL_AMBER);
        say(g, b, 2, 4, en ? "total: 6, and it should be 7. The RatVM stops here." : "total: 6, e devia ser 7. A RatVM para aqui.", PAL_FAULT);
    } else {
        say(g, b, 2, 1, "A   lock  5 + 1 = 6  unlock", PAL_SIGNAL);
        say(g, b, 2, 2, "B                            lock  6 + 1 = 7  unlock", PAL_AMBER);
        say(g, b, 2, 4, en ? "total: 7. The order may vary, the total does not." : "total: 7. A ordem pode variar, o total não.", PAL_SIGNAL);
    }
    rat(g, b);
}
