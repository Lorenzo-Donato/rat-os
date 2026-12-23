/* The medium problems of the Competitive Catalog. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/catalog.h"
#include "core/catalog_parts.h"

/* --- 9. Container With Most Water (Medium) ----------------------------------- */
static void water_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {7, 1, 8, 6, 2, 5, 4, 8}},
        {3, {2, 1, 1}},
        {6, {5, 4, 3, 2, 1, 4}},
        {5, {4, 1, 2, 1, 9}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 18), 0, 30);
    }
}

static void water_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int l = 0, r = n - 1, best = 0;
    while (l < r) {
        int hl = in->v[1 + l], hr = in->v[1 + r];
        int h = hl < hr ? hl : hr;
        int area = h * (r - l);
        if (area > best) best = area;
        if (hl < hr) l++; else r--;
    }
    snprintf(out, size, "%d\n", best);
}

/* --- 10. Product of Array Except Self (Medium) ------------------------------- */
static void prod_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 1, 2, 3, 4}},
        {6, {5, -1, 1, 0, -3, 3}},
        {4, {3, 0, 0, 5}},
        {3, {2, 3, -2}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 9);
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, -4, 5));
    }
}

static void prod_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int32_t res[24];
    for (int a = 0; a < n; a++) {
        int32_t p = 1;
        for (int b = 0; b < n; b++) {
            if (b != a) p *= in->v[1 + b];
        }
        res[a] = p;
    }
    case_print(res, n, out, size);
}

/* --- 11. House Robber (Medium) ----------------------------------------------- */
static void robber_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 1, 2, 3, 1}},
        {6, {5, 2, 7, 9, 3, 1}},
        {5, {4, 2, 1, 1, 2}},
        {2, {1, 8}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 18), 0, 40);
    }
}

static void robber_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int prev2 = 0, prev1 = 0;
    for (int k = 0; k < n; k++) {
        int take = prev2 + in->v[1 + k];
        int cur = take > prev1 ? take : prev1;
        prev2 = prev1;
        prev1 = cur;
    }
    snprintf(out, size, "%d\n", prev1);
}

/* --- 12. Coin Change (Medium) ------------------------------------------------ */
static void coins_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {3, 11, 1, 2, 5}},
        {3, {1, 3, 2}},
        {3, {1, 0, 1}},
        {5, {3, 6, 1, 3, 4}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 5);
        int amount = case_pick(rng, 1, 45);
        case_add(in, n);
        case_add(in, amount);
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, 1, 12));
    }
}

static void coins_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], amount = in->v[1];
    int dp[64];
    for (int a = 0; a <= amount; a++) dp[a] = 999999;
    dp[0] = 0;
    for (int a = 1; a <= amount; a++) {
        for (int k = 0; k < n; k++) {
            int c = in->v[2 + k];
            if (c <= a && dp[a - c] + 1 < dp[a]) dp[a] = dp[a - c] + 1;
        }
    }
    snprintf(out, size, "%d\n", dp[amount] >= 999999 ? -1 : dp[amount]);
}

/* --- 13. Longest Increasing Subsequence (Medium) ----------------------------- */
static void lis_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 10, 9, 2, 5, 3, 7}},
        {7, {6, 0, 1, 0, 3, 2, 3}},
        {5, {4, 7, 7, 7, 7}},
        {2, {1, 4}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 16), -10, 30);
    }
}

static void lis_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int dp[24], best = 0;
    for (int a = 0; a < n; a++) {
        dp[a] = 1;
        for (int b = 0; b < a; b++) {
            if (in->v[1 + b] < in->v[1 + a] && dp[b] + 1 > dp[a]) dp[a] = dp[b] + 1;
        }
        if (dp[a] > best) best = dp[a];
    }
    snprintf(out, size, "%d\n", best);
}

/* --- 14. Jump Game (Medium) -------------------------------------------------- */
static void jump_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 2, 3, 1, 1, 4}},
        {6, {5, 3, 2, 1, 0, 4}},
        {2, {1, 0}},
        {5, {4, 2, 0, 0, 1}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 16);
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, 0, 3));
    }
}

static void jump_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], reach = 0;
    for (int k = 0; k < n; k++) {
        if (k > reach) {
            snprintf(out, size, "0\n");
            return;
        }
        if (k + in->v[1 + k] > reach) reach = k + in->v[1 + k];
    }
    snprintf(out, size, "1\n");
}

/* --- 15. Subarray Sum Equals K (Medium) -------------------------------------- */
static void subk_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {3, 2, 1, 1, 1}},
        {5, {3, 3, 1, 2, 3}},
        {6, {4, 0, 1, -1, 1, -1}},
        {4, {2, 5, 1, 2}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 16);
        int target = case_pick(rng, -5, 12);
        case_add(in, n);
        case_add(in, target);
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, -4, 6));
    }
}

static void subk_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], target = in->v[1], ans = 0;
    for (int a = 0; a < n; a++) {
        int sum = 0;
        for (int b = a; b < n; b++) {
            sum += in->v[2 + b];
            if (sum == target) ans++;
        }
    }
    snprintf(out, size, "%d\n", ans);
}

/* --- 16. Unique Paths (Medium) ----------------------------------------------- */
static void paths_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {3, 7}}, {2, {3, 2}}, {2, {1, 5}}, {2, {4, 4}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 10));
        case_add(in, case_pick(rng, 1, 10));
    }
}

static void paths_expect(const MissionInput *in, char *out, size_t size)
{
    int m = in->v[0], n = in->v[1];
    int dp[16][16];
    for (int r = 0; r < m; r++) {
        for (int c = 0; c < n; c++) {
            dp[r][c] = (r == 0 || c == 0) ? 1 : dp[r - 1][c] + dp[r][c - 1];
        }
    }
    snprintf(out, size, "%d\n", dp[m - 1][n - 1]);
}

const CatalogProblem catalog_medium[CATALOG_MEDIUM] = {
    /* 9. Container With Most Water (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_TWOPTR | CTAG_GREEDY, .complexity = "O(n)",
        .example = {"Entrada: 7  1 8 6 2 5 4 8  ->  Saída: 40", "Input: 7  1 8 6 2 5 4 8  ->  Output: 40"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int alturas[24];\n    for (int i = 0; i < n; i++) alturas[i] = ler();\n    // Maior área min(alturas[esq], alturas[dir]) * (dir - esq)\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int heights[24];\n    for (int i = 0; i < n; i++) heights[i] = ler();\n    // Max area min(heights[left], heights[right]) * (right - left)\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_water", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Recipiente com Mais Água", "Container With Most Water"},
            .brief = {
                "Leia n e as alturas h[0..n-1] de barras verticais. Encontre duas barras que retenham a maior área de água possível.",
                "Read n and heights h[0..n-1] of vertical lines. Find two lines that together hold the largest area of water.",
            },
            .hint = {
                "Dois ponteiros nas pontas (esq=0, dir=n-1): avance sempre o lado mais baixo!",
                "Two pointers from both ends (left=0, right=n-1): always advance the shorter wall!",
            },
            .make = water_make, .expect = water_expect, .par = 260,
        },
    },
    /* 10. Product Except Self (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_PREFIX | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 4  1 2 3 4  ->  Saída: 24 12 8 6", "Input: 4  1 2 3 4  ->  Output: 24 12 8 6"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int nums[24], saida[24];\n    for (int i = 0; i < n; i++) { nums[i] = ler(); saida[i] = 1; }\n    // Produto de todos exceto nums[i] (cuidado com zeros!)\n    for (int i = 0; i < n; i++) printf(\"%d \", saida[i]);\n    printf(\"\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int nums[24], out[24];\n    for (int i = 0; i < n; i++) { nums[i] = ler(); out[i] = 1; }\n    // Product of all elements except nums[i] (watch out for zeroes!)\n    for (int i = 0; i < n; i++) printf(\"%d \", out[i]);\n    printf(\"\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_prod_except", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Produto Exceto Si Mesmo", "Product of Array Except Self"},
            .brief = {
                "Leia n e n inteiros. Para cada posição i, imprima o produto de todos os outros elementos sem usar divisão.",
                "Read n and n integers. For each index i, print the product of every other element without using division.",
            },
            .hint = {
                "Passe da esquerda para a direita guardando o produto prefixo, depois da direita para a esquerda multiplicando pelo sufixo.",
                "Sweep left-to-right storing prefix products, then right-to-left multiplying by suffix products.",
            },
            .make = prod_make, .expect = prod_expect, .par = 260,
        },
    },
    /* 11. House Robber (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP, .complexity = "O(n)",
        .example = {"Entrada: 5  2 7 9 3 1  ->  Saída: 12", "Input: 5  2 7 9 3 1  ->  Output: 12"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int casas[24];\n    for (int i = 0; i < n; i++) casas[i] = ler();\n    // Soma máxima sem escolher duas casas vizinhas\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int houses[24];\n    for (int i = 0; i < n; i++) houses[i] = ler();\n    // Maximum sum without picking two adjacent houses\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_robber", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Assalto às Casas", "House Robber"},
            .brief = {
                "Leia n e os valores de n casas em fila. Calcule a soma máxima sem escolher duas posições adjacentes.",
                "Read n and values of n houses in a row. Compute the maximum sum without choosing two adjacent positions.",
            },
            .hint = {
                "dp[i] = max(dp[i-1], dp[i-2] + casas[i]). Bastam duas variáveis (anterior1 e anterior2)!",
                "dp[i] = max(dp[i-1], dp[i-2] + houses[i]). Only two variables (prev1 and prev2) are needed!",
            },
            .make = robber_make, .expect = robber_expect, .par = 220,
        },
    },
    /* 12. Coin Change (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP, .complexity = "O(n * alvo)",
        .example = {"Entrada: 3 11  1 2 5  ->  Saída: 3", "Input: 3 11  1 2 5  ->  Output: 3"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int qtd = ler();\n    int valor = ler();\n    int moedas[16];\n    for (int i = 0; i < qtd; i++) moedas[i] = ler();\n    // Mínimo de moedas para formar 'valor', ou -1 se impossível\n    printf(\"-1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int count = ler();\n    int amount = ler();\n    int coins[16];\n    for (int i = 0; i < count; i++) coins[i] = ler();\n    // Fewest coins to make 'amount', or -1 if impossible\n    printf(\"-1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_coins", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Troco Mínimo", "Coin Change"},
            .brief = {
                "Leia qtd de tipos de moeda, o valor desejado (<= 50) e as moedas disponíveis (estoque infinito). Imprima o menor número de moedas ou -1.",
                "Read number of coin types, target amount (<= 50), and coin values (unlimited supply). Print the minimum coin count or -1.",
            },
            .hint = {
                "DP bottom-up: dp[0]=0, demais=9999. Para cada a de 1..valor e cada moeda c <= a: dp[a] = min(dp[a], dp[a-c]+1).",
                "Bottom-up DP: dp[0]=0, rest=9999. For each a in 1..amount and coin c <= a: dp[a] = min(dp[a], dp[a-c]+1).",
            },
            .make = coins_make, .expect = coins_expect, .par = 1200,
        },
    },
    /* 13. Longest Increasing Subsequence (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP | CTAG_BSEARCH, .complexity = "O(n^2) / O(n log n)",
        .example = {"Entrada: 6  10 9 2 5 3 7  ->  Saída: 3", "Input: 6  10 9 2 5 3 7  ->  Output: 3"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int seq[24];\n    for (int i = 0; i < n; i++) seq[i] = ler();\n    // Comprimento da maior subsequência estritamente crescente\n    printf(\"1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int seq[24];\n    for (int i = 0; i < n; i++) seq[i] = ler();\n    // Length of the longest strictly increasing subsequence\n    printf(\"1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_lis", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Maior Subsequência Crescente", "Longest Increasing Subsequence"},
            .brief = {
                "Leia n e n inteiros. Calcule o comprimento da maior subsequência (não precisa ser contígua) estritamente crescente.",
                "Read n and n integers. Compute the length of the longest strictly increasing subsequence (not necessarily contiguous).",
            },
            .hint = {
                "dp[i] = 1 + max(dp[j]) para todo j < i com seq[j] < seq[i]. Ou use vetor 'caudas' com busca binária!",
                "dp[i] = 1 + max(dp[j]) over all j < i with seq[j] < seq[i]. Or use a tails array with binary search!",
            },
            .make = lis_make, .expect = lis_expect, .par = 650,
        },
    },
    /* 14. Jump Game (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_GREEDY | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 5  2 3 1 1 4  ->  Saída: 1", "Input: 5  2 3 1 1 4  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int saltos[24];\n    for (int i = 0; i < n; i++) saltos[i] = ler();\n    // Imprima 1 se dá para alcançar o índice n - 1, senão 0\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int jumps[24];\n    for (int i = 0; i < n; i++) jumps[i] = ler();\n    // Print 1 if index n - 1 is reachable, otherwise 0\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_jump", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Jogo dos Saltos", "Jump Game"},
            .brief = {
                "Leia n e n inteiros onde saltos[i] é o alcance máximo a partir de i. Começando em 0, imprima 1 se é possível alcançar n-1, ou 0.",
                "Read n and n integers where jumps[i] is the max jump length from i. Starting at 0, print 1 if index n-1 is reachable, else 0.",
            },
            .hint = {
                "Mantenha o maior índice alcançável 'alcance'. Se i > alcance, pare com 0; senão atualize alcance = max(alcance, i + saltos[i]).",
                "Track the farthest reachable index 'reach'. If i > reach, return 0; else update reach = max(reach, i + jumps[i]).",
            },
            .make = jump_make, .expect = jump_expect, .par = 220,
        },
    },
    /* 15. Subarray Sum Equals K (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_PREFIX | CTAG_ARRAYS, .complexity = "O(n) / O(n^2)",
        .example = {"Entrada: 3 2  1 1 1  ->  Saída: 2", "Input: 3 2  1 1 1  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int alvo = ler();\n    int vetor[24];\n    for (int i = 0; i < n; i++) vetor[i] = ler();\n    // Quantos subvetores contíguos têm soma exatamente igual a alvo\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int target = ler();\n    int nums[24];\n    for (int i = 0; i < n; i++) nums[i] = ler();\n    // Count contiguous subarrays whose sum equals target\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_subarray_k", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Subvetores com Soma K", "Subarray Sum Equals K"},
            .brief = {
                "Leia n, alvo k e n inteiros (podem ser negativos). Conte quantos subvetores contíguos têm soma igual a k.",
                "Read n, target k, and n integers (may be negative). Count how many contiguous subarrays sum to k.",
            },
            .hint = {
                "Somas prefixas: soma(a..b) == prefixo[b+1] - prefixo[a]. Conte quantas vezes (soma_atual - alvo) já apareceu!",
                "Prefix sums: sum(a..b) == prefix[b+1] - prefix[a]. Count how many times (cur_sum - target) occurred earlier!",
            },
            .make = subk_make, .expect = subk_expect, .par = 650,
        },
    },
    /* 16. Unique Paths (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP | CTAG_MATH, .complexity = "O(m * n)",
        .example = {"Entrada: 3 7  ->  Saída: 28", "Input: 3 7  ->  Output: 28"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int linhas = ler();\n    int colunas = ler();\n    // Caminhos de (0,0) até (linhas-1, colunas-1) indo só para baixo ou direita\n    printf(\"1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int rows = ler();\n    int cols = ler();\n    // Paths from (0,0) to (rows-1, cols-1) moving only down or right\n    printf(\"1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_unique_paths", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Caminhos na Grade", "Unique Paths"},
            .brief = {
                "Leia linhas (m) e colunas (n), ambos <= 10. Quantos caminhos distintos existem de (0,0) até (m-1,n-1) movendo-se apenas para direita ou para baixo?",
                "Read rows (m) and cols (n), both <= 10. How many distinct paths exist from (0,0) to (m-1,n-1) moving only right or down?",
            },
            .hint = {
                "Na primeira linha e primeira coluna há 1 caminho; nas demais, dp[r][c] = dp[r-1][c] + dp[r][c-1].",
                "First row and column have 1 path; everywhere else dp[r][c] = dp[r-1][c] + dp[r][c-1].",
            },
            .make = paths_make, .expect = paths_expect, .par = 450,
        },
    },
};
