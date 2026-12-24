/* The whiteboards on bits, functions as values and data in columns, at
 * full size. */
#include "core/diagram_pen.h"

static void say(Grid *g, const Board *b, int x, int y, const char *s, PaletteIndex color)
{
    pen_print(g, b->x + x, b->y + y, s, diagram_ink(color), b->x, b->y, b->w, b->h);
}

static void rat(Grid *g, const Board *b)
{
    pen_rat_artist(g, b->x + b->w - 9, b->y + 1, b->frame, b->x, b->y, b->w, b->h);
}

void draw_full_bits(Grid *g, const Board *b)
{
    const bool en = b->lang == LANG_EN;
    if (b->frame == 0) {
        say(g, b, 2, 1, en ? "worth     8   4   2   1" : "vale      8   4   2   1", PAL_DIM);
        say(g, b, 2, 2, "11   =  [ 1 ][ 0 ][ 1 ][ 1 ]", PAL_SIGNAL);
        say(g, b, 2, 3, "1 << 2  [ 0 ][ 1 ][ 0 ][ 0 ]", PAL_AMBER);
        say(g, b, 38, 2, "8 + 2 + 1 = 11", PAL_PHOSPHOR);
        say(g, b, 38, 3, en ? "a mask: bit 2, alone" : "máscara: o bit 2, sozinho", PAL_PHOSPHOR);
        say(g, b, 2, 5, en ? "each place is worth twice the one to its right" : "cada casa vale o dobro da que está à direita", PAL_DIM);
    } else if (b->frame == 1) {
        say(g, b, 2, 1, en ? "rat |=  f    lights     0101 | 0010 = 0111" : "rato |=  f   acende     0101 | 0010 = 0111", PAL_SIGNAL);
        say(g, b, 2, 2, en ? "rat &= ~f    puts out   0111 & 1101 = 0101" : "rato &= ~f   apaga      0111 & 1101 = 0101", PAL_AMBER);
        say(g, b, 2, 3, en ? "rat ^=  f    flips      0101 ^ 0010 = 0111" : "rato ^=  f   inverte    0101 ^ 0010 = 0111", PAL_PHOSPHOR);
        say(g, b, 2, 4, en ? "rat &   f    asks       0111 & 0010 = 0010" : "rato &   f   pergunta   0111 & 0010 = 0010", PAL_NOTE);
    } else {
        say(g, b, 2, 1, en ? "[ noise ][ strength ][ channel ][ source ]" : "[ ruído ][   força   ][  canal  ][ origem ]", PAL_DIM);
        say(g, b, 2, 2, "   00       0011010       011       0101", PAL_SIGNAL);
        say(g, b, 2, 3, en ? ">> 4  brings the channel to place 0" : ">> 4  traz o canal para a casa 0", PAL_AMBER);
        say(g, b, 2, 4, en ? "& 7   cuts what is above it: 3" : "& 7   corta o que está acima dele: 3", PAL_PHOSPHOR);
    }
    rat(g, b);
}

void draw_full_callbacks(Grid *g, const Board *b)
{
    const bool en = b->lang == LANG_EN;
    if (b->frame == 0) {
        say(g, b, 2, 1, en ? "f  [ 0x100 ] ───> double(x) { return x * 2; }" : "f  [ 0x100 ] ───> dobra(x) { return x * 2; }", PAL_SIGNAL);
        say(g, b, 2, 2, en ? "f  [ 0x110 ] ───> negate(x) { return -x; }" : "f  [ 0x110 ] ───> nega(x)  { return -x; }", PAL_AMBER);
        say(g, b, 2, 4, "v[i] = f(v[i]);", PAL_PHOSPHOR);
        say(g, b, 22, 4, en ? "the same line, another behavior" : "a mesma linha, outro comportamento", PAL_DIM);
    } else if (b->frame == 1) {
        say(g, b, 2, 1, en ? "table[0] ───> eat" : "tabela[0] ───> come", PAL_SIGNAL);
        say(g, b, 2, 2, en ? "table[1] ───> dig" : "tabela[1] ───> cava", PAL_SIGNAL);
        say(g, b, 2, 3, en ? "table[2] ───> sleep" : "tabela[2] ───> dorme", PAL_SIGNAL);
        say(g, b, 28, 1, en ? "0 <= order < 3 ?" : "0 <= ordem < 3 ?", PAL_AMBER);
        say(g, b, 28, 2, en ? "table[order](energy, value);" : "tabela[ordem](energia, valor);", PAL_PHOSPHOR);
        say(g, b, 28, 3, en ? "no ladder of else if" : "sem escada de else if", PAL_DIM);
    } else {
        say(g, b, 2, 1, en ? "rat 1  trade ──┐" : "rato 1  ofício ──┐", PAL_SIGNAL);
        say(g, b, 2, 2, en ? "rat 2  trade ──┴──> miner { yield, eat }" : "rato 2  ofício ──┴──> minerador { rende, come }", PAL_SIGNAL);
        say(g, b, 2, 3, en ? "rat 3  trade ─────> scout { yield, eat }" : "rato 3  ofício ─────> batedor   { rende, come }", PAL_AMBER);
        say(g, b, 2, 5, en ? "r->trade->yield(r, hours);   each one does it its own way" : "r->oficio->rende(r, horas);  cada um faz do seu jeito", PAL_PHOSPHOR);
    }
    rat(g, b);
}

void draw_full_data(Grid *g, const Board *b)
{
    const bool en = b->lang == LANG_EN;
    if (b->frame == 0) {
        say(g, b, 2, 1, en ? "AoS  [id HUNGER energy x][id HUNGER energy x][id ..." : "AoS  [id FOME energia x][id FOME energia x][id ...", PAL_AMBER);
        say(g, b, 2, 3, en ? "SoA  hunger  [ 3 ][ 7 ][ 1 ][ 9 ][ 4 ][ 6 ] ..." : "SoA  fome    [ 3 ][ 7 ][ 1 ][ 9 ][ 4 ][ 6 ] ...", PAL_SIGNAL);
        say(g, b, 2, 4, en ? "     energy  [ 5 ][ 2 ][ 8 ][ 0 ][ 9 ][ 3 ] ..." : "     energia [ 5 ][ 2 ][ 8 ][ 0 ][ 9 ][ 3 ] ...", PAL_SIGNAL);
        say(g, b, 2, 5, en ? "rat i is cell i of every column" : "o rato i é a casa i de todas as colunas", PAL_DIM);
    } else {
        say(g, b, 2, 1, en ? "move    x += vx           x, vx" : "move    x += vx           x, vx", PAL_SIGNAL);
        say(g, b, 2, 2, en ? "bounce  0 <= x <= 99      x, vx" : "bate    0 <= x <= 99      x, vx", PAL_AMBER);
        say(g, b, 2, 3, en ? "tire    energy--          energy, vx" : "cansa   energia--         energia, vx", PAL_PHOSPHOR);
        say(g, b, 44, 1, en ? "one system," : "um sistema,", PAL_DIM);
        say(g, b, 44, 2, en ? "one loop," : "um laço,", PAL_DIM);
        say(g, b, 44, 3, en ? "the columns it needs" : "só as suas colunas", PAL_DIM);
    }
    rat(g, b);
}
