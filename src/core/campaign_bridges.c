#include <stdio.h>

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
};
