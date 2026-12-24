/* The whiteboards at full size, for R-07's Academy. */
#include <stdio.h>

#include "core/diagram.h"
#include "core/diagram_pen.h"

/* --- Full Whiteboard Renderers (used in R-07's Academy) ----------------------- */

static void draw_full_types(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    if (f == 0) {
        pen_byte_strip(g, x + 2, y,     1, "char   c = 'R'", PAL_AMBER, true, x, y, w, h);
        pen_byte_strip(g, x + 2, y + 1, 2, "short  s = 42 ", PAL_NOTE, false, x, y, w, h);
        pen_byte_strip(g, x + 2, y + 2, 4, "int    n = 99 ", PAL_SIGNAL, true, x, y, w, h);
        pen_byte_strip(g, x + 2, y + 3, 8, "double d = 3.5", PAL_PHOSPHOR, false, x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
        pen_print(g, x + 2, y + 5,
                      lang == LANG_EN ? "Each type chooses box size & rules! sizeof(int) == 4"
                                      : "Cada tipo escolhe o tamanho da caixa! sizeof(int) == 4",
                      diagram_ink(PAL_DIM), x, y, w, h);
    } else if (f == 1) {
        pen_mem_cell(g, x + 2, y + 1, 16, "int / int", "7 / 2 = 3",
                      lang == LANG_EN ? "drops .5!" : "perde .5!", PAL_AMBER, false, x, y, w, h);
        pen_arrow_h(g, x + 19, x + 25, y + 3, PAL_SIGNAL, x, y, w, h);
        pen_mem_cell(g, x + 27, y + 1, 22, "(double)a / b", "7.0 / 2 = 3.5",
                      lang == LANG_EN ? "keeps decimal!" : "mantém decimal!", PAL_SIGNAL, true, x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    } else {
        pen_mem_cell(g, x + 2, y + 1, 14, "char (1 B)", "'A' == 65", "ASCII", PAL_AMBER, true, x, y, w, h);
        pen_mem_cell(g, x + 19, y + 1, 18, "signed int", "-2B .. +2B",
                      lang == LANG_EN ? "has sign" : "com sinal", PAL_PHOSPHOR, false, x, y, w, h);
        pen_mem_cell(g, x + 40, y + 1, 18, "unsigned int", "0 .. +4B",
                      lang == LANG_EN ? "never < 0" : "sempre >= 0", PAL_SIGNAL, true, x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    }
}

static void draw_full_arrays(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    static const char *const addrs[4] = {"0x1000", "0x1004", "0x1008", "0x100C"};
    static const char *const vals[4]  = {"10", "20", "30", "40"};
    static const char *const lbls[4]  = {"v[0]", "v[1]", "v[2]", "v[3]"};
    for (int i = 0; i < 4; i++) {
        bool act = (f == 1 && i == 2) || (f == 0 && i == 0);
        pen_mem_cell(g, x + 2 + i * 11, y, 10, addrs[i], vals[i], lbls[i],
                      PAL_PHOSPHOR, act, x, y, w, h);
    }
    if (f == 0) {
        pen_print(g, x + 48, y + 2, "+4 B / int", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    } else if (f == 1) {
        pen_print(g, x + 24, y + 5, "▸ v[2] == *(v + 2) == 30", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    } else {
        pen_mem_cell(g, x + 46, y, 11, "0x1010", "✗ OUT", "v[4]!", PAL_FAULT, false, x, y, w, h);
        pen_print(g, x + 2, y + 5,
                      lang == LANG_EN ? "✗ v[4] is past the end (valid: 0..3). RatVM stops safely!"
                                      : "✗ v[4] passou do fim (válido: 0..3). A RatVM para seguro!",
                      diagram_ink(PAL_FAULT), x, y, w, h);
    }
}

static void draw_full_matrix(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    /* Left: 3x3 matrix m[y][x] */
    pen_print(g, x + 2, y + 1, "  x=0 x=1 x=2", diagram_ink(PAL_DIM), x, y, w, h);
    static const int mat[3][3] = {{4, 1, 7}, {2, 9, 3}, {6, 5, 8}};
    for (int r = 0; r < 3; r++) {
        char pre[8];
        snprintf(pre, sizeof pre, "y=%d ", r);
        pen_print(g, x + 1, y + 2 + r, pre, diagram_ink(PAL_DIM), x, y, w, h);
        for (int c = 0; c < 3; c++) {
            bool center = (r == 1 && c == 1);
            bool neigh = (f == 2) && ((r == 0 && c == 1) || (r == 2 && c == 1) || (r == 1 && c == 0) || (r == 1 && c == 2));
            bool row1 = (f == 1 && r == 1);
            char cell[8];
            snprintf(cell, sizeof cell, "[%d]", mat[r][c]);
            Style st = center ? pen_badge(PAL_BG, PAL_SIGNAL)
                     : neigh  ? diagram_ink(PAL_AMBER)
                     : row1   ? diagram_ink(PAL_SIGNAL)
                              : diagram_ink(PAL_PHOSPHOR);
            pen_print(g, x + 5 + c * 4, y + 2 + r, cell, st, x, y, w, h);
        }
    }
    if (f == 0) {
        pen_arrow_h(g, x + 19, x + 25, y + 3, PAL_SIGNAL, x, y, w, h);
        pen_print(g, x + 27, y + 2, "m[1][1] = 9", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 27, y + 3, lang == LANG_EN ? "row y=1, col x=1" : "linha y=1, coluna x=1", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
    } else if (f == 1) {
        pen_arrow_h(g, x + 19, x + 23, y + 3, PAL_AMBER, x, y, w, h);
        pen_print(g, x + 25, y + 1, "RAM: y * W + x  (W=3)", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, x + 25, y + 2, "[4][1][7] [2][9][3] [6][5][8]", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 25, y + 3, " y=0       y=1 (3..5) y=2", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 25, y + 4, "m[1][1] -> idx = 1*3 + 1 = 4", diagram_ink(PAL_NOTE), x, y, w, h);
    } else {
        pen_arrow_h(g, x + 19, x + 24, y + 3, PAL_AMBER, x, y, w, h);
        pen_print(g, x + 26, y + 1, "DX[4]={ 0, 1, 0,-1}", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 26, y + 2, "DY[4]={-1, 0, 1, 0}", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 26, y + 3,
                      lang == LANG_EN ? "4 neighbors of (1,1): (0,1)(1,2)(2,1)(1,0)"
                                      : "4 vizinhos de (1,1): (0,1)(1,2)(2,1)(1,0)",
                      diagram_ink(PAL_AMBER), x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
    }
}

static void draw_full_pointers(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    const char *xval = (f == 2) ? "25" : "10";
    pen_mem_cell(g, x + 3, y + 1, 14, "0x1000", xval, "int x", PAL_PHOSPHOR, f == 0 || f == 2, x, y, w, h);
    if (f >= 1) {
        pen_mem_cell(g, x + 28, y + 1, 14, "0x1004", "0x1000", "int *p = &x", PAL_AMBER, f == 1, x, y, w, h);
        pen_arrow_h(g, x + 27, x + 18, y + 3, f == 2 ? PAL_SIGNAL : PAL_AMBER, x, y, w, h);
    }
    if (f == 2) {
        pen_print(g, x + 46, y + 2, "*p = 25;", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 46, y + 3,
                      lang == LANG_EN ? "x becomes 25!" : "x vira 25!", diagram_ink(PAL_AMBER), x, y, w, h);
    } else if (f == 0) {
        pen_print(g, x + 22, y + 2,
                      lang == LANG_EN ? "x lives at address 0x1000" : "x mora no endereço 0x1000",
                      diagram_ink(PAL_AMBER), x, y, w, h);
    }
    pen_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
}

static void draw_full_memory_map(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    pen_box(g, x + 2, y + 1, 22, 5, lang == LANG_EN ? "0x1000 STACK" : "0x1000 PILHA",
             f == 1 ? PAL_SIGNAL : PAL_PHOSPHOR, x, y, w, h);
    if (f == 1) {
        pen_print(g, x + 4, y + 2, "cria(): int *p", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 4, y + 3, "p = 0x8000", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, x + 4, y + 4, "main(): ...", diagram_ink(PAL_DIM), x, y, w, h);
    } else if (f == 2) {
        pen_print(g, x + 4, y + 2, lang == LANG_EN ? "(cria() popped)" : "(cria() saiu!)", diagram_ink(PAL_DIM), x, y, w, h);
        pen_print(g, x + 4, y + 3, "main(): r=0x8000", diagram_ink(PAL_SIGNAL), x, y, w, h);
    } else {
        pen_print(g, x + 4, y + 2, lang == LANG_EN ? "local vars" : "variáveis locais", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 4, y + 3, lang == LANG_EN ? "auto-freed" : "some no return", diagram_ink(PAL_DIM), x, y, w, h);
    }

    pen_box(g, x + 31, y + 1, 29, 5, "0x8000 HEAP", f >= 1 ? PAL_AMBER : PAL_NOTE, x, y, w, h);
    if (f == 0) {
        pen_print(g, x + 33, y + 2, "malloc / calloc", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, x + 33, y + 3, lang == LANG_EN ? "lives until free()" : "vive até free()", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 33, y + 4, "0x6000 Glob · 0x10000 Str", diagram_ink(PAL_DIM), x, y, w, h);
    } else if (f == 1) {
        pen_print(g, x + 33, y + 2, "[ 10 | 20 | 30 ]", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 33, y + 3, "malloc(3*4) = 12B", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_arrow_h(g, x + 24, x + 30, y + 3, PAL_AMBER, x, y, w, h);
    } else {
        pen_print(g, x + 33, y + 2, "[ 10 | 20 | 30 ]", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 33, y + 3, lang == LANG_EN ? "alive! free(r) -> OK" : "vivo! free(r) -> OK", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_arrow_h(g, x + 24, x + 30, y + 3, PAL_SIGNAL, x, y, w, h);
    }
    pen_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
}

static void draw_full_dynamic(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    if (f == 0) {
        pen_mem_cell(g, x + 2, y + 1, 14, "runtime", "n = ler()", "n = 5", PAL_AMBER, true, x, y, w, h);
        pen_arrow_h(g, x + 17, x + 23, y + 3, PAL_SIGNAL, x, y, w, h);
        pen_box(g, x + 25, y + 1, 30, 4, "malloc(n * sizeof(int))", PAL_SIGNAL, x, y, w, h);
        pen_print(g, x + 27, y + 2, "[ 0 ][ 1 ][ 2 ][ 3 ][ 4 ]", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 27, y + 3, "5 * 4 = 20 bytes (0x8000)", diagram_ink(PAL_AMBER), x, y, w, h);
    } else if (f == 1) {
        pen_box(g, x + 2, y + 1, 26, 4, "malloc(4 * sizeof(int))", PAL_AMBER, x, y, w, h);
        pen_print(g, x + 4, y + 2, "[ ? ][ ? ][ ? ][ ? ]", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, x + 4, y + 3, lang == LANG_EN ? "must write first!" : "inicialize antes!", diagram_ink(PAL_DIM), x, y, w, h);

        pen_box(g, x + 30, y + 1, 28, 4, "calloc(4, sizeof(int))", PAL_SIGNAL, x, y, w, h);
        pen_print(g, x + 32, y + 2, "[ 0 ][ 0 ][ 0 ][ 0 ]", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 32, y + 3, lang == LANG_EN ? "zeroed & ready!" : "zerado p/ contadores!", diagram_ink(PAL_SIGNAL), x, y, w, h);
    } else {
        pen_box(g, x + 2, y + 1, 26, 4, "free(p);  [OK]", PAL_SIGNAL, x, y, w, h);
        pen_print(g, x + 4, y + 2, lang == LANG_EN ? "[ .. freed .. ]" : "[ .. livre .. ]", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 4, y + 3, lang == LANG_EN ? "0 leaked bytes!" : "0 bytes vazados!", diagram_ink(PAL_PHOSPHOR), x, y, w, h);

        pen_box(g, x + 30, y + 1, 28, 4, lang == LANG_EN ? "no free(p)  [✗ LEAK]" : "sem free(p)  [✗ VAZOU]", PAL_FAULT, x, y, w, h);
        pen_print(g, x + 32, y + 2, lang == LANG_EN ? "[ stuck at 0x8000 ]" : "[ preso em 0x8000 ]", diagram_ink(PAL_FAULT), x, y, w, h);
        pen_print(g, x + 32, y + 3, lang == LANG_EN ? "RatVM flags leak!" : "RatVM acusa vazamento!", diagram_ink(PAL_AMBER), x, y, w, h);
    }
    pen_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
}

static void draw_full_bfs(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    /* 4x5 maze showing expanding BFS wavefront (0 -> 1 -> 2 -> 3 -> ♦) */
    static const char *const maze[3][4] = {
        {"0 . # . .", ". . # . .", ". . . . .", ". # . . ♦"},
        {"0 1 # . .", "1 . # . .", ". . . . .", ". # . . ♦"},
        {"0 1 # 5 6", "1 2 # 4 5", "2 3 4 5 6", "3 # 5 6 ♦"},
    };
    pen_box(g, x + 2, y, 15, 6, "dist[y][x]", PAL_PHOSPHOR, x, y, w, h);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 9; c++) {
            char ch = maze[f][r][c];
            if (ch == '\0') break;
            if ((unsigned char)ch == 0xE2) { /* UTF-8 ♦ */
                pen_print(g, x + 4 + c, y + 1 + r, "\xe2\x99\xa6", diagram_ink(PAL_AMBER), x, y, w, h);
                break;
            }
            PaletteIndex col = (ch == '#') ? PAL_FAULT
                             : (ch == '0' + f || (f == 2 && ch == '7')) ? PAL_SIGNAL
                             : (ch >= '0' && ch <= '9') ? PAL_AMBER
                                                        : PAL_DIM;
            pen_put(g, x + 4 + c, y + 1 + r, (uint32_t)(unsigned char)ch, diagram_ink(col), x, y, w, h);
        }
    }
    pen_arrow_h(g, x + 18, x + 22, y + 2, PAL_SIGNAL, x, y, w, h);
    pen_box(g, x + 24, y, 35, 5, lang == LANG_EN ? "FIFO Queue (qx, qy)" : "Fila FIFO (qx, qy)", PAL_AMBER, x, y, w, h);
    if (f == 0) {
        pen_print(g, x + 26, y + 1, "[(0,0)]  ini=0  fim=1", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 26, y + 2, lang == LANG_EN ? "Start placed in queue" : "Origem entra na fila", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
    } else if (f == 1) {
        pen_print(g, x + 26, y + 1, "[(0,1),(1,0)]  d=1", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 26, y + 2, lang == LANG_EN ? "Pop (0,0) -> push 2 open cells" : "Tira (0,0) -> entram 2 livres", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
    } else {
        pen_print(g, x + 26, y + 1, lang == LANG_EN ? "Reached ♦ in 7 steps!" : "Chegou em ♦ em 7 passos!", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 26, y + 2, lang == LANG_EN ? "BFS guarantees shortest path!" : "BFS garante o MENOR caminho!", diagram_ink(PAL_AMBER), x, y, w, h);
    }
    pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
}

static void draw_full_ratvm_vs_gcc(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    pen_box(g, x + 2, y, 34, 6, lang == LANG_EN ? "RatVM (in RatOS)" : "RatVM (no RatOS)", PAL_SIGNAL, x, y, w, h);
    pen_box(g, x + 38, y, 34, 6, lang == LANG_EN ? "GCC / Clang (native C)" : "GCC / Clang (C real)", PAL_AMBER, x, y, w, h);
    if (f == 0) {
        pen_print(g, x + 4, y + 1, lang == LANG_EN ? "• C17 subset interpreter" : "• Interpretador C17 didático", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 4, y + 2, lang == LANG_EN ? "• Catches out-of-bounds/leaks" : "• Barra acesso inválido/leak", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 4, y + 3, lang == LANG_EN ? "• Deterministic + F7 trace" : "• Determinístico + F7 passos", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 4, y + 4, lang == LANG_EN ? "• No OS calls" : "• Sem syscalls nem SO", diagram_ink(PAL_DIM), x, y, w, h);

        pen_print(g, x + 40, y + 1, lang == LANG_EN ? "• Native CPU machine binary" : "• Compila p/ binário nativo", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 40, y + 2, lang == LANG_EN ? "• Full C17 + OS libraries" : "• C17 completo + libs do SO", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, x + 40, y + 3, lang == LANG_EN ? "• Out-of-bounds = silent UB!" : "• Fora do vetor = UB/crash!", diagram_ink(PAL_FAULT), x, y, w, h);
        pen_print(g, x + 40, y + 4, lang == LANG_EN ? "• Use -Wall -fsanitize=..." : "• Use -Wall -fsanitize=...", diagram_ink(PAL_DIM), x, y, w, h);
    } else {
        pen_print(g, x + 4, y + 1, lang == LANG_EN ? "What transfers 100% to C:" : "O que vale 100% no C real:", diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 4, y + 2, lang == LANG_EN ? "types · arrays · pointers" : "tipos · vetores · ponteiros", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 4, y + 3, "struct · malloc/free · BFS", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 4, y + 4, lang == LANG_EN ? "See docs/C17.md for limits!" : "Veja docs/C17.md p/ limites!", diagram_ink(PAL_AMBER), x, y, w, h);

        pen_print(g, x + 40, y + 1, lang == LANG_EN ? "RatOS-only helpers:" : "Só do RatOS (hospedeiro):", diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, x + 40, y + 2, "ler() · move() · look()", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 40, y + 3, lang == LANG_EN ? "In real C: scanf / args" : "No C real: scanf / arquivos", diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 40, y + 4, lang == LANG_EN ? "Honesty > magic illusions!" : "Transparência > ilusão!", diagram_ink(PAL_SIGNAL), x, y, w, h);
    }
    pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
}

static void draw_full_tradeoffs(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    if (f == 0) {
        pen_box(g, x + 22, y,     20, 3, lang == LANG_EN ? "CLARITY" : "CLAREZA", PAL_SIGNAL, x, y, w, h);
        pen_box(g, x + 3,  y + 3, 22, 3, lang == LANG_EN ? "STEPS (SPEED)" : "PASSOS (CPU)", PAL_AMBER, x, y, w, h);
        pen_box(g, x + 39, y + 3, 24, 3, lang == LANG_EN ? "MEMORY (RAM)" : "MEMÓRIA (RAM)", PAL_NOTE, x, y, w, h);
        pen_wire_elbow(g, x + 21, y + 1, x + 14, y + 2, PAL_DIM, x, y, w, h);
        pen_wire_elbow(g, x + 42, y + 1, x + 50, y + 2, PAL_DIM, x, y, w, h);
        pen_arrow_h(g, x + 26, x + 38, y + 4, PAL_DIM, x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    } else {
        pen_print(g, x + 2, y + 1,
                      lang == LANG_EN ? "Loop vs Recursion   : loop saves stack; recursion reads cleanly"
                                      : "Laço vs Recursão    : laço economiza pilha; recursão é direta",
                      diagram_ink(PAL_PHOSPHOR), x, y, w, h);
        pen_print(g, x + 2, y + 2,
                      lang == LANG_EN ? "Array vs malloc     : array is fast/fixed; heap scales to n"
                                      : "Vetor vs malloc     : vetor é simples/fixo; heap adapta a n",
                      diagram_ink(PAL_SIGNAL), x, y, w, h);
        pen_print(g, x + 2, y + 3,
                      lang == LANG_EN ? "Greedy vs Full BFS  : greedy uses few steps; BFS finds shortest"
                                      : "Guloso vs BFS       : guloso gasta pouco; BFS acha rota ótima",
                      diagram_ink(PAL_AMBER), x, y, w, h);
        pen_print(g, x + 2, y + 4,
                      lang == LANG_EN ? "Arena Playstyles    : Force · Eco · Monument · Knowledge · Map"
                                      : "Estilos na Arena    : Força · Eco · Monumento · Saber · Mapa",
                      diagram_ink(PAL_NOTE), x, y, w, h);
        pen_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    }
}

void diagram_draw_full(Grid *g, int x, int y, int w, int h,
                       DiagramId id, int frame, Lang lang)
{
    if (g == NULL || id < 0 || id >= DIAG_COUNT || w < 40 || h < 8) return;
    int fc = diagram_frame_count(id);
    int f = ((frame % fc) + fc) % fc;

    pen_box(g, x, y, w, h, diagram_title(id, lang), PAL_NOTE, x, y, w, h);

    /* Frame dots in top-right border */
    int dx = x + w - fc * 2 - 2;
    for (int i = 0; i < fc; i++) {
        pen_put(g, dx + i * 2, y, i == f ? 0x25CF /* ● */ : 0x25CB /* ○ */,
                    diagram_ink(i == f ? PAL_SIGNAL : PAL_DIM), x, y, w, h);
    }

    int ix = x + 1, iy = y + 1, iw = w - 2, ih = h - 3;
    const Board board = {ix, iy, iw, ih, f, lang};
    switch (id) {
    case DIAG_TYPES:        draw_full_types(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_ARRAYS:       draw_full_arrays(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_MATRIX:       draw_full_matrix(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_POINTERS:     draw_full_pointers(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_MEMORY_MAP:   draw_full_memory_map(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_DYNAMIC:      draw_full_dynamic(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_BFS:          draw_full_bfs(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_RATVM_VS_GCC: draw_full_ratvm_vs_gcc(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_TRADEOFFS:    draw_full_tradeoffs(g, ix, iy, iw, ih, f, lang); break;
    case DIAG_FUNCTIONS:    draw_full_functions(g, &board); break;
    case DIAG_PATTERNS:     draw_full_patterns(g, &board); break;
    case DIAG_THREADS:      draw_full_threads(g, &board); break;
    case DIAG_BITS:         draw_full_bits(g, &board); break;
    case DIAG_CALLBACKS:    draw_full_callbacks(g, &board); break;
    case DIAG_DATA:         draw_full_data(g, &board); break;
    case DIAG_PASSING:      draw_full_passing(g, &board); break;
    case DIAG_TEXTS:        draw_full_texts(g, &board); break;
    default: break;
    }

    /* Caption strip along bottom inside frame */
    pen_print(g, x + 2, y + h - 2, diagram_caption(id, f, lang),
                  diagram_ink(PAL_SIGNAL), x + 1, y + 1, w - 2, h - 2);
}
