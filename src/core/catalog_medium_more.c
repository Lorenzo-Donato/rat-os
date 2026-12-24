/* More medium problems of the Competitive Catalog: classic ideas, in our own words.
 * docs/CATALOGO.md has where each comes from. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/catalog.h"
#include "core/catalog_parts.h"

/* --- Josephus problem (1st century) -------------------------------------- */
static void josephus_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {7, 3}}, {2, {1, 5}}, {2, {6, 1}}, {2, {5, 2}}, {2, {2, 12}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 2, 20));
        case_add(in, case_pick(rng, 1, 12));
    }
}

static void josephus_expect(const MissionInput *in, char *out, size_t size)
{
    int pos = 0;
    for (int m = 2; m <= in->v[0]; m++) pos = (pos + in->v[1]) % m;
    snprintf(out, size, "%d\n", pos + 1);
}

/* --- Longest common subsequence ------------------------------------------ */
static void lcs_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {3, 3, 1, 2, 3, 2, 9, 3}},
        {5, {0, 3, 1, 2, 3}},
        {8, {3, 3, 1, 2, 3, 3, 2, 1}},
        {6, {2, 2, 1, 2, 3, 4}},
        {8, {2, 4, 1, 2, 2, 1, 1, 2}},
    };
    if (!FIXED(cases, i, in)) {
        int la = case_pick(rng, 1, 10);
        int lb = case_pick(rng, 1, 10);
        case_add(in, la);
        case_add(in, lb);
        for (int k = 0; k < la + lb; k++) case_add(in, case_pick(rng, 1, 5));
    }
}

static void lcs_expect(const MissionInput *in, char *out, size_t size)
{
    int la = in->v[0], lb = in->v[1];
    int dp[11][11] = {{0}};
    for (int a = 1; a <= la; a++) {
        for (int b = 1; b <= lb; b++) {
            if (in->v[1 + a] == in->v[1 + la + b]) dp[a][b] = dp[a - 1][b - 1] + 1;
            else dp[a][b] = dp[a - 1][b] > dp[a][b - 1] ? dp[a - 1][b] : dp[a][b - 1];
        }
    }
    snprintf(out, size, "%d\n", dp[la][lb]);
}

/* --- Connected regions of a grid (flood fill) ---------------------------- */
static void puddles_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {2, 2, 1, 0, 0, 1}},
        {3, {1, 1, 0}},
        {8, {2, 3, 1, 1, 1, 1, 0, 1}},
        {7, {1, 5, 1, 0, 1, 1, 0}},
    };
    if (!FIXED(cases, i, in)) {
        int rows = case_pick(rng, 2, 4);
        int cols = case_pick(rng, 2, 5);
        case_add(in, rows);
        case_add(in, cols);
        for (int k = 0; k < rows * cols; k++) case_add(in, case_pick(rng, 0, 4) < 3 ? 1 : 0);
    }
}

static void puddles_expect(const MissionInput *in, char *out, size_t size)
{
    int rows = in->v[0], cols = in->v[1];
    int mark[MISSION_INPUTS];
    for (int k = 0; k < rows * cols; k++) mark[k] = in->v[2 + k] == 1 ? k : -1;
    /* the smallest mark of a puddle spreads through it */
    for (bool moved = true; moved;) {
        moved = false;
        for (int k = 0; k < rows * cols; k++) {
            const int right = k % cols + 1 < cols ? k + 1 : k;
            const int below = k / cols + 1 < rows ? k + cols : k;
            const int next[2] = {right, below};
            for (int s = 0; s < 2; s++) {
                const int o = next[s];
                if (mark[k] < 0 || mark[o] < 0 || mark[k] == mark[o]) continue;
                const int low = mark[k] < mark[o] ? mark[k] : mark[o];
                mark[k] = mark[o] = low;
                moved = true;
            }
        }
    }
    int puddles = 0;
    for (int k = 0; k < rows * cols; k++) puddles += mark[k] == k;
    snprintf(out, size, "%d\n", puddles);
}

/* --- Binary search in a rotated list ------------------------------------- */
static void turned_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {6, 2, 7, 9, 12, 1, 2, 5}},
        {8, {6, 3, 7, 9, 12, 1, 2, 5}},
        {3, {1, 4, 4}},
        {4, {2, 1, 3, 1}},
        {6, {4, 8, 2, 4, 6, 8}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 3, 20);
        int cut = case_pick(rng, 0, n - 1);
        int32_t a[20];
        a[0] = case_pick(rng, -20, 5);
        for (int k = 1; k < n; k++) a[k] = a[k - 1] + case_pick(rng, 1, 6);
        case_add(in, n);
        case_add(in, a[case_pick(rng, 0, n - 1)] + (i % 4 == 0 ? 1 : 0));
        for (int k = 0; k < n; k++) case_add(in, a[(k + cut) % n]);
    }
}

static void turned_expect(const MissionInput *in, char *out, size_t size)
{
    int at = -1;
    for (int k = 0; k < in->v[0]; k++) {
        if (in->v[2 + k] == in->v[1]) at = k;
    }
    snprintf(out, size, "%d\n", at);
}

/* --- Next greater element, with a stack ---------------------------------- */
static void warmer_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 20, 18, 19, 25, 21}},
        {2, {1, 30}},
        {5, {4, 9, 8, 7, 6}},
        {5, {4, 5, 5, 5, 6}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 20), 10, 40);
    }
}

static void warmer_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int32_t wait[MISSION_INPUTS] = {0};
    for (int a = 0; a < n; a++) {
        for (int b = a + 1; b < n && wait[a] == 0; b++) {
            if (in->v[1 + b] > in->v[1 + a]) wait[a] = b - a;
        }
    }
    case_print(wait, n, out, size);
}

/* --- Reading a matrix in a spiral ---------------------------------------- */
static void spiral_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {2, 3, 1, 2, 3, 4, 5, 6}},
        {3, {1, 1, 7}},
        {6, {1, 4, 1, 2, 3, 4}},
        {6, {4, 1, 1, 2, 3, 4}},
    };
    if (!FIXED(cases, i, in)) {
        int rows = case_pick(rng, 2, 5);
        int cols = case_pick(rng, 2, rows == 5 ? 4 : 5);
        case_add(in, rows);
        case_add(in, cols);
        for (int k = 0; k < rows * cols; k++) case_add(in, case_pick(rng, 1, 99));
    }
}

static void spiral_expect(const MissionInput *in, char *out, size_t size)
{
    static const int step_r[4] = {0, 1, 0, -1}, step_c[4] = {1, 0, -1, 0};
    int rows = in->v[0], cols = in->v[1];
    bool seen[MISSION_INPUTS] = {false};
    int32_t path[MISSION_INPUTS];
    int r = 0, c = 0, facing = 0;
    for (int k = 0; k < rows * cols; k++) {
        path[k] = in->v[2 + r * cols + c];
        seen[r * cols + c] = true;
        int nr = r + step_r[facing], nc = c + step_c[facing];
        if (nr < 0 || nr >= rows || nc < 0 || nc >= cols || seen[nr * cols + nc]) {
            facing = (facing + 1) % 4;
            nr = r + step_r[facing];
            nc = c + step_c[facing];
        }
        r = nr;
        c = nc;
    }
    case_print(path, rows * cols, out, size);
}

/* --- Merging intervals --------------------------------------------------- */
static void shifts_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {3, 8, 10, 1, 4, 3, 6}},
        {5, {2, 1, 4, 4, 6}},
        {5, {2, 1, 9, 2, 3}},
        {3, {1, 5, 5}},
        {5, {2, 1, 3, 4, 6}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 11);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            int start = case_pick(rng, 0, 50);
            case_add(in, start);
            case_add(in, start + case_pick(rng, 0, 9));
        }
    }
}

static void shifts_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int32_t joined[MISSION_INPUTS];
    int count = 0;
    /* half hours, so that 1 to 3 and 4 to 6 stay apart */
    bool busy[128] = {false};
    for (int k = 0; k < n; k++) {
        for (int t = 2 * in->v[1 + 2 * k]; t <= 2 * in->v[2 + 2 * k]; t++) busy[t] = true;
    }
    for (int t = 0; t < 127; t++) {
        if (busy[t] && (t == 0 || !busy[t - 1])) joined[count++] = t / 2;
        if (busy[t] && !busy[t + 1]) joined[count++] = t / 2;
    }
    case_print(joined, count, out, size);
}

/* --- Triples that add up to zero ----------------------------------------- */
static void three_zero_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, -1, 0, 1, 2, -1, -4}},
        {5, {4, 0, 0, 0, 0}},
        {3, {2, 1, -1}},
        {6, {5, -2, 1, 1, -2, 4}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 3, 16), -7, 7);
    }
}

static void three_zero_expect(const MissionInput *in, char *out, size_t size)
{
    /* by value: how many there are of each, from -LIMIT to LIMIT */
    enum { LIMIT = 7 };
    int count[2 * LIMIT + 1] = {0};
    for (int k = 1; k <= in->v[0]; k++) count[in->v[k] + LIMIT]++;
    int triples = 0;
    for (int a = -LIMIT; a <= LIMIT; a++) {
        for (int b = a; b <= LIMIT; b++) {
            const int c = -a - b;
            if (c < b || c > LIMIT) continue;
            const int need_a = 1 + (b == a) + (c == a), need_b = 1 + (b == a) + (c == b), need_c = 1 + (c == a) + (c == b);
            if (count[a + LIMIT] >= need_a && count[b + LIMIT] >= need_b && count[c + LIMIT] >= need_c) triples++;
        }
    }
    snprintf(out, size, "%d\n", triples);
}

/* --- Longest window with no repeats -------------------------------------- */
static void no_repeat_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 1, 2, 3, 1, 4, 4}},
        {2, {1, 9}},
        {4, {3, 5, 5, 5}},
        {5, {4, 1, 2, 2, 1}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 20), 1, i % 2 == 0 ? 6 : 26);
    }
}

static void no_repeat_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], best = 0;
    for (int a = 0; a < n; a++) {
        bool seen[27] = {false};
        int b = a;
        while (b < n && !seen[in->v[1 + b]]) seen[in->v[1 + b++]] = true;
        if (b - a > best) best = b - a;
    }
    snprintf(out, size, "%d\n", best);
}

/* --- Fast exponentiation (Pingala, before 200 BC) ------------------------ */
static void powmod_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {3, {3, 5, 100}},
        {3, {7, 0, 10}},
        {3, {0, 9, 5}},
        {3, {2, 1000000, 9973}},
        {3, {1000, 3, 9999}},
    };
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 2, 1000));
        case_add(in, case_pick(rng, 1, 1000000));
        case_add(in, case_pick(rng, 2, 10000));
    }
}

static void powmod_expect(const MissionInput *in, char *out, size_t size)
{
    int b = in->v[0], m = in->v[2], r = 1;
    for (int k = 0; k < in->v[1]; k++) r = r * b % m;
    snprintf(out, size, "%d\n", r);
}

/* --- Next permutation (Narayana, 14th century) --------------------------- */
static void next_perm_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 1, 3, 4, 2}},
        {4, {3, 1, 2, 3}},
        {4, {3, 3, 2, 1}},
        {4, {3, 1, 1, 5}},
        {5, {4, 2, 3, 3, 1}},
        {2, {1, 8}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 9), 1, 9);
    }
}

static void next_perm_expect(const MissionInput *in, char *out, size_t size)
{
    /* the last place with something larger after it takes the smallest of
     * those, and what comes after it goes in ascending order */
    int n = in->v[0];
    int32_t next[MISSION_INPUTS];
    for (int k = 0; k < n; k++) next[k] = in->v[1 + k];
    int turn = -1, with = -1;
    for (int a = 0; a < n; a++) {
        for (int b = a + 1; b < n; b++) {
            if (next[b] > next[a]) turn = a;
        }
    }
    for (int b = turn + 1; turn >= 0 && b < n; b++) {
        if (next[b] > next[turn] && (with < 0 || next[b] < next[with])) with = b;
    }
    if (turn >= 0) {
        const int32_t t = next[turn];
        next[turn] = next[with];
        next[with] = t;
    }
    for (int a = turn + 1; a < n; a++) {
        for (int b = a + 1; b < n; b++) {
            if (next[b] < next[a]) {
                const int32_t t = next[a];
                next[a] = next[b];
                next[b] = t;
            }
        }
    }
    case_print(next, n, out, size);
}

/* --- Partition problem --------------------------------------------------- */
static void halves_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 1, 5, 11, 5}},
        {5, {4, 1, 2, 3, 5}},
        {4, {3, 2, 2, 10}},
        {2, {1, 6}},
        {6, {5, 4, 4, 3, 3, 2}},
        {6, {5, 5, 4, 3, 3, 3}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, i % 2 == 0 ? 5 : 14), 1, 15);
    }
}

static void halves_expect(const MissionInput *in, char *out, size_t size)
{
    /* every way of filling one cart, a bit for each box */
    int n = in->v[0], sum = 0, fits = 0;
    for (int k = 1; k <= n; k++) sum += in->v[k];
    for (int cart = 0; cart < 1 << n && !fits; cart++) {
        int load = 0;
        for (int k = 0; k < n; k++) {
            if (cart >> k & 1) load += in->v[1 + k];
        }
        fits = load * 2 == sum;
    }
    snprintf(out, size, "%d\n", fits);
}

const CatalogProblem catalog_medium_more[CATALOG_MEDIUM_MORE] = {
    {
        .diff = CAT_MEDIUM, .tags = CTAG_MATH | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 7 3  ->  Saída: 4", "Input: 7 3  ->  Output: 4"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int k = ler();\n"
            "    // Quem é o último na roda?\n"
            "    printf(\"%d\\n\", (k - 1) % n + 1);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int k = ler();\n"
            "    // Who is the last one in the circle?\n"
            "    printf(\"%d\\n\", (k - 1) % n + 1);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_josephus", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"A Roda de Josefo", "The Josephus Circle"},
            .brief = {
                "n ratos em roda, numerados de 1 a n (n <= 20). Contando a partir do rato 1, o k-ésimo sai (k <= "
                "12), e a conta recomeça no seguinte. Leia n e k e imprima o número do último que fica.",
                "n rats stand in a circle, numbered from 1 to n (n <= 20). Counting from rat 1, the k-th one "
                "leaves (k <= 12), and the count starts again at the next. Read n and k and print the number of "
                "the last one left.",
            },
            .hint = {
                "Dá para simular com um vetor. Ou: com 1 rato a posição é 0; com m ratos, pos = (pos + k) % m. No"
                " fim, some 1.",
                "You can simulate it with an array. Or: with 1 rat the position is 0; with m rats, pos = (pos + "
                "k) % m. At the end, add 1.",
            },
            .make = josephus_make, .expect = josephus_expect, .par = 60,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP | CTAG_TEXT, .complexity = "O(la * lb)",
        .example = {"Entrada: 4 3  1 2 3 4  2 9 4  ->  Saída: 2", "Input: 4 3  1 2 3 4  2 9 4  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int la = ler();\n"
            "    int lb = ler();\n"
            "    int a[10], b[10];\n"
            "    for (int i = 0; i < la; i++) a[i] = ler();\n"
            "    for (int i = 0; i < lb; i++) b[i] = ler();\n"
            "    // Tamanho da maior sequência presente nas duas, na mesma ordem\n"
            "    printf(\"0\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int la = ler();\n"
            "    int lb = ler();\n"
            "    int a[10], b[10];\n"
            "    for (int i = 0; i < la; i++) a[i] = ler();\n"
            "    for (int i = 0; i < lb; i++) b[i] = ler();\n"
            "    // Length of the longest sequence found in both, in the same order\n"
            "    printf(\"0\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_lcs", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"O Trecho em Comum", "What Both Tapes Share"},
            .brief = {
                "Leia la, lb (0 a 10) e duas fitas de códigos. Apagando códigos de cada uma, sem trocar a ordem, "
                "faça as duas ficarem iguais. Imprima o maior tamanho possível.",
                "Read la, lb (0 to 10) and two tapes of codes. By erasing codes from each, without changing the "
                "order, make both equal. Print the largest possible length.",
            },
            .hint = {
                "dp[a][b]: se os códigos são iguais, 1 + dp[a-1][b-1]; senão, o maior entre dp[a-1][b] e "
                "dp[a][b-1].",
                "dp[a][b]: if the codes are equal, 1 + dp[a-1][b-1]; otherwise, the larger of dp[a-1][b] and "
                "dp[a][b-1].",
            },
            .make = lcs_make, .expect = lcs_expect, .par = 400,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_GRID | CTAG_GRAPH, .complexity = "O(m * n)",
        .example = {"Entrada: 3 4  1 1 0 0  0 0 0 1  1 0 0 1  ->  Saída: 3", "Input: 3 4  1 1 0 0  0 0 0 1  1 0 0 1  ->  Output: 3"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int linhas = ler();\n"
            "    int colunas = ler();\n"
            "    int agua = 0;\n"
            "    for (int i = 0; i < linhas * colunas; i++) agua += ler();\n"
            "    // Isto conta células com água. E poças?\n"
            "    printf(\"%d\\n\", agua);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int rows = ler();\n"
            "    int cols = ler();\n"
            "    int water = 0;\n"
            "    for (int i = 0; i < rows * cols; i++) water += ler();\n"
            "    // This counts cells with water. What about puddles?\n"
            "    printf(\"%d\\n\", water);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_puddles", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Poças no Porão", "Puddles in the Basement"},
            .brief = {
                "Leia linhas (até 4), colunas (até 5) e a planta do porão: 1 é água, 0 é seco. Células com água "
                "que se tocam por um lado são a mesma poça; na diagonal, não. Imprima quantas poças há.",
                "Read rows (up to 4), columns (up to 5) and the plan of the basement: 1 is water, 0 is dry. Cells"
                " with water that touch by a side are the same puddle; diagonally, they are not. Print how many "
                "puddles there are.",
            },
            .hint = {
                "Ao achar um 1, conte uma poça e seque-a inteira: uma função recursiva zera a célula e chama os "
                "quatro vizinhos.",
                "When you find a 1, count a puddle and dry all of it: a recursive function clears the cell and "
                "calls the four neighbors.",
            },
            .make = puddles_make, .expect = puddles_expect, .par = 340,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_BSEARCH | CTAG_ARRAYS, .complexity = "O(log n)",
        .example = {"Entrada: 6 2  7 9 12 1 2 5  ->  Saída: 4", "Input: 6 2  7 9 12 1 2 5  ->  Output: 4"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int alvo = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Procurar um por um funciona. E em O(log n)?\n"
            "    printf(\"%d\\n\", v[0] == alvo ? 0 : -1);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int target = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Looking one by one works. What about O(log n)?\n"
            "    printf(\"%d\\n\", v[0] == target ? 0 : -1);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_turned", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"A Fita Girada", "The Turned Tape"},
            .brief = {
                "Uma fita em ordem crescente, sem repetidos, foi cortada em um ponto e os pedaços trocaram de "
                "lugar. Leia n, o alvo e a fita. Imprima o índice do alvo, ou -1.",
                "A tape in ascending order, with no repeats, was cut at one point and the pieces swapped places. "
                "Read n, the target and the tape. Print the index of the target, or -1.",
            },
            .hint = {
                "Ao dividir no meio, ao menos uma das metades está em ordem. Veja se o alvo cabe nela; se não "
                "couber, vá para a outra.",
                "When you split in the middle, at least one of the halves is in order. See if the target fits in "
                "it; if not, go to the other.",
            },
            .make = turned_make, .expect = turned_expect, .par = 90,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_STACK | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 5  20 18 19 25 21  ->  Saída: 3 1 1 0 0", "Input: 5  20 18 19 25 21  ->  Output: 3 1 1 0 0"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    int espera[24] = {0};\n"
            "    // Quantos dias até um mais quente?\n"
            "    if (n > 1 && v[1] > v[0]) espera[0] = 1;\n"
            "    for (int i = 0; i < n; i++) printf(\"%d \", espera[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    int wait[24] = {0};\n"
            "    // How many days until a warmer one?\n"
            "    if (n > 1 && v[1] > v[0]) wait[0] = 1;\n"
            "    for (int i = 0; i < n; i++) printf(\"%d \", wait[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_warmer", .act = 0, .concept = CONCEPT_STRUCTURES,
            .title = {"Quando Esquenta?", "When Does It Warm Up?"},
            .brief = {
                "Leia n e a temperatura de n dias. Para cada dia, imprima quantos dias é preciso esperar até um "
                "mais quente, ou 0 se ele não vier.",
                "Read n and the temperature of n days. For each day, print how many days to wait until a warmer "
                "one, or 0 if it never comes.",
            },
            .hint = {
                "Empilhe os dias que ainda esperam. Um dia mais quente que o do topo responde por ele: desempilhe"
                " e guarde a diferença.",
                "Stack the days still waiting. A day warmer than the one on top answers for it: pop it and keep "
                "the difference.",
            },
            .make = warmer_make, .expect = warmer_expect, .par = 170,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_GRID, .complexity = "O(m * n)",
        .example = {"Entrada: 2 3  1 2 3  4 5 6  ->  Saída: 1 2 3 6 5 4", "Input: 2 3  1 2 3  4 5 6  ->  Output: 1 2 3 6 5 4"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int linhas = ler();\n"
            "    int colunas = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < linhas * colunas; i++) v[i] = ler();\n"
            "    // A célula (l, c) está em v[l * colunas + c]\n"
            "    for (int i = 0; i < linhas * colunas; i++) printf(\"%d \", v[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int rows = ler();\n"
            "    int cols = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < rows * cols; i++) v[i] = ler();\n"
            "    // Cell (r, c) is at v[r * cols + c]\n"
            "    for (int i = 0; i < rows * cols; i++) printf(\"%d \", v[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_spiral", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Ronda em Espiral", "Spiral Patrol"},
            .brief = {
                "Leia linhas (até 5), colunas (até 5) e as células de uma sala (no máximo 20). O rato começa no "
                "canto de cima, à esquerda, anda para a direita e gira para dentro, em espiral. Imprima o que ele"
                " vê.",
                "Read rows (up to 5), columns (up to 5) and the cells of a room (20 at most). The rat starts at "
                "the top left corner, walks right and turns inwards, in a spiral. Print what it sees.",
            },
            .hint = {
                "Guarde quatro limites: cima, baixo, esq e dir. Depois de percorrer um lado, aproxime o limite "
                "dele. Pare quando se cruzarem.",
                "Keep four limits: top, bottom, left and right. After walking a side, bring its limit closer. "
                "Stop when they cross.",
            },
            .make = spiral_make, .expect = spiral_expect, .par = 120,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_SORT | CTAG_GREEDY, .complexity = "O(n log n)",
        .example = {"Entrada: 3  8 10  1 4  3 6  ->  Saída: 1 6 8 10", "Input: 3  8 10  1 4  3 6  ->  Output: 1 6 8 10"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int inicio[12], fim[12];\n"
            "    for (int i = 0; i < n; i++) {\n"
            "        inicio[i] = ler();\n"
            "        fim[i] = ler();\n"
            "    }\n"
            "    // Ordene, junte e imprima\n"
            "    for (int i = 0; i < n; i++) printf(\"%d %d \", inicio[i], fim[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int start[12], end[12];\n"
            "    for (int i = 0; i < n; i++) {\n"
            "        start[i] = ler();\n"
            "        end[i] = ler();\n"
            "    }\n"
            "    // Sort, join and print\n"
            "    for (int i = 0; i < n; i++) printf(\"%d %d \", start[i], end[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_shifts", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Turnos que se Juntam", "Shifts That Join"},
            .brief = {
                "Leia n (até 11) e n turnos, cada um com início e fim, fora de ordem. Junte os que se encostam ou"
                " se cruzam: 1 a 4 e 4 a 6 viram 1 a 6. Imprima início e fim de cada turno que sobrou, em ordem.",
                "Read n (up to 11) and n shifts, each with a start and an end, in no order. Join the ones that "
                "touch or overlap: 1 to 4 and 4 to 6 become 1 to 6. Print the start and end of each shift left, "
                "in order.",
            },
            .hint = {
                "Ordene pelo início. Depois, cada turno ou começa até o fim do atual, e o estica se terminar "
                "depois, ou abre um novo.",
                "Sort by start. Then each shift either starts by the end of the current one, and stretches it if "
                "it ends later, or opens a new one.",
            },
            .make = shifts_make, .expect = shifts_expect, .par = 190,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_TWOPTR | CTAG_SORT, .complexity = "O(n^2)",
        .example = {"Entrada: 6  -1 0 1 2 -1 -4  ->  Saída: 2", "Input: 6  -1 0 1 2 -1 -4  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Conte os trios de valores que somam 0, sem repetir\n"
            "    printf(\"%d\\n\", v[0] * 0);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Count the triples of values that add up to 0, without repeats\n"
            "    printf(\"%d\\n\", v[0] * 0);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_three_zero", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Trios que se Anulam", "Triples That Cancel"},
            .brief = {
                "Leia n (até 16) e n inteiros. Conte os trios de posições diferentes que somam 0. Trios com os "
                "mesmos três valores contam uma vez só. Imprima a contagem.",
                "Read n (up to 16) and n integers. Count the triples of different positions that add up to 0. "
                "Triples with the same three values count only once. Print the count.",
            },
            .hint = {
                "Ordene. Fixe o primeiro e procure os outros dois com um ponteiro em cada ponta. Ao avançar, pule"
                " valores iguais ao anterior.",
                "Sort. Fix the first and look for the other two with a pointer at each end. When moving on, skip "
                "values equal to the one before.",
            },
            .make = three_zero_make, .expect = three_zero_expect, .par = 350,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_TWOPTR | CTAG_HASH, .complexity = "O(n)",
        .example = {"Entrada: 6  1 2 3 1 4 4  ->  Saída: 4", "Input: 6  1 2 3 1 4 4  ->  Output: 4"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Maior trecho seguido sem repetição\n"
            "    printf(\"%d\\n\", v[0] > 0);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Longest unbroken stretch with no repeats\n"
            "    printf(\"%d\\n\", v[0] > 0);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_no_repeat", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Sinal sem Eco", "Signal With No Echo"},
            .brief = {
                "Leia n e n códigos de 1 a 26. Imprima o tamanho do maior trecho seguido em que nenhum código se "
                "repete.",
                "Read n and n codes from 1 to 26. Print the length of the longest unbroken stretch in which no "
                "code repeats.",
            },
            .hint = {
                "Uma janela: guarde onde cada código apareceu por último. Se ele já está na janela, o começo pula"
                " para logo depois dele.",
                "A window: keep where each code was last seen. If it is already in the window, the start jumps to"
                " right after it.",
            },
            .make = no_repeat_make, .expect = no_repeat_expect, .par = 210,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_MATH | CTAG_BITWISE, .complexity = "O(log e)",
        .example = {"Entrada: 3 5 100  ->  Saída: 43", "Input: 3 5 100  ->  Output: 43"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int b = ler();\n"
            "    int e = ler();\n"
            "    int m = ler();\n"
            "    int r = 1;\n"
            "    // Calcule b elevado a e, sempre com o resto por m\n"
            "    if (e > 0) r = b % m;\n"
            "    printf(\"%d\\n\", r);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int b = ler();\n"
            "    int e = ler();\n"
            "    int m = ler();\n"
            "    int r = 1;\n"
            "    // Compute b to the power e, always keeping the remainder by m\n"
            "    if (e > 0) r = b % m;\n"
            "    printf(\"%d\\n\", r);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_powmod", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Potência Gigante", "Giant Power"},
            .brief = {
                "Leia a base b (0 a 1000), o expoente e (0 a 1000000) e o módulo m (2 a 10000). Imprima o resto "
                "de b elevado a e na divisão por m. Um laço de e voltas gasta passos demais.",
                "Read the base b (0 to 1000), the exponent e (0 to 1000000) and the modulus m (2 to 10000). Print"
                " the remainder of b to the power e divided by m. A loop of e rounds takes too many steps.",
            },
            .hint = {
                "Eleve ao quadrado: se e é ímpar, r = r * b % m; depois b = b * b % m e e /= 2. São cerca de 20 "
                "voltas, não um milhão.",
                "Square it: if e is odd, r = r * b % m; then b = b * b % m and e /= 2. That is about 20 rounds, "
                "not a million.",
            },
            .make = powmod_make, .expect = powmod_expect, .par = 130,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_ARRAYS | CTAG_TWOPTR, .complexity = "O(n)",
        .example = {"Entrada: 4  1 3 4 2  ->  Saída: 1 4 2 3", "Input: 4  1 3 4 2  ->  Output: 1 4 2 3"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Rearrume v para a próxima ordem\n"
            "    for (int i = 0; i < n; i++) printf(\"%d \", v[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Rearrange v into the next order\n"
            "    for (int i = 0; i < n; i++) printf(\"%d \", v[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_next_perm", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"A Próxima Senha", "The Next Password"},
            .brief = {
                "As senhas usam sempre os mesmos números, em ordem de dicionário: depois de 1 2 3 vem 1 3 2. Leia"
                " n e a senha atual e imprima a próxima. Depois da última, volte à primeira.",
                "The passwords always use the same numbers, in dictionary order: after 1 2 3 comes 1 3 2. Read n "
                "and the current password and print the next one. After the last, go back to the first.",
            },
            .hint = {
                "Do fim, ache o primeiro v[i] < v[i + 1]. Troque-o pelo último valor maior que ele e inverta tudo"
                " depois de i.",
                "From the end, find the first v[i] < v[i + 1]. Swap it with the last value larger than it and "
                "reverse all that comes after i.",
            },
            .make = next_perm_make, .expect = next_perm_expect, .par = 75,
        },
    },
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP, .complexity = "O(n * S)",
        .example = {"Entrada: 4  1 5 11 5  ->  Saída: 1", "Input: 4  1 5 11 5  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    int soma = 0;\n"
            "    for (int i = 0; i < n; i++) soma += v[i];\n"
            "    // Soma par ajuda, mas não basta\n"
            "    printf(\"%d\\n\", soma % 2 == 0);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    int sum = 0;\n"
            "    for (int i = 0; i < n; i++) sum += v[i];\n"
            "    // An even sum helps, but is not enough\n"
            "    printf(\"%d\\n\", sum % 2 == 0);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_halves", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Duas Cargas Iguais", "Two Equal Loads"},
            .brief = {
                "Leia n (até 14) e o peso de n caixas (1 a 15). Dá para dividir todas em dois carrinhos com o "
                "mesmo peso? Imprima 1 ou 0.",
                "Read n (up to 14) and the weight of n boxes (1 to 15). Can all of them be split into two carts "
                "of equal weight? Print 1 or 0.",
            },
            .hint = {
                "Se a soma é ímpar, não dá. Senão, marque quais somas são possíveis: para cada caixa, de metade "
                "até o peso dela, descendo.",
                "If the sum is odd, it cannot be done. Otherwise, mark which sums are possible: for each box, "
                "from half down to its weight.",
            },
            .make = halves_make, .expect = halves_expect, .par = 400,
        },
    },
};
