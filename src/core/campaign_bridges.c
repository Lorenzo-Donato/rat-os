#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* Intermediate stepping-stone missions bridging key conceptual jumps:
 *  - Act 1: tipos      (primitive types, char/int/double, cast, sizeof)
 *  - Act 4: soma_v     (gentle first 1D array traversal)
 *           buscar     (linear search & frequency in arrays)
 *           grade      (2D matrices m[y][x] & borders)
 *  - Act 5: endereco   (gentle first single pointer *p)
 *           ponteiro_v (pointer arithmetic [inicio, fim))
 *  - Act 6: zerado     (calloc zero-initialized heap memory + free)
 *           mapa_din   (flattened dynamic 2D grid y*w+x on heap + 4-way neighbors)
 *  - Act 7: labirinto  (pure-C grid BFS right before Arena 'busca') */

/* --- 1. tipos (Act 1: primitive types & precision) ---------------------------- */

static void tipos_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {3, {7, 2, 65}},  /* 7/2 = 3 vs 3.5, 'A' */
        {3, {9, 4, 82}},  /* 9/4 = 2 vs 2.3 (or 2.25 -> 2.2/2.3? wait: use b in {2,5,10} so .1f is exact!) */
        {3, {13, 5, 75}}, /* 13/5 = 2 vs 2.6, 'K' */
    };
    if (i == 0) {
        case_add(in, 7); case_add(in, 2); case_add(in, 65);
    } else if (i == 1) {
        case_add(in, 13); case_add(in, 5); case_add(in, 82);
    } else if (i == 2) {
        case_add(in, 17); case_add(in, 10); case_add(in, 75);
    } else {
        (void)cases;
        static const int32_t dens[3] = {2, 5, 10};
        int32_t d = dens[case_pick(rng, 0, 2)];
        int32_t a = case_pick(rng, 1, 60);
        if (a % d == 0) a++; /* guarantee non-zero fractional part so int/int != double */
        case_add(in, a);
        case_add(in, d);
        case_add(in, case_pick(rng, 65, 90));
    }
}

static void tipos_expect(const MissionInput *in, char *out, size_t size)
{
    int a = (int)in->v[0], b = (int)in->v[1], c = (int)in->v[2];
    snprintf(out, size, "Letra: %c\nInteiro: %d\nDecimal: %.1f\nBytes: 1 4 8\n",
             (char)c, a / b, (double)a / (double)b);
}

/* --- 2. soma_v (Act 4: first gentle array mission) ---------------------------- */

static void soma_v_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {4, 3, 10, 5, 12, 5}},
        {5, {3, -4, 0, 8, 0}},
        {4, {2, 7, 7, 7}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 10);
        case_list(in, rng, n, -15, 35);
        case_add(in, case_pick(rng, -5, 25));
    }
}

static void soma_v_expect(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    int lim = (int)in->v[1 + n];
    int soma = 0, acima = 0;
    for (int i = 0; i < n; i++) {
        soma += (int)in->v[1 + i];
        if (in->v[1 + i] > lim) acima++;
    }
    snprintf(out, size, "Soma: %d\nAcima: %d\n", soma, acima);
}

/* --- 3. buscar (Act 4: linear search & frequency) ----------------------------- */

static void buscar_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {5, 4, 7, 2, 7, 9, 7}},
        {5, {3, 1, 2, 3, 9}},
        {5, {3, 5, 5, 5, 5}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 10);
        case_list(in, rng, n, 0, 8);
        case_add(in, case_pick(rng, 0, 9));
    }
}

static void buscar_expect(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    int alvo = (int)in->v[1 + n];
    int idx = -1, vezes = 0;
    for (int i = 0; i < n; i++) {
        if (in->v[1 + i] == alvo) {
            if (idx < 0) idx = i;
            vezes++;
        }
    }
    snprintf(out, size, "Indice: %d\nVezes: %d\n", idx, vezes);
}

/* --- 4. grade (Act 4: 2D matrices & borders) ---------------------------------- */

static void grade_make(int i, uint32_t *rng, MissionInput *in)
{
    if (i == 0) {
        /* 3x3: interior cell 99 is NOT on border! */
        const int32_t d[] = {3, 3, 1, 2, 3, 4, 99, 5, 6, 7, 8};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else if (i == 1) {
        /* 2x2 all negative: catches maior=0 bug */
        const int32_t d[] = {2, 2, -5, -2, -9, -1};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else if (i == 2) {
        /* 3x4 rectangular: rows != cols */
        const int32_t d[] = {3, 4, 1, 0, 0, 2, 3, 50, 60, 4, 5, 0, 0, 6};
        for (size_t k = 0; k < sizeof d / sizeof d[0]; k++) case_add(in, d[k]);
    } else {
        int h = case_pick(rng, 2, 4);
        int w = case_pick(rng, 2, 4);
        case_add(in, h);
        case_add(in, w);
        int lo = (i % 3 == 0) ? -12 : -4;
        int hi = (i % 3 == 0) ? -1 : 15;
        for (int k = 0; k < h * w; k++) case_add(in, case_pick(rng, lo, hi));
    }
}

static void grade_expect(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    int best = 0, border = 0;
    for (int y = 0; y < h; y++) {
        int rsum = 0;
        for (int x = 0; x < w; x++) {
            int val = (int)in->v[2 + y * w + x];
            rsum += val;
            if (y == 0 || y == h - 1 || x == 0 || x == w - 1) border += val;
        }
        if (y == 0 || rsum > best) best = rsum;
    }
    snprintf(out, size, "Maior linha: %d\nBorda: %d\n", best, border);
}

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

/* --- Bridge mission table ----------------------------------------------------- */

const Mission bridge_missions[BRIDGE_MISSIONS] = {
    {
        .id = "tipos", .act = 1, .concept = CONCEPT_VARIABLES,
        .title = {"Tipos e precisão", "Types and precision"},
        .brief = {"Leia dois inteiros a, b e um código ASCII c. Mostre a letra (char), "
                  "a divisão inteira a/b, a divisão decimal com 1 casa (double) e os tamanhos "
                  "em bytes de char, int e double usando sizeof.",
                  "Read two ints a, b and an ASCII code c. Print the letter (char), "
                  "integer division a/b, decimal division to 1 place (double), and byte sizes "
                  "of char, int and double using sizeof."},
        .hint = {"Converta antes de dividir: double dec = (double)a / b; e use %c, %d e %.1f.",
                 "Cast before dividing: double dec = (double)a / b; and use %c, %d and %.1f."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int a = ler();\n    int b = ler();\n"
                   "    char letra = (char)ler();\n    int inteiro = a / b;\n"
                   "    double dec = a / b;\n    int bc = sizeof(char);\n"
                   "    int bi = sizeof(int);\n    int bd = sizeof(double);\n"
                   "    printf(\"Letra: %c\\n\", letra);\n"
                   "    printf(\"Inteiro: %d\\n\", inteiro);\n"
                   "    printf(\"Decimal: %.1f\\n\", dec);\n"
                   "    printf(\"Bytes: %d %d %d\\n\", bc, bi, bd);\n"
                   "    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n\nint main(void) {\n    int a = ler();\n    int b = ler();\n"
                      "    char letter = (char)ler();\n    int whole = a / b;\n"
                      "    double dec = a / b;\n    int bc = sizeof(char);\n"
                      "    int bi = sizeof(int);\n    int bd = sizeof(double);\n"
                      "    printf(\"Letra: %c\\n\", letter);\n"
                      "    printf(\"Inteiro: %d\\n\", whole);\n"
                      "    printf(\"Decimal: %.1f\\n\", dec);\n"
                      "    printf(\"Bytes: %d %d %d\\n\", bc, bi, bd);\n"
                      "    return 0;\n}\n",
        .make = tipos_make, .expect = tipos_expect, .par = 65,
    },
    {
        .id = "soma_v", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"Passeio pelo vetor", "Walking an array"},
        .brief = {"Leia n, depois n números e, por fim, um limite. Guarde os números num vetor "
                  "e mostre a soma total e quantos são estritamente maiores que o limite.",
                  "Read n, then n numbers, and finally a threshold. Store the numbers in an array "
                  "and print the total sum and how many are strictly above the threshold."},
        .hint = {"Guarde tudo em int v[20] no 1º laço, leia o limite e percorra v[0..n-1] no 2º.",
                 "Store all n values in int v[20] first, read threshold, then loop over v[0..n-1]."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int v[20];\n"
                   "    for (int i = 0; i < n; i++) {\n        v[i] = ler();\n    }\n"
                   "    int limite = ler();\n    int soma = 0;\n    int acima = 0;\n"
                   "    // Percorra v[0..n-1]: some e conte > limite.\n"
                   "    printf(\"Soma: %d\\nAcima: %d\\n\", soma, acima);\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int v[20];\n"
                      "    for (int i = 0; i < n; i++) {\n        v[i] = ler();\n    }\n"
                      "    int limit = ler();\n    int sum = 0;\n    int above = 0;\n"
                      "    // Walk v[0..n-1]: sum and count > limit.\n"
                      "    printf(\"Soma: %d\\nAcima: %d\\n\", sum, above);\n    return 0;\n}\n",
        .make = soma_v_make, .expect = soma_v_expect, .par = 150,
    },
    {
        .id = "buscar", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"Busca no vetor", "Linear search"},
        .brief = {"Leia n, n inteiros e um alvo. Mostre o primeiro índice (0..n-1) onde o alvo "
                  "aparece — ou -1 se não existir — e quantas vezes ele aparece no vetor.",
                  "Read n, n integers and a target. Print the first index (0..n-1) where target "
                  "appears — or -1 if absent — and how many times it appears in the array."},
        .hint = {"Comece com indice = -1 e só grave indice = i quando indice == -1.",
                 "Start with index = -1 and only set index = i when index == -1."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int v[20];\n"
                   "    for (int i = 0; i < n; i++) {\n        v[i] = ler();\n    }\n"
                   "    int alvo = ler();\n    int indice = 0;\n    int vezes = 0;\n"
                   "    printf(\"Indice: %d\\nVezes: %d\\n\",\n           indice, vezes);\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int v[20];\n"
                      "    for (int i = 0; i < n; i++) {\n        v[i] = ler();\n    }\n"
                      "    int target = ler();\n    int index = 0;\n    int count = 0;\n"
                      "    printf(\"Indice: %d\\nVezes: %d\\n\",\n           index, count);\n    return 0;\n}\n",
        .make = buscar_make, .expect = buscar_expect, .par = 160,
    },
    {
        .id = "grade", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"Matriz 2D: borda", "2D matrix: border"},
        .brief = {"Leia linhas (h), colunas (w) e h*w valores de uma matriz m[y][x]. Mostre a "
                  "maior soma de uma linha e a soma das casas da borda (sem contar cantos 2x).",
                  "Read rows (h), cols (w) and h*w values of a matrix m[y][x]. Print the largest "
                  "row sum and the sum of border cells (do not double-count corners)."},
        .hint = {"Uma casa (y, x) está na borda se y == 0 || y == h - 1 || x == 0 || x == w - 1.",
                 "A cell (y, x) lies on the border if y == 0 || y == h - 1 || x == 0 || x == w - 1."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int h = ler();\n    int w = ler();\n"
                   "    int m[4][4];\n    for (int y = 0; y < h; y++) {\n"
                   "        for (int x = 0; x < w; x++) {\n            m[y][x] = ler();\n        }\n    }\n"
                   "    int maior = 0;\n    int borda = 0;\n"
                   "    printf(\"Maior linha: %d\\nBorda: %d\\n\",\n           maior, borda);\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n\nint main(void) {\n    int h = ler();\n    int w = ler();\n"
                      "    int m[4][4];\n    for (int y = 0; y < h; y++) {\n"
                      "        for (int x = 0; x < w; x++) {\n            m[y][x] = ler();\n        }\n    }\n"
                      "    int best = 0;\n    int border = 0;\n"
                      "    printf(\"Maior linha: %d\\nBorda: %d\\n\",\n           best, border);\n    return 0;\n}\n",
        .make = grade_make, .expect = grade_expect, .par = 260,
    },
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
