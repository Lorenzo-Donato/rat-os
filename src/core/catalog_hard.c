/* The hard problems of the Competitive Catalog. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/catalog.h"
#include "core/catalog_parts.h"

/* --- 17. Trapping Rain Water (Hard) ------------------------------------------ */
static void trap_rain_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 4, 2, 0, 3, 2, 5}},
        {8, {7, 0, 1, 0, 2, 1, 0, 1}},
        {4, {3, 2, 0, 2}},
        {4, {3, 1, 2, 3}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 3, 18), 0, 15);
    }
}

static void trap_rain_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int l = 0, r = n - 1, lmax = 0, rmax = 0, water = 0;
    while (l < r) {
        int hl = in->v[1 + l], hr = in->v[1 + r];
        if (hl < hr) {
            if (hl >= lmax) lmax = hl; else water += lmax - hl;
            l++;
        } else {
            if (hr >= rmax) rmax = hr; else water += rmax - hr;
            r--;
        }
    }
    snprintf(out, size, "%d\n", water);
}

/* --- 18. Edit Distance / Levenshtein (Hard) ---------------------------------- */
/* Two integer sequences: lenA, lenB, A[0..lenA-1], B[0..lenB-1] */
static void edit_dist_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {3, 2, 1, 2, 3, 1, 3}},
        {8, {3, 3, 1, 2, 3, 3, 2, 1}},
        {5, {0, 3, 4, 5, 6}},
        {6, {2, 2, 7, 8, 7, 8}},
    };
    if (!FIXED(cases, i, in)) {
        int la = case_pick(rng, 0, 9);
        int lb = case_pick(rng, 0, 9);
        case_add(in, la);
        case_add(in, lb);
        for (int k = 0; k < la; k++) case_add(in, case_pick(rng, 1, 5));
        for (int k = 0; k < lb; k++) case_add(in, case_pick(rng, 1, 5));
    }
}

static void edit_dist_expect(const MissionInput *in, char *out, size_t size)
{
    int la = in->v[0], lb = in->v[1];
    int dp[16][16];
    for (int a = 0; a <= la; a++) dp[a][0] = a;
    for (int b = 0; b <= lb; b++) dp[0][b] = b;
    for (int a = 1; a <= la; a++) {
        for (int b = 1; b <= lb; b++) {
            if (in->v[2 + a - 1] == in->v[2 + la + b - 1]) {
                dp[a][b] = dp[a - 1][b - 1];
            } else {
                int m = dp[a - 1][b] < dp[a][b - 1] ? dp[a - 1][b] : dp[a][b - 1];
                if (dp[a - 1][b - 1] < m) m = dp[a - 1][b - 1];
                dp[a][b] = 1 + m;
            }
        }
    }
    snprintf(out, size, "%d\n", dp[la][lb]);
}

/* --- 19. Jump Game II / Minimum Jumps (Hard) --------------------------------- */
static void min_jump_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 2, 3, 1, 1, 4}},
        {6, {5, 2, 3, 0, 1, 4}},
        {2, {1, 0}},
        {7, {6, 1, 2, 1, 1, 1, 1}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 16);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            /* always >= 1 except last so end is guaranteed reachable */
            case_add(in, k == n - 1 ? 0 : case_pick(rng, 1, 4));
        }
    }
}

static void min_jump_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int jumps = 0, cur_end = 0, farthest = 0;
    for (int k = 0; k < n - 1; k++) {
        if (k + in->v[1 + k] > farthest) farthest = k + in->v[1 + k];
        if (k == cur_end) {
            jumps++;
            cur_end = farthest;
        }
    }
    snprintf(out, size, "%d\n", jumps);
}

/* --- 20. 0/1 Knapsack (Hard) ------------------------------------------------- */
/* Input: n, cap, w[0], v[0], w[1], v[1], ... (max n=10 -> 2 + 20 = 22 ints) */
static void knapsack_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {3, 5, 1, 6, 2, 10, 3, 12}},
        {8, {3, 4, 4, 20, 2, 12, 2, 12}},
        {6, {2, 3, 5, 10, 4, 8}},
        {4, {1, 5, 3, 9}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 9);
        int cap = case_pick(rng, 4, 24);
        case_add(in, n);
        case_add(in, cap);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 1, 10));
            case_add(in, case_pick(rng, 2, 30));
        }
    }
}

static void knapsack_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], cap = in->v[1];
    int dp[32] = {0};
    for (int k = 0; k < n; k++) {
        int w = in->v[2 + 2 * k];
        int val = in->v[2 + 2 * k + 1];
        for (int c = cap; c >= w; c--) {
            if (dp[c - w] + val > dp[c]) dp[c] = dp[c - w] + val;
        }
    }
    snprintf(out, size, "%d\n", dp[cap]);
}

const CatalogProblem catalog_hard[CATALOG_HARD] = {
    /* 17. Trapping Rain Water (Hard) */
    {
        .diff = CAT_HARD, .tags = CTAG_TWOPTR | CTAG_STACK, .complexity = "O(n)",
        .example = {"Entrada: 6  4 2 0 3 2 5  ->  Saída: 9", "Input: 6  4 2 0 3 2 5  ->  Output: 9"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int barras[24];\n    for (int i = 0; i < n; i++) barras[i] = ler();\n    // Total de unidades de água retidas entre as barras\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int height[24];\n    for (int i = 0; i < n; i++) height[i] = ler();\n    // Total units of rain water trapped between bars\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_trap_rain", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Água da Chuva", "Trapping Rain Water"},
            .brief = {
                "Leia n e n alturas não-negativas de um mapa de elevação. Calcule quanta água fica retida após a chuva.",
                "Read n and n non-negative heights of an elevation map. Compute how much rain water is trapped.",
            },
            .hint = {
                "Na posição i, a água é min(max_esq[i], max_dir[i]) - h[i]. Com dois ponteiros (esq, dir, max_esq, max_dir), resolve em O(n) e O(1) de espaço!",
                "At index i, water is min(max_left[i], max_right[i]) - h[i]. Two pointers (left, right, max_l, max_r) solve it in O(n) time and O(1) space!",
            },
            .make = trap_rain_make, .expect = trap_rain_expect, .par = 320,
        },
    },
    /* 18. Edit Distance (Hard) */
    {
        .diff = CAT_HARD, .tags = CTAG_DP, .complexity = "O(la * lb)",
        .example = {"Entrada: 3 2  1 2 3  1 3  ->  Saída: 1", "Input: 3 2  1 2 3  1 3  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int tam_a = ler(), tam_b = ler();\n    int seq_a[16], seq_b[16];\n    for (int i = 0; i < tam_a; i++) seq_a[i] = ler();\n    for (int i = 0; i < tam_b; i++) seq_b[i] = ler();\n    // Mínimo de inserções, remoções ou substituições para transformar seq_a em seq_b\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int len_a = ler(), len_b = ler();\n    int seq_a[16], seq_b[16];\n    for (int i = 0; i < len_a; i++) seq_a[i] = ler();\n    for (int i = 0; i < len_b; i++) seq_b[i] = ler();\n    // Minimum insertions, deletions, or substitutions to turn seq_a into seq_b\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_edit_dist", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Distância de Edição", "Edit Distance (Levenshtein)"},
            .brief = {
                "Leia tam_a, tam_b (<= 10) e duas sequências de códigos. Imprima o número mínimo de inserções, remoções ou substituições para igualá-las.",
                "Read len_a, len_b (<= 10) and two code sequences. Print the minimum insertions, deletions, or substitutions to turn A into B.",
            },
            .hint = {
                "Tabela dp[a][b]: se iguais, dp[a-1][b-1]; senão 1 + min(dp[a-1][b], dp[a][b-1], dp[a-1][b-1]).",
                "Table dp[a][b]: if equal, dp[a-1][b-1]; else 1 + min(dp[a-1][b], dp[a][b-1], dp[a-1][b-1]).",
            },
            .make = edit_dist_make, .expect = edit_dist_expect, .par = 1100,
        },
    },
    /* 19. Jump Game II (Hard) */
    {
        .diff = CAT_HARD, .tags = CTAG_GREEDY | CTAG_DP, .complexity = "O(n)",
        .example = {"Entrada: 5  2 3 1 1 4  ->  Saída: 2", "Input: 5  2 3 1 1 4  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int saltos[24];\n    for (int i = 0; i < n; i++) saltos[i] = ler();\n    // Menor número de saltos para chegar ao índice n - 1\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int jumps[24];\n    for (int i = 0; i < n; i++) jumps[i] = ler();\n    // Minimum number of jumps to reach index n - 1\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_min_jump", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Saltos Mínimos", "Jump Game II"},
            .brief = {
                "Leia n e n alcances de salto (o final é sempre alcançável). Imprima o número mínimo de saltos para ir do índice 0 até n - 1.",
                "Read n and n jump lengths (the end is always reachable). Print the minimum number of jumps from index 0 to n - 1.",
            },
            .hint = {
                "BFS implícita / Guloso: acompanhe 'fim_atual' e 'mais_longe'. Quando i == fim_atual (i < n-1), incremente saltos e defina fim_atual = mais_longe.",
                "Implicit BFS / Greedy: track 'cur_end' and 'farthest'. When i == cur_end (i < n-1), increment jumps and set cur_end = farthest.",
            },
            .make = min_jump_make, .expect = min_jump_expect, .par = 260,
        },
    },
    /* 20. 0/1 Knapsack (Hard) */
    {
        .diff = CAT_HARD, .tags = CTAG_DP, .complexity = "O(n * W)",
        .example = {"Entrada: 3 5  (1,6) (2,10) (3,12)  ->  Saída: 22", "Input: 3 5  (1,6) (2,10) (3,12)  ->  Output: 22"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int capacidade = ler();\n    int peso[12], valor[12];\n    for (int i = 0; i < n; i++) {\n        peso[i] = ler();\n        valor[i] = ler();\n    }\n    // Valor máximo levando cada item no máximo uma vez (peso total <= capacidade)\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int capacity = ler();\n    int weight[12], value[12];\n    for (int i = 0; i < n; i++) {\n        weight[i] = ler();\n        value[i] = ler();\n    }\n    // Maximum value taking each item at most once (total weight <= capacity)\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_knapsack", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Mochila 0/1", "0/1 Knapsack"},
            .brief = {
                "Leia n (<= 10), capacidade W (<= 24) e n pares (peso, valor). Cada item pode ser usado 0 ou 1 vez. Imprima o valor máximo transportável.",
                "Read n (<= 10), capacity W (<= 24), and n pairs (weight, value). Each item can be used 0 or 1 times. Print the maximum value.",
            },
            .hint = {
                "DP 1D decrescente: para cada item (p, v), percorra c = capacidade até p descendo: dp[c] = max(dp[c], dp[c-p] + v).",
                "1D reverse DP: for each item (w, v), iterate c = capacity down to w: dp[c] = max(dp[c], dp[c-w] + v).",
            },
            .make = knapsack_make, .expect = knapsack_expect, .par = 950,
        },
    },
};
