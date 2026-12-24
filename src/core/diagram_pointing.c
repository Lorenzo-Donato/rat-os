/* The whiteboards on what a function receives and on texts, at full size. */
#include "core/diagram_pen.h"

static void say(Grid *g, const Board *b, int x, int y, const char *s, PaletteIndex color)
{
    pen_print(g, b->x + x, b->y + y, s, diagram_ink(color), b->x, b->y, b->w, b->h);
}

static void rat(Grid *g, const Board *b)
{
    pen_rat_artist(g, b->x + b->w - 9, b->y + 1, b->frame, b->x, b->y, b->w, b->h);
}

void draw_full_passing(Grid *g, const Board *b)
{
    const bool en = b->lang == LANG_EN;
    if (b->frame == 0) {
        say(g, b, 2, 1, "main   a [ 5 ]", PAL_SIGNAL);
        say(g, b, 2, 3, "f      x [ 5 ] ──> [ 6 ]    x = x + 1;", PAL_AMBER);
        say(g, b, 20, 1, en ? "f(a);       still 5" : "f(a);       continua 5", PAL_PHOSPHOR);
        say(g, b, 2, 5, en ? "a = f(a);   keeps what return gave" : "a = f(a);   guarda o que o return deu", PAL_DIM);
    } else if (b->frame == 1) {
        say(g, b, 2, 1, "main   a [ 5 ] ──> [ 6 ]", PAL_SIGNAL);
        say(g, b, 2, 2, "           ▲", PAL_DIM);
        say(g, b, 2, 3, "f      x [ &a ]             *x = *x + 1;", PAL_AMBER);
        say(g, b, 30, 1, "f(&a);", PAL_PHOSPHOR);
        say(g, b, 2, 5, en ? "C++ has int &x, a nickname. C passes the address." : "C++ tem int &x, um apelido. C passa o endereço.", PAL_DIM);
    } else {
        say(g, b, 2, 1, "v      [ 4 ][ 9 ][ 2 ]", PAL_SIGNAL);
        say(g, b, 2, 2, "              ▲", PAL_DIM);
        say(g, b, 2, 3, "main   p [ &v[1] ]          f(&p);", PAL_PHOSPHOR);
        say(g, b, 2, 4, "f      x [ &p ]             *x = &v[1];", PAL_AMBER);
        say(g, b, 2, 5, en ? "x: where p is    *x: p itself    **x: the 9" : "x: onde p está   *x: o próprio p   **x: o 9", PAL_DIM);
    }
    rat(g, b);
}

void draw_full_texts(Grid *g, const Board *b)
{
    const bool en = b->lang == LANG_EN;
    if (b->frame == 0) {
        say(g, b, 2, 1, "s   [ r ][ a ][ t ][ o ][\\0 ][ # ][ # ]", PAL_SIGNAL);
        say(g, b, 2, 2, "      0    1    2    3    4    5    6", PAL_DIM);
        say(g, b, 2, 4, en ? "strlen(s) is 4: the letters" : "strlen(s) é 4: as letras", PAL_PHOSPHOR);
        say(g, b, 2, 5, en ? "malloc needs 5: the \\0 too" : "o malloc pede 5: o \\0 também", PAL_AMBER);
    } else if (b->frame == 1) {
        say(g, b, 2, 1, "s   [ r ][ a ][ t ][ @ ][ l ][ a ][ b ][\\0 ]", PAL_SIGNAL);
        say(g, b, 2, 2, "      ▲                   ▲", PAL_DIM);
        say(g, b, 2, 3, "      s                   s + 4", PAL_AMBER);
        say(g, b, 2, 5, en ? "printf(\"%s\", s + 4) shows lab, and nothing was copied" : "printf(\"%s\", s + 4) mostra lab, e nada foi copiado", PAL_PHOSPHOR);
    } else {
        say(g, b, 2, 1, en ? "names[0] ──> \"rita\"" : "nomes[0] ──> \"rita\"", PAL_SIGNAL);
        say(g, b, 2, 2, en ? "names[1] ──> \"caco\"" : "nomes[1] ──> \"caco\"", PAL_SIGNAL);
        say(g, b, 2, 3, en ? "names[2] ──> \"nina\"" : "nomes[2] ──> \"nina\"", PAL_SIGNAL);
        say(g, b, 28, 1, en ? "names        char **" : "nomes        char **", PAL_AMBER);
        say(g, b, 28, 2, en ? "names[1]     char *   caco" : "nomes[1]     char *   caco", PAL_PHOSPHOR);
        say(g, b, 28, 3, en ? "names[1][0]  char     c" : "nomes[1][0]  char     c", PAL_PHOSPHOR);
        say(g, b, 2, 5, "int main(int argc, char **argv)", PAL_DIM);
    }
    rat(g, b);
}
