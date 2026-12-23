/* Stepping stones into pointers, the heap and grids. */
#include <stdio.h>

#include "core/campaign_parts.h"

/* --- 5. endereco (Act 5: gentle first single pointer) ------------------------- */

static const VmFile endereco_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void dobra(int *p);\n"
                "int main(void) {\n"
                "    int x = ler();\n"
                "    dobra(&x);\n"
                "    printf(\"Valor: %d\\n\", x);\n"
                "    return 0;\n"
                "}\n"},
};

static void endereco_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {5}}, {1, {-3}}, {1, {0}}, {1, {12}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -50, 50));
    }
}

static void endereco_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "Valor: %d\n", (int)in->v[0] * 2);
}

/* --- 6. ponteiro_v (Act 5: pointer arithmetic [inicio, fim)) ------------------ */

static const VmFile ponteiro_v_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int soma_faixa(int *inicio, int *fim);\n"
                "int main(void) {\n"
                "    int n = ler();\n"
                "    int v[20];\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    printf(\"Soma: %d\\n\", soma_faixa(v, v + n));\n"
                "    return 0;\n"
                "}\n"},
};

static void ponteiro_v_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 3, 5, 2, 10}},
        {2, {1, 7}},
        {4, {3, -4, 9, -2}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 12), -20, 30);
    }
}

static void ponteiro_v_expect(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0], s = 0;
    for (int i = 0; i < n; i++) s += (int)in->v[1 + i];
    snprintf(out, size, "Soma: %d\n", s);
}

/* --- 7. zerado (Act 6: calloc zeroed frequency table + free) ------------------ */

static void zerado_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {3, 6, 0, 2, 0, 1, 2, 0}},
        {6, {4, 4, 3, 3, 1, 3}},
        {5, {2, 3, 1, 0, 1}},
    };
    if (!FIXED(cases, i, in)) {
        int k = case_pick(rng, 2, 6);
        int n = case_pick(rng, 1, 14);
        case_add(in, k);
        case_add(in, n);
        for (int j = 0; j < n; j++) case_add(in, case_pick(rng, 0, k - 1));
    }
}

static void zerado_expect(const MissionInput *in, char *out, size_t size)
{
    int k = (int)in->v[0], n = (int)in->v[1];
    int32_t cnt[8] = {0};
    for (int i = 0; i < n; i++) {
        int s = (int)in->v[2 + i];
        if (s >= 0 && s < k) cnt[s]++;
    }
    case_print(cnt, k, out, size);
}

/* --- 8. mapa_din (Act 6: dynamic flattened 2D grid + 4-way neighbors) --------- */

static void mapa_din_make(int i, uint32_t *rng, MissionInput *in)
{
    if (i == 0) {
        /* 3x3 center (1,1): 3 open neighbors, 1 wall above */
        const int32_t d[] = {3, 3, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else if (i == 1) {
        /* 3x3 corner (0,0): tests edge bounds! */
        const int32_t d[] = {3, 3, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else if (i == 2) {
        /* 2x4 rectangular: tests w != h in y*w+x */
        const int32_t d[] = {2, 4, 0, 0, 1, 0, 0, 0, 0, 0, 1, 2};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else {
        int h = case_pick(rng, 2, 4);
        int w = case_pick(rng, 2, 4);
        int sy = case_pick(rng, 0, h - 1);
        int sx = case_pick(rng, 0, w - 1);
        case_add(in, h);
        case_add(in, w);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int wall = (y == sy && x == sx) ? 0 : (case_pick(rng, 0, 99) < 42 ? 1 : 0);
                case_add(in, wall);
            }
        }
        case_add(in, sy);
        case_add(in, sx);
    }
}

static void mapa_din_expect(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    int sy = (int)in->v[2 + h * w], sx = (int)in->v[2 + h * w + 1];
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    int open = 0;
    for (int d = 0; d < 4; d++) {
        int ny = sy + dy[d], nx = sx + dx[d];
        if (ny >= 0 && ny < h && nx >= 0 && nx < w && in->v[2 + ny * w + nx] == 0) {
            open++;
        }
    }
    snprintf(out, size, "Saidas: %d\n", open);
}

/* --- 9. labirinto (Act 7: pure-C Grid BFS shortest path) ---------------------- */

static int grid_bfs(const int32_t *cells, int h, int w)
{
    int dist[16];
    for (int i = 0; i < h * w; i++) dist[i] = -1;
    int qx[16], qy[16], ini = 0, fim = 0;
    qx[fim] = 0; qy[fim] = 0; fim++;
    dist[0] = 0;
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    while (ini < fim) {
        int x = qx[ini], y = qy[ini];
        ini++;
        if (y == h - 1 && x == w - 1) return dist[y * w + x];
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx >= 0 && nx < w && ny >= 0 && ny < h &&
                cells[ny * w + nx] == 0 && dist[ny * w + nx] < 0) {
                dist[ny * w + nx] = dist[y * w + x] + 1;
                qx[fim] = nx; qy[fim] = ny; fim++;
            }
        }
    }
    return -1;
}

static void labirinto_make(int i, uint32_t *rng, MissionInput *in)
{
    if (i == 0) {
        /* 3x3 snake detour around walls -> 6 steps (Manhattan would be 4!) */
        const int32_t d[] = {3, 3,
                             0, 0, 0,
                             1, 1, 0,
                             0, 0, 0};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else if (i == 1) {
        /* 3x3 blocked -> -1 */
        const int32_t d[] = {3, 3,
                             0, 1, 0,
                             1, 1, 0,
                             0, 0, 0};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else if (i == 2) {
        /* 4x4 real detour (must go UP/LEFT around wall -> 8 steps, Manhattan is 6!) */
        const int32_t d[] = {4, 4,
                             0, 1, 0, 0,
                             0, 1, 0, 1,
                             0, 0, 0, 1,
                             1, 1, 0, 0};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else {
        int h = case_pick(rng, 2, 4);
        int w = case_pick(rng, 2, 4);
        case_add(in, h);
        case_add(in, w);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int wall = ((y == 0 && x == 0) || (y == h - 1 && x == w - 1))
                               ? 0
                               : (case_pick(rng, 0, 99) < 35 ? 1 : 0);
                case_add(in, wall);
            }
        }
    }
}

static void labirinto_expect(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    snprintf(out, size, "Passos: %d\n", grid_bfs(in->v + 2, h, w));
}

const Mission memory_bridge_missions[MEMORY_BRIDGE_MISSIONS] = {
    {
        .id = "endereco", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"Endereço e conteúdo", "Address and value"},
        .brief = {"Escreva void dobra(int *p): dobre o valor guardado no endereço apontado por p, "
                  "alterando a variável original de quem chamou.",
                  "Write void dobra(int *p): double the value stored at the address p points to, "
                  "updating the caller's original variable."},
        .hint = {"Leia com *p e escreva de volta com *p: *p = *p * 2;",
                 "Read through *p and write back through *p: *p = *p * 2;"},
        .starter = "// Altere o valor apontado por p na memória.\n"
                   "void dobra(int *p) {\n    int copia = *p * 2;\n    (void)copia;\n}\n",
        .starter_en = "// Update the value p points to in memory.\n"
                      "void dobra(int *p) {\n    int copy = *p * 2;\n    (void)copy;\n}\n",
        .function = "dobra", FILES(endereco_files),
        .make = endereco_make, .expect = endereco_expect, .par = 35,
    },
    {
        .id = "ponteiro_v", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"Aritmética de ponteiros", "Pointer arithmetic"},
        .brief = {"Escreva int soma_faixa(int *inicio, int *fim): some todos os inteiros "
                  "a partir de inicio até antes de fim (intervalo [inicio, fim)).",
                  "Write int soma_faixa(int *inicio, int *fim): sum every int from inicio up to "
                  "(but not including) fim (half-open range [inicio, fim))."},
        .hint = {"Avance com um laço while (inicio < fim) { soma += *inicio; inicio++; }",
                 "Walk with while (inicio < fim) { sum += *inicio; inicio++; }"},
        .starter = "// Avance inicio até fim (+1 pula 4 bytes).\n"
                   "int soma_faixa(int *inicio, int *fim) {\n    (void)fim;\n    return *inicio;\n}\n",
        .starter_en = "// Step inicio up to fim (+1 jumps 4 bytes).\n"
                      "int soma_faixa(int *inicio, int *fim) {\n    (void)fim;\n    return *inicio;\n}\n",
        .function = "soma_faixa", FILES(ponteiro_v_files),
        .make = ponteiro_v_make, .expect = ponteiro_v_expect, .par = 120,
    },
    {
        .id = "zerado", .act = 6, .concept = CONCEPT_HEAP,
        .title = {"calloc: memória zerada", "calloc: zeroed heap"},
        .brief = {"Leia k (setores 0..k-1) e n leituras. Aloque um vetor de k contadores no heap "
                  "(calloc já entrega zerado!), conte cada setor, imprima e libere com free.",
                  "Read k (sectors 0..k-1) and n readings. Allocate k counters on the heap "
                  "(calloc starts them at 0!), count each sector, print and free."},
        .hint = {"int *c = calloc(k, sizeof(int)); incremente c[s]++ em cada leitura e chame free(c).",
                 "int *c = calloc(k, sizeof(int)); bump c[s]++ for each reading and call free(c)."},
        .starter = "#include <stdio.h>\n#include <stdlib.h>\n\nint main(void) {\n    int k = ler();\n"
                   "    int n = ler();\n    int *cont = calloc(k, sizeof(int));\n"
                   "    for (int i = 0; i < n; i++) {\n        int setor = ler();\n        (void)setor;\n    }\n"
                   "    for (int i = 0; i < k; i++) {\n        printf(\"%d \", cont[i]);\n    }\n"
                   "    printf(\"\\n\");\n    free(cont);\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n#include <stdlib.h>\n\nint main(void) {\n    int k = ler();\n"
                      "    int n = ler();\n    int *counts = calloc(k, sizeof(int));\n"
                      "    for (int i = 0; i < n; i++) {\n        int sector = ler();\n        (void)sector;\n    }\n"
                      "    for (int i = 0; i < k; i++) {\n        printf(\"%d \", counts[i]);\n    }\n"
                      "    printf(\"\\n\");\n    free(counts);\n    return 0;\n}\n",
        .make = zerado_make, .expect = zerado_expect, .need = NEED_HEAP, .par = 190,
    },
    {
        .id = "mapa_din", .act = 6, .concept = CONCEPT_HEAP,
        .title = {"Grade dinâmica no heap", "Dynamic grid on the heap"},
        .brief = {"Leia h, w, uma grade h*w no heap (0 livre, 1 parede) e uma posição (sy, sx). "
                  "Conte quantos dos 4 vizinhos ortogonais dentro da grade estão livres (0) e dê free.",
                  "Read h, w, an h*w grid on the heap (0 open, 1 wall) and a position (sy, sx). "
                  "Count how many of the 4 in-bounds orthogonal neighbors are open (0), then free."},
        .hint = {"Use g[y * w + x] e teste ny >= 0 && ny < h && nx >= 0 && nx < w antes de ler.",
                 "Use g[y * w + x] and check ny >= 0 && ny < h && nx >= 0 && nx < w before indexing."},
        .starter = "#include <stdio.h>\n#include <stdlib.h>\n\nint main(void) {\n    int h = ler();\n"
                   "    int w = ler();\n    int *g = malloc(h * w * sizeof(int));\n"
                   "    for (int i = 0; i < h * w; i++) {\n        g[i] = ler();\n    }\n"
                   "    int sy = ler();\n    int sx = ler();\n    int saidas = 0;\n"
                   "    // Teste os 4 vizinhos ortogonais em g[y*w+x].\n"
                   "    printf(\"Saidas: %d\\n\", saidas);\n    free(g);\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n#include <stdlib.h>\n\nint main(void) {\n    int h = ler();\n"
                      "    int w = ler();\n    int *g = malloc(h * w * sizeof(int));\n"
                      "    for (int i = 0; i < h * w; i++) {\n        g[i] = ler();\n    }\n"
                      "    int sy = ler();\n    int sx = ler();\n    int exits = 0;\n"
                      "    // Check 4 orthogonal neighbors in g[y*w+x].\n"
                      "    printf(\"Saidas: %d\\n\", exits);\n    free(g);\n    return 0;\n}\n",
        .make = mapa_din_make, .expect = mapa_din_expect, .need = NEED_HEAP, .par = 220,
    },
    {
        .id = "labirinto", .act = 7, .concept = CONCEPT_STRUCTURES,
        .title = {"Labirinto: BFS na grade", "Maze: grid BFS"},
        .brief = {"Leia h, w e um labirinto h*w (0 livre, 1 parede). Calcule o menor número de "
                  "passos (N/L/S/O) de (0,0) até (h-1,w-1) usando fila BFS, ou -1 se impossível.",
                  "Read h, w and an h*w maze (0 open, 1 wall). Compute shortest 4-way steps from "
                  "(0,0) to (h-1,w-1) using a BFS queue, or -1 if unreachable."},
        .hint = {"Guarde fila qx[16], qy[16] e dist[4][4] iniciada em -1; dist[0][0]=0 e expanda 4 vizinhos.",
                 "Keep queue qx[16], qy[16] and dist[4][4] set to -1; dist[0][0]=0 and expand 4 neighbors."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int h = ler();\n    int w = ler();\n"
                   "    int m[4][4];\n    int dist[4][4];\n    for (int y = 0; y < h; y++) {\n"
                   "        for (int x = 0; x < w; x++) {\n            m[y][x] = ler();\n"
                   "            dist[y][x] = -1;\n        }\n    }\n"
                   "    // Expanda de (0,0) com fila qx[16], qy[16].\n"
                   "    printf(\"Passos: %d\\n\", dist[h - 1][w - 1]);\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n\nint main(void) {\n    int h = ler();\n    int w = ler();\n"
                      "    int m[4][4];\n    int dist[4][4];\n    for (int y = 0; y < h; y++) {\n"
                      "        for (int x = 0; x < w; x++) {\n            m[y][x] = ler();\n"
                      "            dist[y][x] = -1;\n        }\n    }\n"
                      "    // Expand from (0,0) with queue qx[16], qy[16].\n"
                      "    printf(\"Passos: %d\\n\", dist[h - 1][w - 1]);\n    return 0;\n}\n",
        .make = labirinto_make, .expect = labirinto_expect, .par = 420,
    },
};
