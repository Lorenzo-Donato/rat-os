/* More easy problems of the Competitive Catalog: classic ideas, in our own words.
 * docs/CATALOGO.md has where each comes from. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "core/catalog.h"
#include "core/catalog_parts.h"

static void case_shuffle(int32_t *v, int n, uint32_t *rng)
{
    for (int k = n - 1; k > 0; k--) {
        const int j = case_pick(rng, 0, k);
        const int32_t t = v[k];
        v[k] = v[j];
        v[j] = t;
    }
}

/* --- Sieve of Eratosthenes (3rd century BC) ------------------------------ */
static void sieve_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {10}}, {1, {1}}, {1, {2}}, {1, {49}}, {1, {200}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 3, 200));
    }
}

static void sieve_expect(const MissionInput *in, char *out, size_t size)
{
    int primes = 0;
    for (int k = 2; k <= in->v[0]; k++) {
        int d = 2;
        while (d * d <= k && k % d != 0) d++;
        if (d * d > k) primes++;
    }
    snprintf(out, size, "%d\n", primes);
}

/* --- Collatz conjecture (1937) ------------------------------------------- */
static void collatz_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {6}}, {1, {1}}, {1, {2}}, {1, {25}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 3, 26));
    }
}

static void collatz_expect(const MissionInput *in, char *out, size_t size)
{
    int steps = 0;
    for (int n = in->v[0]; n != 1; steps++) n = n % 2 == 0 ? n / 2 : 3 * n + 1;
    snprintf(out, size, "%d\n", steps);
}

/* --- Breaking an amount into the largest pieces first -------------------- */
static void sacks_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {88}}, {1, {0}}, {1, {4}}, {1, {99}}, {1, {5000}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 5000));
    }
}

static void sacks_expect(const MissionInput *in, char *out, size_t size)
{
    static const int32_t sack[6] = {50, 20, 10, 5, 2, 1};
    int32_t used[6];
    int32_t left = in->v[0];
    for (int k = 0; k < 6; k++) {
        used[k] = left / sack[k];
        left %= sack[k];
    }
    case_print(used, 6, out, size);
}

/* --- Palindromic number -------------------------------------------------- */
static void mirror_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {1221}}, {1, {-121}}, {1, {10}}, {1, {0}}, {1, {1231}}, {1, {70807}}};
    if (!FIXED(cases, i, in)) {
        int half = case_pick(rng, 10, 999);
        int whole = half;
        for (int rest = i % 2 == 0 ? half : half / 10; rest > 0; rest /= 10) whole = whole * 10 + rest % 10;
        /* now and then, almost a mirror */
        case_add(in, i % 3 == 0 && whole < 999999 ? whole + 1 : whole);
    }
}

static void mirror_expect(const MissionInput *in, char *out, size_t size)
{
    char text[16];
    snprintf(text, sizeof text, "%d", (int)in->v[0]);
    int l = 0, r = (int)strlen(text) - 1;
    while (l < r && text[l] == text[r]) {
        l++;
        r--;
    }
    snprintf(out, size, "%d\n", l >= r ? 1 : 0);
}

/* --- Anagrams, by counting ----------------------------------------------- */
static void anagram_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {3, 7, 2, 7, 2, 7, 7}},
        {7, {3, 7, 2, 7, 2, 2, 7}},
        {5, {2, 1, 4, 2, 3}},
        {3, {1, 5, 5}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 11);
        int32_t a[12];
        for (int k = 0; k < n; k++) a[k] = case_pick(rng, 1, i % 2 == 0 ? 5 : 26);
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
        case_shuffle(a, n, rng);
        if (i % 3 == 0) a[n - 1] = a[n - 1] % 26 + 1;
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void anagram_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int count[27] = {0};
    for (int k = 0; k < n; k++) {
        count[in->v[1 + k]]++;
        count[in->v[1 + n + k]]--;
    }
    int same = 1;
    for (int k = 0; k < 27; k++) {
        if (count[k] != 0) same = 0;
    }
    snprintf(out, size, "%d\n", same);
}

/* --- Majority vote (Boyer and Moore, 1981) ------------------------------- */
static void majority_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 3, 8, 3, 3, 8}},
        {2, {1, 4}},
        {6, {5, 1, 1, 2, 2, 2}},
        {8, {7, 5, 9, 5, 6, 5, 7, 5}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 3, 20);
        int winner = case_pick(rng, 1, 9);
        int32_t a[20];
        for (int k = 0; k < n; k++) a[k] = k <= n / 2 ? winner : case_pick(rng, 1, 9);
        case_shuffle(a, n, rng);
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void majority_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    for (int a = 0; a < n; a++) {
        int votes = 0;
        for (int b = 0; b < n; b++) votes += in->v[1 + b] == in->v[1 + a];
        if (votes * 2 > n) {
            snprintf(out, size, "%d\n", (int)in->v[1 + a]);
            return;
        }
    }
}

/* --- Removing repeats from a sorted list --------------------------------- */
static void unique_sorted_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 1, 1, 2, 5, 5, 5}},
        {2, {1, 0}},
        {5, {4, 7, 7, 7, 7}},
        {5, {4, -3, 0, 0, 2}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 20);
        int value = case_pick(rng, -9, 3);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, value);
            if (case_pick(rng, 0, 1) == 1) value += case_pick(rng, 1, 4);
        }
    }
}

static void unique_sorted_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t kept[MISSION_INPUTS];
    int count = 0;
    for (int k = 1; k <= in->v[0]; k++) {
        if (count == 0 || kept[count - 1] != in->v[k]) kept[count++] = in->v[k];
    }
    case_print(kept, count, out, size);
}

/* --- Sum of 0..n (Gauss) ------------------------------------------------- */
static void missing_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 4, 0, 3, 1}},
        {2, {1, 1}},
        {2, {1, 0}},
        {5, {4, 3, 2, 1, 0}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 20);
        int gone = case_pick(rng, 0, n);
        int32_t a[20];
        for (int k = 0; k < n; k++) a[k] = k < gone ? k : k + 1;
        case_shuffle(a, n, rng);
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void missing_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int left = n * (n + 1) / 2;
    for (int k = 1; k <= n; k++) left -= in->v[k];
    snprintf(out, size, "%d\n", left);
}

/* --- Hamming distance (1950) --------------------------------------------- */
static void hamming_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {9, 3}}, {2, {5, 5}}, {2, {0, 1023}}, {2, {8, 7}}, {2, {1000000, 0}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 1000000));
        case_add(in, case_pick(rng, 0, 1000000));
    }
}

static void hamming_expect(const MissionInput *in, char *out, size_t size)
{
    int bits = 0;
    for (int x = in->v[0] ^ in->v[1]; x != 0; x &= x - 1) bits++;
    snprintf(out, size, "%d\n", bits);
}

/* --- Roman numerals ------------------------------------------------------ */
static void roman_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 10, 100, 5, 1}},
        {4, {3, 1, 1, 1}},
        {3, {2, 1, 5}},
        {8, {7, 1000, 100, 1000, 50, 10, 1, 10}},
    };
    if (!FIXED(cases, i, in)) {
        /* the units of a digit: 1 to 9 written with one, five and ten */
        static const char *const digit[10] = {"", "1", "11", "111", "15", "5", "51", "511", "5111", "1X"};
        int number = case_pick(rng, 1, 3999);
        int32_t letters[16];
        int n = 0;
        for (int unit = 1000; unit > 0; unit /= 10) {
            for (const char *c = digit[number / unit % 10]; *c != 0; c++) {
                letters[n++] = unit * (*c == '1' ? 1 : *c == '5' ? 5 : 10);
            }
        }
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, letters[k]);
    }
}

static void roman_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int total = 0;
    for (int k = 1; k <= n; k++) {
        total += k < n && in->v[k] < in->v[k + 1] ? -in->v[k] : in->v[k];
    }
    snprintf(out, size, "%d\n", total);
}

/* --- Counting pairs ------------------------------------------------------ */
static void pairs_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {7, 4, 2, 4, 4, 2, 9, 4}},
        {2, {1, 6}},
        {4, {3, 5, 5, 5}},
        {5, {4, 1, 2, 3, 4}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 20), 1, i % 2 == 0 ? 6 : 20);
    }
}

static void pairs_expect(const MissionInput *in, char *out, size_t size)
{
    int count[21] = {0};
    int pairs = 0;
    for (int k = 1; k <= in->v[0]; k++) {
        if (++count[in->v[k]] % 2 == 0) pairs++;
    }
    snprintf(out, size, "%d\n", pairs);
}

/* --- Caesar cipher (1st century BC) -------------------------------------- */
static void caesar_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {3, 2, 1, 25, 26}},
        {4, {2, -1, 1, 2}},
        {4, {2, 26, 1, 26}},
        {4, {2, -53, 1, 14}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 1, 18);
        case_add(in, n);
        case_add(in, case_pick(rng, -60, 60));
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, 1, 26));
    }
}

static void caesar_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t coded[MISSION_INPUTS];
    int n = in->v[0];
    for (int k = 0; k < n; k++) coded[k] = (in->v[2 + k] - 1 + in->v[1] + 26 * 3) % 26 + 1;
    case_print(coded, n, out, size);
}

const CatalogProblem catalog_easy_more[CATALOG_EASY_MORE] = {
    {
        .diff = CAT_EASY, .tags = CTAG_MATH | CTAG_ARRAYS, .complexity = "O(n log log n)",
        .example = {"Entrada: 10  ->  Saída: 4", "Input: 10  ->  Output: 4"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int riscado[201] = {0};\n"
            "    // Risque os múltiplos e conte quem sobrou, de 2 até n\n"
            "    printf(\"%d\\n\", riscado[0]);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int crossed[201] = {0};\n"
            "    // Cross out the multiples and count what is left, from 2 to n\n"
            "    printf(\"%d\\n\", crossed[0]);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_sieve", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"Crivo dos Primos", "Prime Sieve"},
            .brief = {
                "Leia n (1 <= n <= 200). Imprima quantos números primos existem de 1 até n. O número 1 não é "
                "primo.",
                "Read n (1 <= n <= 200). Print how many prime numbers there are from 1 to n. The number 1 is not "
                "prime.",
            },
            .hint = {
                "Eratóstenes: marque os múltiplos de cada primo p a partir de p * p. O que sobrar sem marca, de 2"
                " até n, é primo.",
                "Eratosthenes: mark the multiples of each prime p, starting at p * p. Whatever is left unmarked, "
                "from 2 to n, is prime.",
            },
            .make = sieve_make, .expect = sieve_expect, .par = 750,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_MATH, .complexity = "O(1) mem",
        .example = {"Entrada: 6  ->  Saída: 8", "Input: 6  ->  Output: 8"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int trocas = 0;\n"
            "    // Repita a regra até n chegar a 1\n"
            "    if (n != 1) trocas = 1;\n"
            "    printf(\"%d\\n\", trocas);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int steps = 0;\n"
            "    // Repeat the rule until n reaches 1\n"
            "    if (n != 1) steps = 1;\n"
            "    printf(\"%d\\n\", steps);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_collatz", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"A Descida do Granizo", "Hailstone Descent"},
            .brief = {
                "Leia n (1 <= n <= 26). Enquanto n não for 1: se for par, divida por 2; se for ímpar, troque por "
                "3n + 1. Imprima quantas trocas foram feitas.",
                "Read n (1 <= n <= 26). While n is not 1: if it is even, halve it; if it is odd, replace it with "
                "3n + 1. Print how many replacements were made.",
            },
            .hint = {
                "Um while (n != 1) com um contador basta. Para n = 1 a resposta é 0, sem nenhuma troca.",
                "A while (n != 1) with a counter is enough. For n = 1 the answer is 0, with no replacement.",
            },
            .make = collatz_make, .expect = collatz_expect, .par = 45,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_GREEDY | CTAG_MATH, .complexity = "O(1)",
        .example = {"Entrada: 88  ->  Saída: 1 1 1 1 1 1", "Input: 88  ->  Output: 1 1 1 1 1 1"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int tamanho[6] = {50, 20, 10, 5, 2, 1};\n"
            "    // Quantos sacos de cada tamanho?\n"
            "    for (int i = 0; i < 6; i++) printf(\"%d \", n / tamanho[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int weight[6] = {50, 20, 10, 5, 2, 1};\n"
            "    // How many sacks of each size?\n"
            "    for (int i = 0; i < 6; i++) printf(\"%d \", n / weight[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_sacks", .act = 0, .concept = CONCEPT_VARIABLES,
            .title = {"Sacos de Ração", "Sacks of Feed"},
            .brief = {
                "Leia n, em quilos (0 <= n <= 5000). Há sacos de 50, 20, 10, 5, 2 e 1 quilo. Usando o menor "
                "número de sacos, imprima quantos de cada, do maior para o menor.",
                "Read n, in kilos (0 <= n <= 5000). There are sacks of 50, 20, 10, 5, 2 and 1 kilo. Using as few "
                "sacks as possible, print how many of each, from largest to smallest.",
            },
            .hint = {
                "Para cada tamanho t, do maior para o menor: use n / t sacos e siga com o resto, n % t.",
                "For each size t, from largest to smallest: use n / t sacks and go on with the remainder, n % t.",
            },
            .make = sacks_make, .expect = sacks_expect, .par = 60,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_MATH, .complexity = "O(log n)",
        .example = {"Entrada: 1221  ->  Saída: 1", "Input: 1221  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int inverso = 0;\n"
            "    // Inverta os dígitos de n e compare\n"
            "    printf(\"%d\\n\", n == inverso);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int rev = 0;\n"
            "    // Reverse the digits of n and compare\n"
            "    printf(\"%d\\n\", n == rev);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_mirror", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"Número Espelho", "Mirror Number"},
            .brief = {
                "Leia um inteiro n (-999999 <= n <= 999999). Imprima 1 se ele é igual lido de trás para a frente,"
                " ou 0. O sinal de menos conta: nenhum negativo é espelho.",
                "Read an integer n (-999999 <= n <= 999999). Print 1 if it reads the same backwards, or 0. The "
                "minus sign counts: no negative number is a mirror.",
            },
            .hint = {
                "Monte o número invertido: inverso = inverso * 10 + n % 10, depois n /= 10. Guarde o original "
                "para comparar no fim.",
                "Build the reversed number: rev = rev * 10 + n % 10, then n /= 10. Keep the original to compare "
                "at the end.",
            },
            .make = mirror_make, .expect = mirror_expect, .par = 35,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_HASH | CTAG_TEXT, .complexity = "O(n)",
        .example = {"Entrada: 3  7 2 7  2 7 7  ->  Saída: 1", "Input: 3  7 2 7  2 7 7  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int conta[27] = {0};\n"
            "    for (int i = 0; i < n; i++) conta[ler()]++;\n"
            "    // Agora leia a segunda palavra e compare\n"
            "    printf(\"%d\\n\", conta[0]);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int count[27] = {0};\n"
            "    for (int i = 0; i < n; i++) count[ler()]++;\n"
            "    // Now read the second word and compare\n"
            "    printf(\"%d\\n\", count[0]);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_anagram", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Mesmas Letras", "Same Letters"},
            .brief = {
                "Leia n e duas palavras de n letras; cada letra é um código de 1 a 26. Imprima 1 se uma palavra é"
                " a outra com as letras embaralhadas, ou 0.",
                "Read n and two words of n letters; each letter is a code from 1 to 26. Print 1 if one word is "
                "the other with its letters shuffled, or 0.",
            },
            .hint = {
                "Um vetor de contagem: some 1 para cada letra da primeira palavra, tire 1 para cada letra da "
                "segunda. No fim, tudo deve ser 0.",
                "An array of counts: add 1 for each letter of the first word, take 1 for each letter of the "
                "second. In the end, all must be 0.",
            },
            .make = anagram_make, .expect = anagram_expect, .par = 80,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_ARRAYS | CTAG_HASH, .complexity = "O(n) / O(1) mem",
        .example = {"Entrada: 5  3 8 3 3 8  ->  Saída: 3", "Input: 5  3 8 3 3 8  ->  Output: 3"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int candidato = ler();\n"
            "    // Leia os outros n - 1 votos e descubra quem tem mais da metade\n"
            "    if (n == 0) candidato = 0;\n"
            "    printf(\"%d\\n\", candidato);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int candidate = ler();\n"
            "    // Read the other n - 1 votes and find who has more than half\n"
            "    if (n == 0) candidate = 0;\n"
            "    printf(\"%d\\n\", candidate);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_majority", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Voto da Maioria", "Majority Vote"},
            .brief = {
                "Leia n e n votos. Um dos candidatos recebeu mais da metade dos votos. Imprima qual.",
                "Read n and n votes. One of the candidates got more than half of the votes. Print which one.",
            },
            .hint = {
                "Boyer e Moore: guarde um candidato e um saldo. Voto igual soma 1, diferente tira 1; com saldo 0,"
                " o voto atual vira o candidato.",
                "Boyer and Moore: keep a candidate and a balance. An equal vote adds 1, another takes 1; at "
                "balance 0, the current vote becomes the candidate.",
            },
            .make = majority_make, .expect = majority_expect, .par = 100,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_TWOPTR | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 6  1 1 2 5 5 5  ->  Saída: 1 2 5", "Input: 6  1 1 2 5 5 5  ->  Output: 1 2 5"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Imprima cada valor uma vez só\n"
            "    for (int i = 0; i < n; i++) printf(\"%d \", v[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Print each value only once\n"
            "    for (int i = 0; i < n; i++) printf(\"%d \", v[i]);\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_unique_sorted", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Sem Repetição", "No Repeats"},
            .brief = {
                "Leia n e n inteiros em ordem crescente, alguns repetidos. Imprima cada valor uma vez só, na "
                "mesma ordem.",
                "Read n and n integers in ascending order, some of them repeated. Print each value only once, in "
                "the same order.",
            },
            .hint = {
                "Em um vetor ordenado, os repetidos são vizinhos: imprima só quando o valor for diferente do "
                "anterior.",
                "In a sorted array, repeats are neighbors: print only when the value differs from the one before.",
            },
            .make = unique_sorted_make, .expect = unique_sorted_expect, .par = 110,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_MATH | CTAG_BITWISE, .complexity = "O(n) / O(1) mem",
        .example = {"Entrada: 4  4 0 3 1  ->  Saída: 2", "Input: 4  4 0 3 1  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int falta = 0;\n"
            "    for (int i = 0; i < n; i++) {\n"
            "        int cracha = ler();\n"
            "        if (cracha == falta) falta++;\n"
            "    }\n"
            "    printf(\"%d\\n\", falta);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int missing = 0;\n"
            "    for (int i = 0; i < n; i++) {\n"
            "        int badge = ler();\n"
            "        if (badge == missing) missing++;\n"
            "    }\n"
            "    printf(\"%d\\n\", missing);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_missing", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"O Crachá que Falta", "The Missing Badge"},
            .brief = {
                "Os crachás vão de 0 até n, mas um sumiu. Leia n e os n crachás que restaram, fora de ordem. "
                "Imprima o que falta.",
                "The badges go from 0 to n, but one is gone. Read n and the n badges that are left, in no order. "
                "Print the missing one.",
            },
            .hint = {
                "A soma de 0 até n é n * (n + 1) / 2. Tire dela tudo o que você leu: sobra o crachá que falta.",
                "The sum from 0 to n is n * (n + 1) / 2. Take away all you read: what is left is the missing "
                "badge.",
            },
            .make = missing_make, .expect = missing_expect, .par = 60,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_BITWISE, .complexity = "O(bits)",
        .example = {"Entrada: 9 3  ->  Saída: 2", "Input: 9 3  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int a = ler();\n"
            "    int b = ler();\n"
            "    // Conte os bits em que a e b são diferentes\n"
            "    printf(\"%d\\n\", a != b);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int a = ler();\n"
            "    int b = ler();\n"
            "    // Count the bits where a and b differ\n"
            "    printf(\"%d\\n\", a != b);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_hamming", .act = 0, .concept = CONCEPT_BITS,
            .title = {"Ruído na Linha", "Noise on the Line"},
            .brief = {
                "Um número saiu como a e chegou como b (0 <= a, b <= 1000000). Leia os dois e imprima quantos "
                "bits mudaram no caminho.",
                "A number left as a and arrived as b (0 <= a, b <= 1000000). Read both and print how many bits "
                "changed on the way.",
            },
            .hint = {
                "a ^ b tem um bit 1 em cada lugar onde os dois diferem. Falta contar: x & 1 olha o último bit, x "
                ">> 1 anda.",
                "a ^ b has a 1 bit in each place where they differ. Now count: x & 1 looks at the last bit, x >> "
                "1 moves on.",
            },
            .make = hamming_make, .expect = hamming_expect, .par = 90,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_TEXT | CTAG_MATH, .complexity = "O(n)",
        .example = {"Entrada: 4  10 100 5 1  ->  Saída: 96", "Input: 4  10 100 5 1  ->  Output: 96"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Some ou subtraia cada letra\n"
            "    int total = 0;\n"
            "    for (int i = 0; i < n; i++) total += v[i];\n"
            "    printf(\"%d\\n\", total);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int v[24];\n"
            "    for (int i = 0; i < n; i++) v[i] = ler();\n"
            "    // Add or subtract each letter\n"
            "    int total = 0;\n"
            "    for (int i = 0; i < n; i++) total += v[i];\n"
            "    printf(\"%d\\n\", total);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_roman", .act = 0, .concept = CONCEPT_CONDITIONS,
            .title = {"Placa Romana", "Roman Plaque"},
            .brief = {
                "Leia n e o valor de cada letra de um número romano (I=1, V=5, X=10, L=50, C=100, D=500, M=1000)."
                " Uma letra menor antes de uma maior é subtraída; as outras somam. Imprima o número.",
                "Read n and the value of each letter of a Roman numeral (I=1, V=5, X=10, L=50, C=100, D=500, "
                "M=1000). A smaller letter before a larger one is subtracted; the others add up. Print the "
                "number.",
            },
            .hint = {
                "Olhe o vizinho da direita: se v[i] < v[i + 1], subtraia v[i]; senão, some. A última letra sempre"
                " soma.",
                "Look at the neighbor on the right: if v[i] < v[i + 1], subtract v[i]; otherwise add it. The last"
                " letter always adds.",
            },
            .make = roman_make, .expect = roman_expect, .par = 110,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_HASH | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 7  4 2 4 4 2 9 4  ->  Saída: 3", "Input: 7  4 2 4 4 2 9 4  ->  Output: 3"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int conta[21] = {0};\n"
            "    for (int i = 0; i < n; i++) conta[ler()]++;\n"
            "    // Quantos pares de cada cor?\n"
            "    printf(\"%d\\n\", conta[0]);\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int count[21] = {0};\n"
            "    for (int i = 0; i < n; i++) count[ler()]++;\n"
            "    // How many pairs of each color?\n"
            "    printf(\"%d\\n\", count[0]);\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_pairs", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Luvas em Pares", "Gloves in Pairs"},
            .brief = {
                "Leia n e a cor de n luvas soltas (1 a 20). Duas luvas da mesma cor formam um par, e cada luva "
                "entra em um par só. Imprima quantos pares dá para formar.",
                "Read n and the color of n loose gloves (1 to 20). Two gloves of the same color make a pair, and "
                "each glove goes in only one pair. Print how many pairs can be made.",
            },
            .hint = {
                "Conte quantas luvas há de cada cor. Cada cor dá conta[cor] / 2 pares.",
                "Count how many gloves there are of each color. Each color gives count[color] / 2 pairs.",
            },
            .make = pairs_make, .expect = pairs_expect, .par = 120,
        },
    },
    {
        .diff = CAT_EASY, .tags = CTAG_TEXT | CTAG_MATH, .complexity = "O(n)",
        .example = {"Entrada: 3 2  1 25 26  ->  Saída: 3 1 2", "Input: 3 2  1 25 26  ->  Output: 3 1 2"},
        .starter_lang = {
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int k = ler();\n"
            "    for (int i = 0; i < n; i++) {\n"
            "        int letra = ler();\n"
            "        // Dê a volta no alfabeto quando passar de 26 ou ficar abaixo de 1\n"
            "        printf(\"%d \", letra + k);\n"
            "    }\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
            "#include <stdio.h>\n\n"
            "int main(void) {\n"
            "    int n = ler();\n"
            "    int k = ler();\n"
            "    for (int i = 0; i < n; i++) {\n"
            "        int letter = ler();\n"
            "        // Go around the alphabet when past 26 or below 1\n"
            "        printf(\"%d \", letter + k);\n"
            "    }\n"
            "    printf(\"\\n\");\n"
            "    return 0;\n"
            "}\n",
        },
        .mission = {
            .id = "cp_caesar", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"Cifra de César", "Caesar Cipher"},
            .brief = {
                "Leia n, a chave k (-60 <= k <= 60) e n letras, com A = 1 até Z = 26. Avance cada letra k "
                "posições; depois do Z vem o A, e chave negativa volta. Imprima os códigos novos.",
                "Read n, the key k (-60 <= k <= 60) and n letters, with A = 1 up to Z = 26. Move each letter k "
                "places ahead; after Z comes A, and a negative key goes back. Print the new codes.",
            },
            .hint = {
                "Conte a partir de 0: (letra - 1 + k) % 26. Em C, o resto de um negativo é negativo: some 26 e "
                "tire o resto de novo.",
                "Count from 0: (letter - 1 + k) % 26. In C, the remainder of a negative number is negative: add "
                "26 and take the remainder again.",
            },
            .make = caesar_make, .expect = caesar_expect, .par = 110,
        },
    },
};
