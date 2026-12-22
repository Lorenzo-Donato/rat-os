#include "core/diagram.h"

#include <stdio.h>
#include <string.h>

#include "term/utf8.h"

/* --- Low-level Rat Whiteboard drawing primitives ------------------------------ */

static Style ink(PaletteIndex fg)
{
    return style_of(fg, PAL_BG, ATTR_NONE);
}

static Style badge(PaletteIndex fg, PaletteIndex bg)
{
    return style_of(fg, bg, ATTR_NONE);
}

static void put_clipped(Grid *g, int x, int y, uint32_t cp, Style st,
                        int bx, int by, int bw, int bh)
{
    if (x >= bx && x < bx + bw && y >= by && y < by + bh) {
        grid_put(g, x, y, cp, st);
    }
}

static void print_clipped(Grid *g, int x, int y, const char *s, Style st,
                          int bx, int by, int bw, int bh)
{
    if (y < by || y >= by + bh || x >= bx + bw || s == NULL) return;
    int avail = (bx + bw) - x;
    if (avail > 0) {
        grid_print_n(g, x, y, s, avail, st);
    }
}

/* Draws a crisp box-drawing rectangle with optional centered/left title. */
static void draw_box(Grid *g, int x, int y, int w, int h, const char *title,
                     PaletteIndex border, int bx, int by, int bw, int bh)
{
    if (w < 2 || h < 2) return;
    Style st = ink(border);
    put_clipped(g, x, y, 0x250C /* ┌ */, st, bx, by, bw, bh);
    put_clipped(g, x + w - 1, y, 0x2510 /* ┐ */, st, bx, by, bw, bh);
    put_clipped(g, x, y + h - 1, 0x2514 /* └ */, st, bx, by, bw, bh);
    put_clipped(g, x + w - 1, y + h - 1, 0x2518 /* ┘ */, st, bx, by, bw, bh);
    for (int col = x + 1; col < x + w - 1; col++) {
        put_clipped(g, col, y, 0x2500 /* ─ */, st, bx, by, bw, bh);
        put_clipped(g, col, y + h - 1, 0x2500, st, bx, by, bw, bh);
    }
    for (int row = y + 1; row < y + h - 1; row++) {
        put_clipped(g, x, row, 0x2502 /* │ */, st, bx, by, bw, bh);
        put_clipped(g, x + w - 1, row, 0x2502, st, bx, by, bw, bh);
    }
    if (title != NULL && title[0] != 0 && w > 4) {
        char buf[64];
        snprintf(buf, sizeof buf, " %s ", title);
        int clip_x = x > bx ? x : bx;
        int clip_r = (x + w - 1) < (bx + bw) ? (x + w - 1) : (bx + bw);
        if (clip_r > clip_x) {
            print_clipped(g, x + 2, y, buf, ink(border), clip_x, by, clip_r - clip_x, bh);
        }
    }
}

/* Draws one labeled memory cell: hex addr on top, [ val ] box, var name below. */
static void draw_mem_cell(Grid *g, int x, int y, int w, const char *addr,
                          const char *val, const char *label,
                          PaletteIndex col, bool active,
                          int bx, int by, int bw, int bh)
{
    if (addr != NULL && addr[0] != 0) {
        print_clipped(g, x, y, addr, ink(PAL_DIM), bx, by, bw, bh);
    }
    draw_box(g, x, y + 1, w, 3, NULL, active ? PAL_SIGNAL : col, bx, by, bw, bh);
    if (val != NULL) {
        Style vst = active ? badge(PAL_BG, PAL_SIGNAL) : ink(col);
        for (int c = x + 1; c < x + w - 1; c++) {
            put_clipped(g, c, y + 2, ' ', vst, bx, by, bw, bh);
        }
        int vlen = (int)utf8_length(val);
        int vx = x + 1 + ((w - 2 - vlen) > 0 ? (w - 2 - vlen) / 2 : 0);
        print_clipped(g, vx, y + 2, val, vst, bx, by, bw, bh);
    }
    if (label != NULL && label[0] != 0) {
        print_clipped(g, x, y + 4, label, ink(active ? PAL_SIGNAL : PAL_PHOSPHOR), bx, by, bw, bh);
    }
}

/* Draws a horizontal arrow from x1 to x2 at row y. */
static void draw_arrow_h(Grid *g, int x1, int x2, int y, PaletteIndex col,
                         int bx, int by, int bw, int bh)
{
    Style st = ink(col);
    if (x2 >= x1) {
        for (int c = x1; c < x2; c++) {
            put_clipped(g, c, y, 0x2500 /* ─ */, st, bx, by, bw, bh);
        }
        put_clipped(g, x2, y, 0x25B8 /* ▸ */, st, bx, by, bw, bh);
    } else {
        for (int c = x2 + 1; c <= x1; c++) {
            put_clipped(g, c, y, 0x2500 /* ─ */, st, bx, by, bw, bh);
        }
        put_clipped(g, x2, y, 0x25C2 /* ◂ */, st, bx, by, bw, bh);
    }
}

/* Draws a right-angle wire (x1,y1) -> (x1,y2) -> (x2,y2) ending with arrow. */
static void draw_wire_elbow(Grid *g, int x1, int y1, int x2, int y2, PaletteIndex col,
                            int bx, int by, int bw, int bh)
{
    Style st = ink(col);
    int dy = y2 >= y1 ? 1 : -1;
    for (int r = y1; r != y2; r += dy) {
        put_clipped(g, x1, r, 0x2502 /* │ */, st, bx, by, bw, bh);
    }
    uint32_t corner = (dy > 0) ? (x2 >= x1 ? 0x2514u /* └ */ : 0x2518u /* ┘ */)
                               : (x2 >= x1 ? 0x250Cu /* ┌ */ : 0x2510u /* ┐ */);
    put_clipped(g, x1, y2, corner, st, bx, by, bw, bh);
    if (x2 > x1) {
        draw_arrow_h(g, x1 + 1, x2, y2, col, bx, by, bw, bh);
    } else if (x2 < x1) {
        draw_arrow_h(g, x1 - 1, x2, y2, col, bx, by, bw, bh);
    }
}

/* Draws a proportional byte strip: e.g. [B|B|B|B] for 4 bytes. */
static void draw_byte_strip(Grid *g, int x, int y, int bytes, const char *label,
                            PaletteIndex col, bool active,
                            int bx, int by, int bw, int bh)
{
    Style st = ink(active ? PAL_SIGNAL : col);
    print_clipped(g, x, y, label, ink(active ? PAL_SIGNAL : PAL_PHOSPHOR), bx, by, bw, bh);
    int cx = x + 15;
    put_clipped(g, cx++, y, '[', st, bx, by, bw, bh);
    for (int b = 0; b < bytes; b++) {
        put_clipped(g, cx++, y, active ? 0x2588 /* █ */ : 0x2593 /* ▓ */, st, bx, by, bw, bh);
        if (b + 1 < bytes) {
            put_clipped(g, cx++, y, '|', ink(PAL_DIM), bx, by, bw, bh);
        }
    }
    put_clipped(g, cx++, y, ']', st, bx, by, bw, bh);
    char info[24];
    snprintf(info, sizeof info, " %d B", bytes);
    print_clipped(g, cx, y, info, ink(PAL_AMBER), bx, by, bw, bh);
}

/* Draws an animated little helper rat holding chalk at the whiteboard! */
static void draw_rat_artist(Grid *g, int x, int y, int frame,
                            int bx, int by, int bw, int bh)
{
    const char *eyes = (frame % 3 == 1) ? "(^o^)" : "(o.o)";
    const char *arm  = (frame % 2 == 0) ? ">v<~/" : ">v<~-";
    print_clipped(g, x, y,     "(\\_/)", ink(PAL_PHOSPHOR), bx, by, bw, bh);
    print_clipped(g, x, y + 1, eyes,     ink(PAL_SIGNAL),   bx, by, bw, bh);
    print_clipped(g, x, y + 2, arm,      ink(PAL_AMBER),    bx, by, bw, bh);
}

/* --- Diagram metadata --------------------------------------------------------- */

typedef struct {
    int frames;
    const char *title[LANG_COUNT];
    const char *captions[3][LANG_COUNT];
} DiagramMeta;

static const DiagramMeta metas[DIAG_COUNT] = {
    [DIAG_TYPES] = {
        .frames = 3,
        .title = {"Lousa: Tipos Primitivos & Bytes", "Whiteboard: Primitive Types & Bytes"},
        .captions = {
            {"1/3 Tamanhos na RatVM: char=1B, short=2B, int=4B, double=8B (sizeof diz o real!)",
             "1/3 RatVM sizes: char=1B, short=2B, int=4B, double=8B (sizeof reports exact size!)"},
            {"2/3 Divisão inteira (7/2=3) descarta o resto; (double)7/2 preserva 3.5!",
             "2/3 Integer division (7/2=3) drops remainder; (double)7/2 keeps 3.5!"},
            {"3/3 Todo char é um número ASCII ('A'=65, 'a'=97); unsigned só guarda >= 0.",
             "3/3 Every char is an ASCII number ('A'=65, 'a'=97); unsigned stores only >= 0."},
        },
    },
    [DIAG_ARRAYS] = {
        .frames = 3,
        .title = {"Lousa: Vetores 1D Contíguos na Memória", "Whiteboard: 1D Contiguous Arrays"},
        .captions = {
            {"1/3 int v[4] ocupa 4 casas vizinhas (+4 bytes cada): 0x1000, 0x1004, 0x1008, 0x100C.",
             "1/3 int v[4] sits in 4 neighbor slots (+4 bytes each): 0x1000..0x100C."},
            {"2/3 Índice começa no 0! v[2] salta 2x4 bytes a partir de v: exatamente *(v + 2).",
             "2/3 Indexing starts at 0! v[2] jumps 2x4 bytes from v: identical to *(v + 2)."},
            {"3/3 v[4] cai FORA do vetor! A RatVM barra na hora (no GCC vira bug silencioso!).",
             "3/3 v[4] steps OUT OF BOUNDS! RatVM halts immediately (GCC causes silent UB!)."},
        },
    },
    [DIAG_MATRIX] = {
        .frames = 3,
        .title = {"Lousa: Matrizes 2D & Vizinhos (DX/DY)", "Whiteboard: 2D Matrices & Neighbors"},
        .captions = {
            {"1/3 Matriz m[y][x]: 1º índice = LINHA (y, para baixo), 2º = COLUNA (x, direita).",
             "1/3 Matrix m[y][x]: 1st index = ROW (y, downward), 2nd = COLUMN (x, right)."},
            {"2/3 Na RAM (e no heap!), a grade vira uma fila reta: índice = y * largura + x.",
             "2/3 In RAM (and on the heap!), a 2D grid flattens row-by-row: index = y * width + x."},
            {"3/3 Vizinhos ortogonais com DX/DY: N(y-1,x) L(y,x+1) S(y+1,x) O(y,x-1) — base da BFS!",
             "3/3 4-way neighbors via DX/DY: N(y-1,x) E(y,x+1) S(y+1,x) W(y,x-1) — BFS foundation!"},
        },
    },
    [DIAG_POINTERS] = {
        .frames = 3,
        .title = {"Lousa: Ponteiros (& Endereço · * Conteúdo)", "Whiteboard: Pointers (& Addr · * Value)"},
        .captions = {
            {"1/3 int x = 10 cria uma caixa no endereço 0x1000 guardando o número 10.",
             "1/3 int x = 10 creates a box at address 0x1000 holding the number 10."},
            {"2/3 int *p = &x guarda o ENDEREÇO 0x1000 — agora p aponta direto para x!",
             "2/3 int *p = &x stores ADDRESS 0x1000 — now p points straight at x!"},
            {"3/3 *p = 25 segue a seta e altera x lá em 0x1000! É assim que troca(&a,&b) funciona.",
             "3/3 *p = 25 follows the arrow and updates x at 0x1000! That is how swap(&a,&b) works."},
        },
    },
    [DIAG_MEMORY_MAP] = {
        .frames = 3,
        .title = {"Lousa: Mapa da Memória (Pilha vs Heap)", "Whiteboard: Memory Map (Stack vs Heap)"},
        .captions = {
            {"1/3 4 zonas reais: 0x1000 Pilha (locais), 0x6000 Globais, 0x8000 Heap, 0x10000 Textos.",
             "1/3 4 real zones: 0x1000 Stack (locals), 0x6000 Globals, 0x8000 Heap, 0x10000 Strings."},
            {"2/3 Variáveis locais morrem no return; malloc() cria um bloco vivo no Heap (0x8000).",
             "2/3 Local variables vanish on return; malloc() carves a live block on the Heap (0x8000)."},
            {"3/3 O ponteiro retornado acha o bloco após o return — até você liberar com free(p)!",
             "3/3 The returned pointer still reaches the block after return — until free(p)!"},
        },
    },
    [DIAG_DYNAMIC] = {
        .frames = 3,
        .title = {"Lousa: malloc vs calloc vs free", "Whiteboard: malloc vs calloc vs free"},
        .captions = {
            {"1/3 Quando n só chega rodando (ler()), malloc(n * sizeof(int)) pede o tamanho exato!",
             "1/3 When n arrives at runtime (ler()), malloc(n * sizeof(int)) sizes exact memory!"},
            {"2/3 malloc deixa lixo (?) até você gravar; calloc(n, sizeof(int)) já entrega tudo 0!",
             "2/3 malloc leaves raw cells (?) until written; calloc(n, sizeof(int)) zeroes all bytes!"},
            {"3/3 Todo malloc/calloc exige free(p) ao terminar — esquecer gera vazamento (leak)!",
             "3/3 Every malloc/calloc needs free(p) when done — forgetting causes a memory leak!"},
        },
    },
    [DIAG_BFS] = {
        .frames = 3,
        .title = {"Lousa: BFS (Ondas + Fila FIFO + Visitados)", "Whiteboard: BFS (Ripples + FIFO Queue)"},
        .captions = {
            {"1/3 Início (0,0): coloque na fila qx/qy e marque dist[0][0] = 0.",
             "1/3 Start (0,0): enqueue into qx/qy and mark dist[0][0] = 0."},
            {"2/3 Retire da frente da fila, visite vizinhos livres (dist=1) e pule paredes (#).",
             "2/3 Pop from queue front, visit open neighbors (dist=1) and skip walls (#)."},
            {"3/3 Ondas 1 -> 2 -> 3 expandem por camadas: 1ª vez que tocar ♦ = MENOR caminho!",
             "3/3 Waves 1 -> 2 -> 3 expand layer by layer: 1st touch of ♦ = SHORTEST path!"},
        },
    },
    [DIAG_RATVM_VS_GCC] = {
        .frames = 2,
        .title = {"Honestidade: RatVM vs Compilador C (GCC/Clang)", "Honesty: RatVM vs Native C (GCC/Clang)"},
        .captions = {
            {"1/2 RatVM é um interpretador didático de C17: seguro, determinístico e com F7 passo a passo.",
             "1/2 RatVM is a teaching C17 interpreter: safe, deterministic, with F7 step debugging."},
            {"2/2 Não é 1:1 com GCC (sem goto/SO/threads, limites fixos), mas seu C transfere direto!",
             "2/2 Not 1:1 with GCC (no goto/OS/threads, strict bounds), yet your C transfers directly!"},
        },
    },
    [DIAG_TRADEOFFS] = {
        .frames = 2,
        .title = {"Trade-offs: Não Existe Uma Única Resposta!", "Trade-offs: No Single 'Right' Answer!"},
        .captions = {
            {"1/2 Toda solução equilibra 3 forças: Clareza <-> Passos (CPU) <-> Memória (Pilha/Heap).",
             "1/2 Every solution balances 3 forces: Clarity <-> Steps (CPU) <-> Memory (Stack/Heap)."},
            {"2/2 Laço vs recursão, guloso vs BFS, Eco vs Força: escolha o trade-off pro seu objetivo!",
             "2/2 Loop vs recursion, greedy vs BFS, Eco vs Force: pick the trade-off for your goal!"},
        },
    },
};

int diagram_frame_count(DiagramId id)
{
    if (id < 0 || id >= DIAG_COUNT) return 0;
    return metas[id].frames;
}

const char *diagram_title(DiagramId id, Lang lang)
{
    if (id < 0 || id >= DIAG_COUNT) return "";
    return metas[id].title[lang];
}

const char *diagram_caption(DiagramId id, int frame, Lang lang)
{
    if (id < 0 || id >= DIAG_COUNT) return "";
    int f = frame % metas[id].frames;
    if (f < 0) f += metas[id].frames;
    return metas[id].captions[f][lang];
}

DiagramId diagram_for_mission(const char *id)
{
    if (id == NULL) return DIAG_NONE;
    if (strcmp(id, "tipos") == 0 || strcmp(id, "acordar") == 0 || strcmp(id, "racao") == 0)
        return DIAG_TYPES;
    if (strcmp(id, "soma_v") == 0 || strcmp(id, "inverter") == 0 || strcmp(id, "buscar") == 0 ||
        strcmp(id, "ordenar") == 0 || strcmp(id, "ponteiro_v") == 0 || strcmp(id, "apelido") == 0)
        return DIAG_ARRAYS;
    if (strcmp(id, "grade") == 0 || strcmp(id, "mapa_din") == 0)
        return DIAG_MATRIX;
    if (strcmp(id, "endereco") == 0 || strcmp(id, "troca") == 0 || strcmp(id, "extremos") == 0 ||
        strcmp(id, "ficha") == 0)
        return DIAG_POINTERS;
    if (strcmp(id, "duplica") == 0 || strcmp(id, "zerado") == 0 || strcmp(id, "filtro") == 0 ||
        strcmp(id, "lista") == 0 || strcmp(id, "intercala") == 0)
        return DIAG_DYNAMIC;
    if (strcmp(id, "pilha") == 0 || strcmp(id, "arvore") == 0)
        return DIAG_MEMORY_MAP;
    if (strcmp(id, "fila") == 0 || strcmp(id, "labirinto") == 0 || strcmp(id, "rede") == 0 ||
        strcmp(id, "pesos") == 0 || strcmp(id, "estrela") == 0)
        return DIAG_BFS;
    if (strcmp(id, "mdc") == 0 || strcmp(id, "degraus") == 0 || strcmp(id, "bolha") == 0 ||
        strcmp(id, "encaixe") == 0 || strcmp(id, "salto") == 0 || strcmp(id, "pivo") == 0 ||
        strcmp(id, "gavetas") == 0)
        return DIAG_TRADEOFFS;
    return DIAG_NONE;
}

/* --- Full Whiteboard Renderers (used in R-07's Academy) ----------------------- */

static void draw_full_types(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    if (f == 0) {
        draw_byte_strip(g, x + 2, y,     1, "char   c = 'R'", PAL_AMBER, true, x, y, w, h);
        draw_byte_strip(g, x + 2, y + 1, 2, "short  s = 42 ", PAL_NOTE, false, x, y, w, h);
        draw_byte_strip(g, x + 2, y + 2, 4, "int    n = 99 ", PAL_SIGNAL, true, x, y, w, h);
        draw_byte_strip(g, x + 2, y + 3, 8, "double d = 3.5", PAL_PHOSPHOR, false, x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
        print_clipped(g, x + 2, y + 5,
                      lang == LANG_EN ? "Each type chooses box size & rules! sizeof(int) == 4"
                                      : "Cada tipo escolhe o tamanho da caixa! sizeof(int) == 4",
                      ink(PAL_DIM), x, y, w, h);
    } else if (f == 1) {
        draw_mem_cell(g, x + 2, y + 1, 16, "int / int", "7 / 2 = 3",
                      lang == LANG_EN ? "drops .5!" : "perde .5!", PAL_AMBER, false, x, y, w, h);
        draw_arrow_h(g, x + 19, x + 25, y + 3, PAL_SIGNAL, x, y, w, h);
        draw_mem_cell(g, x + 27, y + 1, 22, "(double)a / b", "7.0 / 2 = 3.5",
                      lang == LANG_EN ? "keeps decimal!" : "mantém decimal!", PAL_SIGNAL, true, x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    } else {
        draw_mem_cell(g, x + 2, y + 1, 14, "char (1 B)", "'A' == 65", "ASCII", PAL_AMBER, true, x, y, w, h);
        draw_mem_cell(g, x + 19, y + 1, 18, "signed int", "-2B .. +2B",
                      lang == LANG_EN ? "has sign" : "com sinal", PAL_PHOSPHOR, false, x, y, w, h);
        draw_mem_cell(g, x + 40, y + 1, 18, "unsigned int", "0 .. +4B",
                      lang == LANG_EN ? "never < 0" : "sempre >= 0", PAL_SIGNAL, true, x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    }
}

static void draw_full_arrays(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    static const char *const addrs[4] = {"0x1000", "0x1004", "0x1008", "0x100C"};
    static const char *const vals[4]  = {"10", "20", "30", "40"};
    static const char *const lbls[4]  = {"v[0]", "v[1]", "v[2]", "v[3]"};
    for (int i = 0; i < 4; i++) {
        bool act = (f == 1 && i == 2) || (f == 0 && i == 0);
        draw_mem_cell(g, x + 2 + i * 11, y, 10, addrs[i], vals[i], lbls[i],
                      PAL_PHOSPHOR, act, x, y, w, h);
    }
    if (f == 0) {
        print_clipped(g, x + 48, y + 2, "+4 B / int", ink(PAL_AMBER), x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    } else if (f == 1) {
        print_clipped(g, x + 24, y + 5, "▸ v[2] == *(v + 2) == 30", ink(PAL_SIGNAL), x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    } else {
        draw_mem_cell(g, x + 46, y, 11, "0x1010", "✗ OUT", "v[4]!", PAL_FAULT, false, x, y, w, h);
        print_clipped(g, x + 2, y + 5,
                      lang == LANG_EN ? "✗ v[4] is past the end (valid: 0..3). RatVM stops safely!"
                                      : "✗ v[4] passou do fim (válido: 0..3). A RatVM para seguro!",
                      ink(PAL_FAULT), x, y, w, h);
    }
}

static void draw_full_matrix(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    /* Left: 3x3 matrix m[y][x] */
    print_clipped(g, x + 2, y + 1, "  x=0 x=1 x=2", ink(PAL_DIM), x, y, w, h);
    static const int mat[3][3] = {{4, 1, 7}, {2, 9, 3}, {6, 5, 8}};
    for (int r = 0; r < 3; r++) {
        char pre[8];
        snprintf(pre, sizeof pre, "y=%d ", r);
        print_clipped(g, x + 1, y + 2 + r, pre, ink(PAL_DIM), x, y, w, h);
        for (int c = 0; c < 3; c++) {
            bool center = (r == 1 && c == 1);
            bool neigh = (f == 2) && ((r == 0 && c == 1) || (r == 2 && c == 1) || (r == 1 && c == 0) || (r == 1 && c == 2));
            bool row1 = (f == 1 && r == 1);
            char cell[8];
            snprintf(cell, sizeof cell, "[%d]", mat[r][c]);
            Style st = center ? badge(PAL_BG, PAL_SIGNAL)
                     : neigh  ? ink(PAL_AMBER)
                     : row1   ? ink(PAL_SIGNAL)
                              : ink(PAL_PHOSPHOR);
            print_clipped(g, x + 5 + c * 4, y + 2 + r, cell, st, x, y, w, h);
        }
    }
    if (f == 0) {
        draw_arrow_h(g, x + 19, x + 25, y + 3, PAL_SIGNAL, x, y, w, h);
        print_clipped(g, x + 27, y + 2, "m[1][1] = 9", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 27, y + 3, lang == LANG_EN ? "row y=1, col x=1" : "linha y=1, coluna x=1", ink(PAL_AMBER), x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
    } else if (f == 1) {
        draw_arrow_h(g, x + 19, x + 23, y + 3, PAL_AMBER, x, y, w, h);
        print_clipped(g, x + 25, y + 1, "RAM: y * W + x  (W=3)", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, x + 25, y + 2, "[4][1][7] [2][9][3] [6][5][8]", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 25, y + 3, " y=0       y=1 (3..5) y=2", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 25, y + 4, "m[1][1] -> idx = 1*3 + 1 = 4", ink(PAL_NOTE), x, y, w, h);
    } else {
        draw_arrow_h(g, x + 19, x + 24, y + 3, PAL_AMBER, x, y, w, h);
        print_clipped(g, x + 26, y + 1, "DX[4]={ 0, 1, 0,-1}", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 26, y + 2, "DY[4]={-1, 0, 1, 0}", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 26, y + 3,
                      lang == LANG_EN ? "4 neighbors of (1,1): (0,1)(1,2)(2,1)(1,0)"
                                      : "4 vizinhos de (1,1): (0,1)(1,2)(2,1)(1,0)",
                      ink(PAL_AMBER), x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
    }
}

static void draw_full_pointers(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    const char *xval = (f == 2) ? "25" : "10";
    draw_mem_cell(g, x + 3, y + 1, 14, "0x1000", xval, "int x", PAL_PHOSPHOR, f == 0 || f == 2, x, y, w, h);
    if (f >= 1) {
        draw_mem_cell(g, x + 28, y + 1, 14, "0x1004", "0x1000", "int *p = &x", PAL_AMBER, f == 1, x, y, w, h);
        draw_arrow_h(g, x + 27, x + 18, y + 3, f == 2 ? PAL_SIGNAL : PAL_AMBER, x, y, w, h);
    }
    if (f == 2) {
        print_clipped(g, x + 46, y + 2, "*p = 25;", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 46, y + 3,
                      lang == LANG_EN ? "x becomes 25!" : "x vira 25!", ink(PAL_AMBER), x, y, w, h);
    } else if (f == 0) {
        print_clipped(g, x + 22, y + 2,
                      lang == LANG_EN ? "x lives at address 0x1000" : "x mora no endereço 0x1000",
                      ink(PAL_AMBER), x, y, w, h);
    }
    draw_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
}

static void draw_full_memory_map(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    draw_box(g, x + 2, y + 1, 22, 5, lang == LANG_EN ? "0x1000 STACK" : "0x1000 PILHA",
             f == 1 ? PAL_SIGNAL : PAL_PHOSPHOR, x, y, w, h);
    if (f == 1) {
        print_clipped(g, x + 4, y + 2, "cria(): int *p", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 4, y + 3, "p = 0x8000", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, x + 4, y + 4, "main(): ...", ink(PAL_DIM), x, y, w, h);
    } else if (f == 2) {
        print_clipped(g, x + 4, y + 2, lang == LANG_EN ? "(cria() popped)" : "(cria() saiu!)", ink(PAL_DIM), x, y, w, h);
        print_clipped(g, x + 4, y + 3, "main(): r=0x8000", ink(PAL_SIGNAL), x, y, w, h);
    } else {
        print_clipped(g, x + 4, y + 2, lang == LANG_EN ? "local vars" : "variáveis locais", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 4, y + 3, lang == LANG_EN ? "auto-freed" : "some no return", ink(PAL_DIM), x, y, w, h);
    }

    draw_box(g, x + 31, y + 1, 29, 5, "0x8000 HEAP", f >= 1 ? PAL_AMBER : PAL_NOTE, x, y, w, h);
    if (f == 0) {
        print_clipped(g, x + 33, y + 2, "malloc / calloc", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, x + 33, y + 3, lang == LANG_EN ? "lives until free()" : "vive até free()", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 33, y + 4, "0x6000 Glob · 0x10000 Str", ink(PAL_DIM), x, y, w, h);
    } else if (f == 1) {
        print_clipped(g, x + 33, y + 2, "[ 10 | 20 | 30 ]", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 33, y + 3, "malloc(3*4) = 12B", ink(PAL_AMBER), x, y, w, h);
        draw_arrow_h(g, x + 24, x + 30, y + 3, PAL_AMBER, x, y, w, h);
    } else {
        print_clipped(g, x + 33, y + 2, "[ 10 | 20 | 30 ]", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 33, y + 3, lang == LANG_EN ? "alive! free(r) -> OK" : "vivo! free(r) -> OK", ink(PAL_SIGNAL), x, y, w, h);
        draw_arrow_h(g, x + 24, x + 30, y + 3, PAL_SIGNAL, x, y, w, h);
    }
    draw_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
}

static void draw_full_dynamic(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    if (f == 0) {
        draw_mem_cell(g, x + 2, y + 1, 14, "runtime", "n = ler()", "n = 5", PAL_AMBER, true, x, y, w, h);
        draw_arrow_h(g, x + 17, x + 23, y + 3, PAL_SIGNAL, x, y, w, h);
        draw_box(g, x + 25, y + 1, 30, 4, "malloc(n * sizeof(int))", PAL_SIGNAL, x, y, w, h);
        print_clipped(g, x + 27, y + 2, "[ 0 ][ 1 ][ 2 ][ 3 ][ 4 ]", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 27, y + 3, "5 * 4 = 20 bytes (0x8000)", ink(PAL_AMBER), x, y, w, h);
    } else if (f == 1) {
        draw_box(g, x + 2, y + 1, 26, 4, "malloc(4 * sizeof(int))", PAL_AMBER, x, y, w, h);
        print_clipped(g, x + 4, y + 2, "[ ? ][ ? ][ ? ][ ? ]", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, x + 4, y + 3, lang == LANG_EN ? "must write first!" : "inicialize antes!", ink(PAL_DIM), x, y, w, h);

        draw_box(g, x + 30, y + 1, 28, 4, "calloc(4, sizeof(int))", PAL_SIGNAL, x, y, w, h);
        print_clipped(g, x + 32, y + 2, "[ 0 ][ 0 ][ 0 ][ 0 ]", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 32, y + 3, lang == LANG_EN ? "zeroed & ready!" : "zerado p/ contadores!", ink(PAL_SIGNAL), x, y, w, h);
    } else {
        draw_box(g, x + 2, y + 1, 26, 4, "free(p);  [OK]", PAL_SIGNAL, x, y, w, h);
        print_clipped(g, x + 4, y + 2, lang == LANG_EN ? "[ .. freed .. ]" : "[ .. livre .. ]", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 4, y + 3, lang == LANG_EN ? "0 leaked bytes!" : "0 bytes vazados!", ink(PAL_PHOSPHOR), x, y, w, h);

        draw_box(g, x + 30, y + 1, 28, 4, lang == LANG_EN ? "no free(p)  [✗ LEAK]" : "sem free(p)  [✗ VAZOU]", PAL_FAULT, x, y, w, h);
        print_clipped(g, x + 32, y + 2, lang == LANG_EN ? "[ stuck at 0x8000 ]" : "[ preso em 0x8000 ]", ink(PAL_FAULT), x, y, w, h);
        print_clipped(g, x + 32, y + 3, lang == LANG_EN ? "RatVM flags leak!" : "RatVM acusa vazamento!", ink(PAL_AMBER), x, y, w, h);
    }
    draw_rat_artist(g, x + w - 9, y + 2, f, x, y, w, h);
}

static void draw_full_bfs(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    /* 4x5 maze showing expanding BFS wavefront (0 -> 1 -> 2 -> 3 -> ♦) */
    static const char *const maze[3][4] = {
        {"0 . # . .", ". . # . .", ". . . . .", ". # . . ♦"},
        {"0 1 # . .", "1 . # . .", ". . . . .", ". # . . ♦"},
        {"0 1 # 5 6", "1 2 # 4 5", "2 3 4 5 6", "3 # 5 6 ♦"},
    };
    draw_box(g, x + 2, y, 15, 6, "dist[y][x]", PAL_PHOSPHOR, x, y, w, h);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 9; c++) {
            char ch = maze[f][r][c];
            if (ch == '\0') break;
            if ((unsigned char)ch == 0xE2) { /* UTF-8 ♦ */
                print_clipped(g, x + 4 + c, y + 1 + r, "\xe2\x99\xa6", ink(PAL_AMBER), x, y, w, h);
                break;
            }
            PaletteIndex col = (ch == '#') ? PAL_FAULT
                             : (ch == '0' + f || (f == 2 && ch == '7')) ? PAL_SIGNAL
                             : (ch >= '0' && ch <= '9') ? PAL_AMBER
                                                        : PAL_DIM;
            put_clipped(g, x + 4 + c, y + 1 + r, (uint32_t)(unsigned char)ch, ink(col), x, y, w, h);
        }
    }
    draw_arrow_h(g, x + 18, x + 22, y + 2, PAL_SIGNAL, x, y, w, h);
    draw_box(g, x + 24, y, 35, 5, lang == LANG_EN ? "FIFO Queue (qx, qy)" : "Fila FIFO (qx, qy)", PAL_AMBER, x, y, w, h);
    if (f == 0) {
        print_clipped(g, x + 26, y + 1, "[(0,0)]  ini=0  fim=1", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 26, y + 2, lang == LANG_EN ? "Start placed in queue" : "Origem entra na fila", ink(PAL_PHOSPHOR), x, y, w, h);
    } else if (f == 1) {
        print_clipped(g, x + 26, y + 1, "[(0,1),(1,0)]  d=1", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 26, y + 2, lang == LANG_EN ? "Pop (0,0) -> push 2 open cells" : "Tira (0,0) -> entram 2 livres", ink(PAL_PHOSPHOR), x, y, w, h);
    } else {
        print_clipped(g, x + 26, y + 1, lang == LANG_EN ? "Reached ♦ in 7 steps!" : "Chegou em ♦ em 7 passos!", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 26, y + 2, lang == LANG_EN ? "BFS guarantees shortest path!" : "BFS garante o MENOR caminho!", ink(PAL_AMBER), x, y, w, h);
    }
    draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
}

static void draw_full_ratvm_vs_gcc(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    draw_box(g, x + 2, y, 34, 6, lang == LANG_EN ? "RatVM (in RatOS)" : "RatVM (no RatOS)", PAL_SIGNAL, x, y, w, h);
    draw_box(g, x + 38, y, 34, 6, lang == LANG_EN ? "GCC / Clang (native C)" : "GCC / Clang (C real)", PAL_AMBER, x, y, w, h);
    if (f == 0) {
        print_clipped(g, x + 4, y + 1, lang == LANG_EN ? "• C17 subset interpreter" : "• Interpretador C17 didático", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 4, y + 2, lang == LANG_EN ? "• Catches out-of-bounds/leaks" : "• Barra acesso inválido/leak", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 4, y + 3, lang == LANG_EN ? "• Deterministic + F7 trace" : "• Determinístico + F7 passos", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 4, y + 4, lang == LANG_EN ? "• No goto, OS calls, threads" : "• Sem goto, syscalls ou SO", ink(PAL_DIM), x, y, w, h);

        print_clipped(g, x + 40, y + 1, lang == LANG_EN ? "• Native CPU machine binary" : "• Compila p/ binário nativo", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 40, y + 2, lang == LANG_EN ? "• Full C17 + OS libraries" : "• C17 completo + libs do SO", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, x + 40, y + 3, lang == LANG_EN ? "• Out-of-bounds = silent UB!" : "• Fora do vetor = UB/crash!", ink(PAL_FAULT), x, y, w, h);
        print_clipped(g, x + 40, y + 4, lang == LANG_EN ? "• Use -Wall -fsanitize=..." : "• Use -Wall -fsanitize=...", ink(PAL_DIM), x, y, w, h);
    } else {
        print_clipped(g, x + 4, y + 1, lang == LANG_EN ? "What transfers 100% to C:" : "O que vale 100% no C real:", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 4, y + 2, lang == LANG_EN ? "types · arrays · pointers" : "tipos · vetores · ponteiros", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 4, y + 3, "struct · malloc/free · BFS", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 4, y + 4, lang == LANG_EN ? "See docs/C17.md for limits!" : "Veja docs/C17.md p/ limites!", ink(PAL_AMBER), x, y, w, h);

        print_clipped(g, x + 40, y + 1, lang == LANG_EN ? "RatOS-only helpers:" : "Só do RatOS (hospedeiro):", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, x + 40, y + 2, "ler() · move() · look()", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 40, y + 3, lang == LANG_EN ? "In real C: scanf / args" : "No C real: scanf / arquivos", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 40, y + 4, lang == LANG_EN ? "Honesty > magic illusions!" : "Transparência > ilusão!", ink(PAL_SIGNAL), x, y, w, h);
    }
    draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
}

static void draw_full_tradeoffs(Grid *g, int x, int y, int w, int h, int f, Lang lang)
{
    if (f == 0) {
        draw_box(g, x + 22, y,     20, 3, lang == LANG_EN ? "CLARITY" : "CLAREZA", PAL_SIGNAL, x, y, w, h);
        draw_box(g, x + 3,  y + 3, 22, 3, lang == LANG_EN ? "STEPS (SPEED)" : "PASSOS (CPU)", PAL_AMBER, x, y, w, h);
        draw_box(g, x + 39, y + 3, 24, 3, lang == LANG_EN ? "MEMORY (RAM)" : "MEMÓRIA (RAM)", PAL_NOTE, x, y, w, h);
        draw_wire_elbow(g, x + 21, y + 1, x + 14, y + 2, PAL_DIM, x, y, w, h);
        draw_wire_elbow(g, x + 42, y + 1, x + 50, y + 2, PAL_DIM, x, y, w, h);
        draw_arrow_h(g, x + 26, x + 38, y + 4, PAL_DIM, x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    } else {
        print_clipped(g, x + 2, y + 1,
                      lang == LANG_EN ? "Loop vs Recursion   : loop saves stack; recursion reads cleanly"
                                      : "Laço vs Recursão    : laço economiza pilha; recursão é direta",
                      ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, x + 2, y + 2,
                      lang == LANG_EN ? "Array vs malloc     : array is fast/fixed; heap scales to n"
                                      : "Vetor vs malloc     : vetor é simples/fixo; heap adapta a n",
                      ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, x + 2, y + 3,
                      lang == LANG_EN ? "Greedy vs Full BFS  : greedy uses few steps; BFS finds shortest"
                                      : "Guloso vs BFS       : guloso gasta pouco; BFS acha rota ótima",
                      ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, x + 2, y + 4,
                      lang == LANG_EN ? "Arena Playstyles    : Force · Eco · Monument · Knowledge · Map"
                                      : "Estilos na Arena    : Força · Eco · Monumento · Saber · Mapa",
                      ink(PAL_NOTE), x, y, w, h);
        draw_rat_artist(g, x + w - 9, y + 1, f, x, y, w, h);
    }
}

void diagram_draw_full(Grid *g, int x, int y, int w, int h,
                       DiagramId id, int frame, Lang lang)
{
    if (g == NULL || id < 0 || id >= DIAG_COUNT || w < 40 || h < 8) return;
    int fc = metas[id].frames;
    int f = ((frame % fc) + fc) % fc;

    draw_box(g, x, y, w, h, metas[id].title[lang], PAL_NOTE, x, y, w, h);

    /* Frame dots in top-right border */
    int dx = x + w - fc * 2 - 2;
    for (int i = 0; i < fc; i++) {
        put_clipped(g, dx + i * 2, y, i == f ? 0x25CF /* ● */ : 0x25CB /* ○ */,
                    ink(i == f ? PAL_SIGNAL : PAL_DIM), x, y, w, h);
    }

    int ix = x + 1, iy = y + 1, iw = w - 2, ih = h - 3;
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
    default: break;
    }

    /* Caption strip along bottom inside frame */
    print_clipped(g, x + 2, y + h - 2, metas[id].captions[f][lang],
                  ink(PAL_SIGNAL), x + 1, y + 1, w - 2, h - 2);
}

/* --- Compact Whiteboard Renderer (fits RatStudio's 36x7 Ctrl+E panel) --------- */

void diagram_draw_compact(Grid *g, int x, int y, int w, int h,
                          DiagramId id, int frame, Lang lang)
{
    if (g == NULL || id < 0 || id >= DIAG_COUNT || w < 26 || h < 6) return;
    int fc = metas[id].frames;
    int f = ((frame % fc) + fc) % fc;

    const char *hdr = lang == LANG_EN ? "R-07 Whiteboard" : "Lousa do R-07";
    draw_box(g, x, y, w, h, hdr, PAL_NOTE, x, y, w, h);

    int ix = x + 2, iw = w - 4;
    switch (id) {
    case DIAG_TYPES:
        print_clipped(g, ix, y + 1, "char[1B] int[4B] double[8B]", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 2, "int:    7 / 2     = 3", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, ix, y + 3, "double: (double)7/2 = 3.5", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, ix, y + 4, "'A'==65  sizeof(int)==4", ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_ARRAYS:
        print_clipped(g, ix, y + 1, "0x1000  0x1004  0x1008", ink(PAL_DIM), x, y, w, h);
        print_clipped(g, ix, y + 2, "[ 10 ]  [ 20 ]  [ 30 ]", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, ix, y + 3, " v[0]    v[1]    v[2]", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 4, "v[i] == *(v + i) · +4B/int", ink(PAL_PHOSPHOR), x, y, w, h);
        break;
    case DIAG_MATRIX:
        print_clipped(g, ix, y + 1, "m[y][x]  0  1  2   (W=3)", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 2, "  y=0   [4][1][7]", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, ix, y + 3, "  y=1   [2][9][3] <- y*W+x", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, ix, y + 4, lang == LANG_EN ? "nbr: (y-1,x)(y+1,x)(y,x±1)" : "viz: (y-1,x)(y+1,x)(y,x±1)",
                      ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_POINTERS:
        print_clipped(g, ix, y + 1, "0x1000         0x1004", ink(PAL_DIM), x, y, w, h);
        print_clipped(g, ix, y + 2, f == 2 ? "[ 25 ] ◂────── [0x1000]" : "[ 10 ] ◂────── [0x1000]",
                      ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, ix, y + 3, " int x          int *p=&x", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 4, lang == LANG_EN ? "*p = 25 updates x at 0x1000" : "*p = 25 muda x lá em 0x1000",
                      ink(PAL_PHOSPHOR), x, y, w, h);
        break;
    case DIAG_MEMORY_MAP:
        print_clipped(g, ix, y + 1, lang == LANG_EN ? "0x1000 STACK  (freed on ret)" : "0x1000 PILHA  (some no return)",
                      ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, ix, y + 2, lang == LANG_EN ? "0x6000 GLOBAL (whole run)" : "0x6000 GLOBAIS (programa todo)",
                      ink(PAL_DIM), x, y, w, h);
        print_clipped(g, ix, y + 3, "0x8000 HEAP   (malloc -> free)", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 4, lang == LANG_EN ? "F7 shows every box live!" : "F7 mostra cada caixa ao vivo!",
                      ink(PAL_SIGNAL), x, y, w, h);
        break;
    case DIAG_DYNAMIC:
        print_clipped(g, ix, y + 1, "malloc(n*4) -> [?][?][?][?]", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 2, "calloc(n,4) -> [0][0][0][0]", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, ix, y + 3, lang == LANG_EN ? "Always pair with free(p)!" : "Sempre devolva com free(p)!", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, ix, y + 4, lang == LANG_EN ? "Heap lives across return." : "Heap sobrevive ao return.", ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_BFS:
        print_clipped(g, ix, y + 1, lang == LANG_EN ? "0 1 # .   Q: (0,0)->(0,1)" : "0 1 # .   Fila: (0,0)->(0,1)",
                      ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, ix, y + 2, "1 2 # .   dist[ny][nx]=d+1", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 3, lang == LANG_EN ? "2 3 4 ♦   1st hit = shortest!" : "2 3 4 ♦   1ª visita = menor!",
                      ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, ix, y + 4, "DX={0,1,0,-1} DY={-1,0,1,0}", ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_RATVM_VS_GCC:
        print_clipped(g, ix, y + 1, lang == LANG_EN ? "RatVM: C17 sandbox + bounds" : "RatVM: C17 sandbox + limites",
                      ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, ix, y + 2, lang == LANG_EN ? "GCC  : native binary + OS" : "GCC  : binário nativo + SO",
                      ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 3, lang == LANG_EN ? "Not 1:1, yet C habits transfer" : "Não é 1:1, mas o C transfere!", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, ix, y + 4, "docs/C17.md", ink(PAL_DIM), x, y, w, h);
        break;
    case DIAG_TRADEOFFS:
        print_clipped(g, ix, y + 1, lang == LANG_EN ? "Clarity <-> Steps <-> Memory" : "Clareza <-> Passos <-> Memória", ink(PAL_SIGNAL), x, y, w, h);
        print_clipped(g, ix, y + 2, lang == LANG_EN ? "Loop vs Rec · Stack vs Heap" : "Laço vs Rec · Pilha vs Heap", ink(PAL_AMBER), x, y, w, h);
        print_clipped(g, ix, y + 3, lang == LANG_EN ? "Many valid paths exist!" : "Vários caminhos funcionam!", ink(PAL_PHOSPHOR), x, y, w, h);
        print_clipped(g, ix, y + 4, lang == LANG_EN ? "Compare steps in F5 & F7." : "Compare passos em F5 e F7.", ink(PAL_DIM), x, y, w, h);
        break;
    default: break;
    }
    (void)iw;
}
