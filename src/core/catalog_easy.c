/* The easy problems of the Competitive Catalog. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/catalog.h"
#include "core/catalog_parts.h"

/* 20 Classic Competitive Programming Problems:
 *   8 Easy (40%) · 8 Medium (40%) · 4 Hard (20%)
 * Every input fits cleanly in MISSION_INPUTS (24) and runs deterministically
 * inside RatVM via ler() / printf(). */

/* --- 1. Two Sum (Easy) ------------------------------------------------------- */
static void two_sum_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {4, 9, 2, 7, 11, 15}},
        {5, {3, 6, 3, 2, 4}},
        {4, {2, 6, 3, 3}},
        {5, {3, 10, 1, 2, 3}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 3, 14);
        int32_t a[16];
        for (int k = 0; k < n; k++) a[k] = case_pick(rng, -20, 40);
        int target;
        if (i % 4 == 3) {
            target = 999;
        } else {
            int p = case_pick(rng, 0, n - 2);
            int q = case_pick(rng, p + 1, n - 1);
            target = a[p] + a[q];
        }
        case_add(in, n);
        case_add(in, target);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void two_sum_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], target = in->v[1];
    for (int a = 0; a < n; a++) {
        for (int b = a + 1; b < n; b++) {
            if (in->v[2 + a] + in->v[2 + b] == target) {
                snprintf(out, size, "%d %d\n", a, b);
                return;
            }
        }
    }
    snprintf(out, size, "-1 -1\n");
}

/* Several pairs may add up to the target; the brief asks for one of them.
 * A program that remembers what it has seen finds another than the one
 * that tries every pair in order, and both are right. */
static bool two_sum_accepts(const MissionInput *in, const char *got)
{
    int n = in->v[0], target = in->v[1];
    int a = 0, b = 0, used = 0;
    if (sscanf(got, "%d %d %n", &a, &b, &used) != 2 || got[used] != 0) return false;
    return a >= 0 && a < b && b < n && in->v[2 + a] + in->v[2 + b] == target;
}

/* --- 2. Best Time to Buy & Sell Stock (Easy) --------------------------------- */
static void stock_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 7, 1, 5, 3, 6, 4}},
        {6, {5, 7, 6, 4, 3, 1}},
        {3, {2, 1, 9}},
        {2, {1, 5}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 18), 1, 80);
    }
}

static void stock_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int best = 0, low = in->v[1];
    for (int k = 1; k < n; k++) {
        int p = in->v[1 + k];
        if (p - low > best) best = p - low;
        if (p < low) low = p;
    }
    snprintf(out, size, "%d\n", best);
}

/* --- 3. Valid Parentheses (Easy) --------------------------------------------- */
/* Tokens: 1='(', -1=')', 2='[', -2=']', 3='{', -3='}' */
static void parens_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 1, 2, -2, 3, -3, -1}},
        {5, {4, 1, 2, -1, -2}},
        {3, {2, -1, 1}},
        {1, {0}},
    };
    if (!FIXED(cases, i, in)) {
        int pairs = case_pick(rng, 1, 8);
        int32_t seq[20];
        int stk[20], top = 0, len = 0;
        if (i % 2 == 0) {
            /* generate valid balanced sequence */
            int open_left = pairs;
            while (open_left > 0 || top > 0) {
                if (top == 0 || (open_left > 0 && case_pick(rng, 0, 1) == 0)) {
                    int t = case_pick(rng, 1, 3);
                    stk[top++] = t;
                    seq[len++] = t;
                    open_left--;
                } else {
                    seq[len++] = -stk[--top];
                }
            }
        } else {
            len = pairs * 2;
            for (int k = 0; k < len; k++) {
                int t = case_pick(rng, 1, 3);
                seq[k] = case_pick(rng, 0, 1) ? t : -t;
            }
        }
        case_add(in, len);
        for (int k = 0; k < len; k++) case_add(in, seq[k]);
    }
}

static void parens_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int stk[24], top = 0;
    for (int k = 0; k < n; k++) {
        int t = in->v[1 + k];
        if (t > 0) {
            stk[top++] = t;
        } else {
            if (top == 0 || stk[top - 1] != -t) {
                snprintf(out, size, "0\n");
                return;
            }
            top--;
        }
    }
    snprintf(out, size, "%d\n", top == 0 ? 1 : 0);
}

/* --- 4. Binary Search (Easy) ------------------------------------------------- */
static void bsearch_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {6, 9, -1, 0, 3, 5, 9, 12}},
        {8, {6, 2, -1, 0, 3, 5, 9, 12}},
        {3, {1, 5, 5}},
        {3, {1, 4, 5}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 18);
        int32_t a[20];
        a[0] = case_pick(rng, -20, 0);
        for (int k = 1; k < n; k++) a[k] = a[k - 1] + case_pick(rng, 1, 7);
        int target = (i % 3 == 0) ? a[case_pick(rng, 0, n - 1)] + 1 : a[case_pick(rng, 0, n - 1)];
        case_add(in, n);
        case_add(in, target);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void bsearch_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], target = in->v[1];
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (in->v[2 + mid] == target) {
            snprintf(out, size, "%d\n", mid);
            return;
        }
        if (in->v[2 + mid] < target) lo = mid + 1;
        else hi = mid - 1;
    }
    snprintf(out, size, "-1\n");
}

/* --- 5. Maximum Subarray / Kadane (Easy) ------------------------------------- */
static void kadane_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, -2, 1, -3, 4, -1, 2}},
        {4, {3, -5, -2, -8}},
        {6, {5, 5, 4, -1, 7, 8}},
        {2, {1, -3}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 18), -20, 20);
    }
}

static void kadane_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int cur = in->v[1], best = in->v[1];
    for (int k = 1; k < n; k++) {
        int x = in->v[1 + k];
        cur = cur + x > x ? cur + x : x;
        if (cur > best) best = cur;
    }
    snprintf(out, size, "%d\n", best);
}

/* --- 6. Single Number / XOR (Easy) ------------------------------------------- */
static bool holds(const int32_t *a, int n, int32_t value)
{
    for (int k = 0; k < n; k++) {
        if (a[k] == value) return true;
    }
    return false;
}

static void single_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {3, 2, 2, 1}},
        {6, {5, 4, 1, 2, 1, 2}},
        {2, {1, 9}},
        {6, {5, -3, 7, -3, 9, 7}},
    };
    if (!FIXED(cases, i, in)) {
        int pairs = case_pick(rng, 1, 8);
        int n = pairs * 2 + 1;
        int32_t a[20];
        int unique = case_pick(rng, -50, 50);
        a[0] = unique;
        for (int k = 0; k < pairs; k++) {
            /* the brief promises exactly two of each: the next free value */
            int v = case_pick(rng, -50, 50);
            while (holds(a, 1 + 2 * k, v)) v++;
            a[1 + 2 * k] = v;
            a[2 + 2 * k] = v;
        }
        for (int k = n - 1; k > 0; k--) {
            int j = case_pick(rng, 0, k);
            int32_t t = a[k]; a[k] = a[j]; a[j] = t;
        }
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void single_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], x = 0;
    for (int k = 0; k < n; k++) x ^= in->v[1 + k];
    snprintf(out, size, "%d\n", x);
}

/* --- 7. Climbing Stairs (Easy) ----------------------------------------------- */
static void stairs_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {1}}, {1, {2}}, {1, {3}}, {1, {5}}, {1, {10}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 30));
    }
}

static void stairs_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int a = 1, b = 1;
    for (int k = 2; k <= n; k++) {
        int c = a + b;
        a = b;
        b = c;
    }
    snprintf(out, size, "%d\n", b);
}

/* --- 8. Move Zeroes (Easy) --------------------------------------------------- */
static void move_zeros_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 0, 1, 0, 3, 12}},
        {2, {1, 0}},
        {5, {4, 0, 0, 2, 0}},
        {4, {3, 4, 5, 6}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 16);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 0, 2) == 0 ? 0 : case_pick(rng, -9, 20));
        }
    }
}

static void move_zeros_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int32_t res[24];
    int pos = 0;
    for (int k = 0; k < n; k++) {
        if (in->v[1 + k] != 0) res[pos++] = in->v[1 + k];
    }
    while (pos < n) res[pos++] = 0;
    case_print(res, n, out, size);
}

/* --- Problem Catalog Table (8 Easy, 8 Medium, 4 Hard) ------------------------ */

const CatalogProblem catalog_easy[CATALOG_EASY] = {
    /* 1. Two Sum */
    {
        .diff = CAT_EASY, .tags = CTAG_ARRAYS | CTAG_HASH, .complexity = "O(n) / O(n^2)",
        .example = {"Entrada: 4 9  2 7 11 15  ->  Saída: 0 1", "Input: 4 9  2 7 11 15  ->  Output: 0 1"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int alvo = ler();\n    int numeros[24];\n    for (int i = 0; i < n; i++) numeros[i] = ler();\n    // Imprima i j (i < j) com numeros[i] + numeros[j] == alvo, ou -1 -1\n    printf(\"-1 -1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int target = ler();\n    int nums[24];\n    for (int i = 0; i < n; i++) nums[i] = ler();\n    // Print i j (i < j) with nums[i] + nums[j] == target, or -1 -1\n    printf(\"-1 -1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_two_sum", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Soma de Dois", "Two Sum"},
            .brief = {
                "Leia n, alvo e n inteiros. Encontre um par de índices i < j cuja soma seja igual ao alvo e imprima 'i j' (ou '-1 -1').",
                "Read n, target, and n integers. Find a pair of indices i < j whose sum equals target and print 'i j' (or '-1 -1').",
            },
            .hint = {
                "Teste pares i < j em ordem lexicográfica (ou guarde valores vistos com deslocamento de índice).",
                "Check pairs i < j in lexicographical order (or store seen values with an index offset).",
            },
            .make = two_sum_make, .expect = two_sum_expect, .accepts = two_sum_accepts, .par = 260,
        },
    },
    /* 2. Stock */
    {
        .diff = CAT_EASY, .tags = CTAG_ARRAYS | CTAG_GREEDY, .complexity = "O(n)",
        .example = {"Entrada: 6  7 1 5 3 6 4  ->  Saída: 5", "Input: 6  7 1 5 3 6 4  ->  Output: 5"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int dias = ler();\n    int precos[24];\n    for (int i = 0; i < dias; i++) precos[i] = ler();\n    // Maior lucro comprando antes de vender (ou 0)\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int days = ler();\n    int prices[24];\n    for (int i = 0; i < days; i++) prices[i] = ler();\n    // Maximum profit buying before selling (or 0)\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_stock", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Lucro na Bolsa", "Best Time to Buy & Sell Stock"},
            .brief = {
                "Leia n e os preços de cada dia. Calcule o lucro máximo comprando em um dia e vendendo em um dia futuro (imprima 0 se não houver lucro).",
                "Read n and daily prices. Compute the maximum profit from buying on one day and selling on a later day (print 0 if no profit).",
            },
            .hint = {
                "Acompanhe o menor preço visto até agora; a cada dia teste (preco - minimo).",
                "Track the lowest price seen so far; each day test (price - min_price).",
            },
            .make = stock_make, .expect = stock_expect, .par = 220,
        },
    },
    /* 3. Valid Parentheses */
    {
        .diff = CAT_EASY, .tags = CTAG_STACK, .complexity = "O(n)",
        .example = {"Entrada: 6  1 2 -2 3 -3 -1  ->  Saída: 1", "Input: 6  1 2 -2 3 -3 -1  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    // 1/-1 = (), 2/-2 = [], 3/-3 = {}\n    int pilha[24];\n    int topo = 0;\n    for (int i = 0; i < n; i++) {\n        int simbolo = ler();\n        if (simbolo > 0) pilha[topo++] = simbolo;\n    }\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    // 1/-1 = (), 2/-2 = [], 3/-3 = {}\n    int stack[24];\n    int top = 0;\n    for (int i = 0; i < n; i++) {\n        int token = ler();\n        if (token > 0) stack[top++] = token;\n    }\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_parens", .act = 0, .concept = CONCEPT_STRUCTURES,
            .title = {"Parênteses Válidos", "Valid Parentheses"},
            .brief = {
                "Leia n símbolos: positivos abrem (1='(', 2='[', 3='{') e negativos fecham (-1=')', -2=']', -3='}'). Imprima 1 se estiver balanceado, 0 caso contrário.",
                "Read n tokens: positive opens (1='(', 2='[', 3='{') and negative closes (-1=')', -2=']', -3='}'). Print 1 if balanced, 0 otherwise.",
            },
            .hint = {
                "Empilhe positivos; ao ler um negativo t, o topo deve existir e valer -t. Ao final, topo == 0.",
                "Push positives; when reading negative t, stack top must exist and equal -t. At the end, top == 0.",
            },
            .make = parens_make, .expect = parens_expect, .par = 250,
        },
    },
    /* 4. Binary Search */
    {
        .diff = CAT_EASY, .tags = CTAG_BSEARCH | CTAG_ARRAYS, .complexity = "O(log n)",
        .example = {"Entrada: 6 9  -1 0 3 5 9 12  ->  Saída: 4", "Input: 6 9  -1 0 3 5 9 12  ->  Output: 4"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int alvo = ler();\n    int vetor[24];\n    for (int i = 0; i < n; i++) vetor[i] = ler();\n    // Use busca binária para imprimir o índice de alvo (ou -1)\n    printf(\"-1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int target = ler();\n    int arr[24];\n    for (int i = 0; i < n; i++) arr[i] = ler();\n    // Use binary search to print the index of target (or -1)\n    printf(\"-1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_bsearch", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Busca Binária", "Binary Search"},
            .brief = {
                "Leia n, alvo e n inteiros em ordem estritamente crescente. Imprima o índice do alvo ou -1 se não existir.",
                "Read n, target, and n strictly increasing integers. Print the index of target or -1 if absent.",
            },
            .hint = {
                "Mantenha esq = 0, dir = n - 1 e meio = esq + (dir - esq) / 2 enquanto esq <= dir.",
                "Keep lo = 0, hi = n - 1 and mid = lo + (hi - lo) / 2 while lo <= hi.",
            },
            .make = bsearch_make, .expect = bsearch_expect, .par = 190,
        },
    },
    /* 5. Maximum Subarray (Kadane) */
    {
        .diff = CAT_EASY, .tags = CTAG_DP | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 6  -2 1 -3 4 -1 2  ->  Saída: 5", "Input: 6  -2 1 -3 4 -1 2  ->  Output: 5"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int valores[24];\n    for (int i = 0; i < n; i++) valores[i] = ler();\n    // Maior soma de subvetor contíguo não-vazio (Kadane)\n    printf(\"%d\\n\", valores[0]);\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int nums[24];\n    for (int i = 0; i < n; i++) nums[i] = ler();\n    // Largest sum of a non-empty contiguous subarray (Kadane)\n    printf(\"%d\\n\", nums[0]);\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_kadane", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Subvetor Máximo (Kadane)", "Maximum Subarray (Kadane)"},
            .brief = {
                "Leia n e n inteiros (podem ser negativos). Imprima a maior soma possível de um subvetor contíguo com ao menos 1 elemento.",
                "Read n and n integers (may be negative). Print the largest possible sum of a contiguous non-empty subarray.",
            },
            .hint = {
                "A cada elemento x: atual = max(x, atual + x) e melhor = max(melhor, atual).",
                "At each element x: cur = max(x, cur + x) and best = max(best, cur).",
            },
            .make = kadane_make, .expect = kadane_expect, .par = 220,
        },
    },
    /* 6. Single Number (XOR) */
    {
        .diff = CAT_EASY, .tags = CTAG_BITWISE | CTAG_ARRAYS, .complexity = "O(n) / O(1) mem",
        .example = {"Entrada: 5  4 1 2 1 2  ->  Saída: 4", "Input: 5  4 1 2 1 2  ->  Output: 4"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int unico = 0;\n    for (int i = 0; i < n; i++) {\n        int numero = ler();\n        if (numero == 0) unico = 0;\n    }\n    printf(\"%d\\n\", unico);\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int unique = 0;\n    for (int i = 0; i < n; i++) {\n        int num = ler();\n        if (num == 0) unique = 0;\n    }\n    printf(\"%d\\n\", unique);\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_single", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"Número Único", "Single Number"},
            .brief = {
                "Leia n e n inteiros. Todo valor aparece exatamente duas vezes, exceto um único elemento. Imprima-o.",
                "Read n and n integers. Every value appears twice except for one single element. Print it.",
            },
            .hint = {
                "Use XOR (^): a ^ a == 0 e a ^ 0 == a. Acumule unico ^= numero!",
                "Use XOR (^): a ^ a == 0 and a ^ 0 == a. Accumulate unique ^= num!",
            },
            .make = single_make, .expect = single_expect, .par = 150,
        },
    },
    /* 7. Climbing Stairs */
    {
        .diff = CAT_EASY, .tags = CTAG_DP | CTAG_MATH, .complexity = "O(n)",
        .example = {"Entrada: 5  ->  Saída: 8", "Input: 5  ->  Output: 8"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int degraus = ler();\n    // Formas de subir 'degraus' dando passos de 1 ou 2\n    printf(\"%d\\n\", degraus);\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int stairs = ler();\n    // Distinct ways to climb 'stairs' taking 1 or 2 steps\n    printf(\"%d\\n\", stairs);\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_stairs", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"Degraus da Escada", "Climbing Stairs"},
            .brief = {
                "Leia n (1 <= n <= 30). Você sobe 1 ou 2 degraus por vez. De quantas formas distintas é possível chegar ao topo?",
                "Read n (1 <= n <= 30). You can climb 1 or 2 steps at a time. In how many distinct ways can you reach the top?",
            },
            .hint = {
                "f(1)=1, f(2)=2, f(k)=f(k-1)+f(k-2). Mantenha apenas os dois últimos valores em um laço!",
                "f(1)=1, f(2)=2, f(k)=f(k-1)+f(k-2). Keep just the last two values in a loop!",
            },
            .make = stairs_make, .expect = stairs_expect, .par = 220,
        },
    },
    /* 8. Move Zeroes */
    {
        .diff = CAT_EASY, .tags = CTAG_TWOPTR | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 5  0 1 0 3 12  ->  Saída: 1 3 12 0 0", "Input: 5  0 1 0 3 12  ->  Output: 1 3 12 0 0"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int lista[24];\n    for (int i = 0; i < n; i++) lista[i] = ler();\n    // Mova os zeros para o fim mantendo a ordem dos não-zeros\n    for (int i = 0; i < n; i++) printf(\"%d \", lista[i]);\n    printf(\"\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int nums[24];\n    for (int i = 0; i < n; i++) nums[i] = ler();\n    // Move zeroes to the end preserving non-zero order\n    for (int i = 0; i < n; i++) printf(\"%d \", nums[i]);\n    printf(\"\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_move_zeros", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Compactar Zeros", "Move Zeroes"},
            .brief = {
                "Leia n e n inteiros. Imprima o vetor com todos os zeros movidos para o final, preservando a ordem relativa dos demais elementos.",
                "Read n and n integers. Print the array with all zeroes moved to the end while keeping non-zero elements in relative order.",
            },
            .hint = {
                "Use um ponteiro de escrita 'pos = 0': copie cada elemento != 0 para lista[pos++] e depois preencha o resto com 0.",
                "Use a write pointer 'pos = 0': copy each non-zero to nums[pos++], then fill the remaining slots with 0.",
            },
            .make = move_zeros_make, .expect = move_zeros_expect, .par = 280,
        },
    },
};
