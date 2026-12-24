/* More hard problems of the Competitive Catalog: classic ideas, in our own words.
 * docs/CATALOGO.md has where each comes from. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/catalog.h"
#include "core/catalog_parts.h"

/* --- Eight queens puzzle (Bezzel, 1848) ---------------------------------- */
static void queens_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {4}}, {1, {1}}, {1, {2}}, {1, {3}}, {1, {5}}, {1, {6}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 6));
    }
}

static void queens_expect(const MissionInput *in, char *out, size_t size)
{
    /* counted long ago */
    static const int ways[7] = {1, 1, 0, 0, 2, 10, 4};
    snprintf(out, size, "%d\n", ways[in->v[0]]);
}

/* --- Largest rectangle in a histogram ------------------------------------ */
static void billboard_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 2, 1, 5, 6, 2, 3}},
        {2, {1, 4}},
        {6, {5, 3, 3, 3, 3, 3}},
        {4, {3, 2, 0, 2}},
        {6, {5, 1, 2, 3, 4, 5}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 3, 20), i % 3 == 0 ? 0 : 3, 15);
    }
}

static void billboard_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], best = 0;
    for (int a = 0; a < n; a++) {
        int low = in->v[1 + a];
        for (int b = a; b < n; b++) {
            if (in->v[1 + b] < low) low = in->v[1 + b];
            if (low * (b - a + 1) > best) best = low * (b - a + 1);
        }
    }
    snprintf(out, size, "%d\n", best);
}

/* --- Median of two sorted lists ------------------------------------------ */
static void two_medians_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {2, 3, 1, 8, 3, 4, 9}},
        {6, {2, 2, 1, 2, 3, 4}},
        {3, {0, 1, 5}},
        {4, {2, 0, -3, 4}},
        {6, {1, 3, 9, 1, 2, 3}},
    };
    if (!FIXED(cases, i, in)) {
        const int size[2] = {case_pick(rng, 1, 10), case_pick(rng, 0, 10)};
        case_add(in, size[0]);
        case_add(in, size[1]);
        for (int side = 0; side < 2; side++) {
            int value = case_pick(rng, -15, 10);
            for (int k = 0; k < size[side]; k++) {
                case_add(in, value);
                value += case_pick(rng, 0, 6);
            }
        }
    }
}

static void two_medians_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0] + in->v[1];
    int32_t all[MISSION_INPUTS];
    for (int k = 0; k < n; k++) {
        int at = k;
        for (; at > 0 && all[at - 1] > in->v[2 + k]; at--) all[at] = all[at - 1];
        all[at] = in->v[2 + k];
    }
    snprintf(out, size, "%d\n", (int)(all[(n - 1) / 2] + all[n / 2]));
}

/* --- Counting inversions, by merging ------------------------------------- */
static void inversions_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 2, 4, 1, 3, 5}},
        {2, {1, 7}},
        {5, {4, 4, 3, 2, 1}},
        {5, {4, 2, 2, 2, 1}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 3, 22), -20, 20);
    }
}

static void inversions_expect(const MissionInput *in, char *out, size_t size)
{
    int pairs = 0;
    for (int a = 1; a <= in->v[0]; a++) {
        for (int b = a + 1; b <= in->v[0]; b++) pairs += in->v[a] > in->v[b];
    }
    snprintf(out, size, "%d\n", pairs);
}

/* --- Sliding window maximum ---------------------------------------------- */
static void window_peak_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {6, 3, 1, 3, -1, -3, 5, 4}},
        {3, {1, 1, -5}},
        {5, {3, 1, 4, 2, 6}},
        {6, {4, 4, -9, -2, -7, -4}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 3, 22);
        case_add(in, n);
        case_add(in, case_pick(rng, 2, n));
        for (int j = 0; j < n; j++) case_add(in, case_pick(rng, -20, 20));
    }
}

static void window_peak_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], k = in->v[1];
    int32_t peak[MISSION_INPUTS];
    for (int a = 0; a + k <= n; a++) {
        peak[a] = in->v[2 + a];
        for (int b = a; b < a + k; b++) {
            if (in->v[2 + b] > peak[a]) peak[a] = in->v[2 + b];
        }
    }
    case_print(peak, n - k + 1, out, size);
}

/* --- Matrix chain multiplication ----------------------------------------- */
static void chain_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {3, 10, 30, 5, 60}},
        {3, {1, 4, 9}},
        {5, {3, 60, 5, 30, 10}},
        {4, {2, 3, 4, 5}},
        {6, {4, 2, 50, 3, 40, 1}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 3, 7);
        case_add(in, n);
        for (int k = 0; k <= n; k++) case_add(in, case_pick(rng, 1, 60));
    }
}

static void chain_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    const int32_t *d = &in->v[1];
    int cost[8][8] = {{0}};
    for (int len = 2; len <= n; len++) {
        for (int a = 0; a + len <= n; a++) {
            const int b = a + len - 1;
            cost[a][b] = -1;
            for (int cut = a; cut < b; cut++) {
                const int total = cost[a][cut] + cost[cut + 1][b] + d[a] * d[cut + 1] * d[b + 1];
                if (cost[a][b] < 0 || total < cost[a][b]) cost[a][b] = total;
            }
        }
    }
    snprintf(out, size, "%d\n", cost[0][n - 1]);
}

const CatalogProblem catalog_hard_more[CATALOG_HARD_MORE] = {
    {
        .diff = CAT_HARD, .tags = CTAG_BACKTRACK | CTAG_BITWISE, .complexity = "O(n!)",
        .example = {"Entrada: 4  ->  Saída: 2", "Input: 4  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    // Uma rainha por linha: tente cada coluna, desça, volte atrás\n"
            "    printf(\"%d\\n\", n == 1);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    // One queen per row: try each column, go down, come back\n"
            "    printf(\"%d\\n\", n == 1);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_queens", .act = 0, .concept = CONCEPT_FUNCTIONS,
            .title = {"Rainhas em Paz", "Queens at Peace"},
            .brief = {
                "Leia n (1 <= n <= 6). De quantas formas dá para pôr n rainhas em um tabuleiro n x n sem que duas"
                " fiquem na mesma linha, coluna ou diagonal? Imprima a contagem.",
                "Read n (1 <= n <= 6). In how many ways can n queens stand on an n x n board with no two on the "
                "same row, column or diagonal? Print the count.",
            },
            .hint = {
                "Uma função recursiva põe uma rainha por linha, testa cada coluna livre e desfaz ao voltar. "
                "Marque colunas, l + c e l - c + n.",
                "A recursive function places one queen per row, tries each free column and undoes it when coming "
                "back. Mark columns, r + c and r - c + n.",
            },
            .make = queens_make, .expect = queens_expect, .par = 1900,
        },
    },
    {
        .diff = CAT_HARD, .tags = CTAG_STACK | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 6  2 1 5 6 2 3  ->  Saída: 10", "Input: 6  2 1 5 6 2 3  ->  Output: 10"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // A altura do cartaz é a do prédio mais baixo que ele cobre\n"
            "    printf(\"%d\\n\", v[0]);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // The height of the poster is that of the lowest building it covers\n"
            "    printf(\"%d\\n\", v[0]);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_billboard", .act = 0, .concept = CONCEPT_STRUCTURES,
            .title = {"O Maior Cartaz", "The Largest Poster"},
            .brief = {
                "Leia n e a altura de n prédios colados, todos com largura 1. Imprima a área do maior cartaz "
                "retangular que cabe na fachada, sem passar do topo de nenhum prédio.",
                "Read n and the height of n buildings side by side, each of width 1. Print the area of the "
                "largest rectangular poster that fits on the front, without going above the top of any building.",
            },
            .hint = {
                "Uma pilha de alturas crescentes. Quando vem um prédio mais baixo, cada um que sai da pilha fecha"
                " o maior cartaz com a altura dele.",
                "A stack of rising heights. When a lower building comes, each one that leaves the stack closes "
                "the largest poster of its height.",
            },
            .make = billboard_make, .expect = billboard_expect, .par = 230,
        },
    },
    {
        .diff = CAT_HARD, .tags = CTAG_BSEARCH | CTAG_ARRAYS, .complexity = "O(log n)",
        .example = {"Entrada: 2 3  1 8  3 4 9  ->  Saída: 8", "Input: 2 3  1 8  3 4 9  ->  Output: 8"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int la = ler();\n"
            "    int lb = ler();\n"
            "    int a[10], b[10];\n"
            "    for (int i = 0; i < la; i++) a[i] = ler();\n"
            "    for (int i = 0; i < lb; i++) b[i] = ler();\n"
            "    // O dobro da mediana das duas juntas\n"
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
            "    // Twice the median of both together\n"
            "    printf(\"0\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_two_medians", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"O Meio de Duas Filas", "The Middle of Two Lines"},
            .brief = {
                "Leia la, lb (0 a 10, nunca os dois 0) e duas filas em ordem crescente. Imagine as duas juntas em"
                " ordem. Imprima o dobro da mediana: duas vezes o valor do meio, ou a soma dos dois do meio.",
                "Read la, lb (0 to 10, never both 0) and two lines in ascending order. Picture both merged in "
                "order. Print twice the median: two times the middle value, or the sum of the two middle ones.",
            },
            .hint = {
                "Intercalar resolve em O(n). Em O(log n), procure na fila menor quantos ficam à esquerda do "
                "corte; os da outra vêm da conta.",
                "Merging solves it in O(n). In O(log n), search the shorter line for how many stay left of the "
                "cut; those of the other follow.",
            },
            .make = two_medians_make, .expect = two_medians_expect, .par = 100,
        },
    },
    {
        .diff = CAT_HARD, .tags = CTAG_SORT | CTAG_ARRAYS, .complexity = "O(n log n)",
        .example = {"Entrada: 5  2 4 1 3 5  ->  Saída: 3", "Input: 5  2 4 1 3 5  ->  Output: 3"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Conte os pares fora de ordem\n"
            "    printf(\"%d\\n\", n > 1 && v[0] > v[1]);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Count the pairs out of order\n"
            "    printf(\"%d\\n\", n > 1 && v[0] > v[1]);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_inversions", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Quanta Bagunça?", "How Much of a Mess?"},
            .brief = {
                "Leia n e n inteiros. Uma inversão é um par fora de ordem: i < j com v[i] > v[j]. Imprima quantas"
                " há. Valores iguais não contam.",
                "Read n and n integers. An inversion is a pair out of order: i < j with v[i] > v[j]. Print how "
                "many there are. Equal values do not count.",
            },
            .hint = {
                "No merge sort, quando um valor da direita passa à frente, ele inverte com todos os que restam na"
                " esquerda: some todos de uma vez.",
                "In merge sort, when a value from the right goes ahead, it is inverted with all those left on the"
                " left side: add them all at once.",
            },
            .make = inversions_make, .expect = inversions_expect, .par = 650,
        },
    },
    {
        .diff = CAT_HARD, .tags = CTAG_TWOPTR | CTAG_STACK, .complexity = "O(n)",
        .example = {"Entrada: 6 3  1 3 -1 -3 5 4  ->  Saída: 3 3 5 5", "Input: 6 3  1 3 -1 -3 5 4  ->  Output: 3 3 5 5"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int k = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // São n - k + 1 janelas\n"
            "    for (int i = 0; i + k <= n; i++) printf(\"%d \", v[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int k = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // There are n - k + 1 windows\n"
            "    for (int i = 0; i + k <= n; i++) printf(\"%d \", v[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_window_peak", .act = 0, .concept = CONCEPT_STRUCTURES,
            .title = {"Pico da Janela", "Peak of the Window"},
            .brief = {
                "Leia n, k (1 <= k <= n) e n leituras de um sensor. Uma janela de k leituras desliza de uma em "
                "uma. Imprima a maior leitura de cada janela.",
                "Read n, k (1 <= k <= n) and n readings from a sensor. A window of k readings slides one at a "
                "time. Print the largest reading in each window.",
            },
            .hint = {
                "Uma fila de índices com leituras decrescentes: tire do fim as menores que a nova e da frente a "
                "que saiu da janela. O pico é a frente.",
                "A queue of indices with falling readings: drop from the back those smaller than the new one, and"
                " from the front the one that left. The front is the peak.",
            },
            .make = window_peak_make, .expect = window_peak_expect, .par = 190,
        },
    },
    {
        .diff = CAT_HARD, .tags = CTAG_DP | CTAG_GRID, .complexity = "O(n^3)",
        .example = {"Entrada: 3  10 30 5 60  ->  Saída: 4500", "Input: 3  10 30 5 60  ->  Output: 4500"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int d[9];\n"
            "    for (int i = 0; i <= n; i++) d[i] = ler();\n"
            "    // Isto multiplica da esquerda para a direita. Há ordem melhor?\n"
            "    int custo = 0;\n"
            "    for (int i = 2; i <= n; i++) custo += d[0] * d[i - 1] * d[i];\n"
            "    printf(\"%d\\n\", custo);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int d[9];\n"
            "    for (int i = 0; i <= n; i++) d[i] = ler();\n"
            "    // This multiplies from left to right. Is there a better order?\n"
            "    int cost = 0;\n"
            "    for (int i = 2; i <= n; i++) cost += d[0] * d[i - 1] * d[i];\n"
            "    printf(\"%d\\n\", cost);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_chain", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"A Ordem das Matrizes", "The Order of the Matrices"},
            .brief = {
                "Leia n (1 a 7) e n + 1 medidas d (1 a 60). A matriz i tem d[i] linhas e d[i+1] colunas. "
                "Multiplicar p x q por q x r custa p * q * r. Escolhendo onde pôr os parênteses, imprima o menor "
                "custo para multiplicar todas, em ordem.",
                "Read n (1 to 7) and n + 1 sizes d (1 to 60). Matrix i has d[i] rows and d[i+1] columns. "
                "Multiplying p x q by q x r costs p * q * r. By choosing where the parentheses go, print the "
                "lowest cost to multiply them all, in order.",
            },
            .hint = {
                "custo[i][j], do trecho mais curto ao mais longo: teste cada corte c e fique com o menor "
                "custo[i][c] + custo[c+1][j] + d[i] * d[c+1] * d[j+1].",
                "cost[i][j], from the shortest stretch to the longest: try each cut c and keep the lowest "
                "cost[i][c] + cost[c+1][j] + d[i] * d[c+1] * d[j+1].",
            },
            .make = chain_make, .expect = chain_expect, .par = 500,
        },
    },
};
