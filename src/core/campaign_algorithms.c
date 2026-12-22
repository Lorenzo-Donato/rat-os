#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* Act 9: ways of sorting, and not doing a sum twice. Each mission asks
 * for the piece that makes a method what it is; teste.c does the rest of
 * it. What is checked is the result, so any other way passes too. */

/* Reads n and n values into v, sorts with what stands between, shows. */
#define SHOW_V "    for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); }\n    printf(\"\\n\");\n"
#define READ_V "    int v[24] = {0};\n    int n = ler();\n    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
#define PROGRAM(declares, sorts) "#include <stdio.h>\n" declares "int main(void) {\n" READ_V sorts SHOW_V "    return 0;\n}\n"

static void ascending(int32_t *v, int n, int gap)
{
    for (int i = gap; i < n; i++) {
        for (int k = i; k >= gap && v[k - gap] > v[k]; k -= gap) {
            int32_t t = v[k];
            v[k] = v[k - gap];
            v[k - gap] = t;
        }
    }
}

static void sorted_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = in->count - 1;
    memcpy(v, in->v + 1, sizeof v[0] * (size_t)n);
    ascending(v, n, 1);
    case_print(v, n, out, size);
}

/* --- bubble ------------------------------------------------------------------- */

static const VmFile bolha_files[] = {
    {"teste.c", PROGRAM("int passada(int *v, int n);\n",
                        "    // Uma passada sem troca nenhuma: acabou.\n"
                        "    while (passada(v, n) > 0) { }\n")},
};

static void mixed_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 3, 2, 1}}, {3, {2, 1, 2}}, {5, {4, 2, 4, 1, 3}}, {2, {1, 7}}, {6, {5, 5, 4, 3, 2, 1}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 14), 1, 99);
    }
}

/* --- insertion ---------------------------------------------------------------- */

static const VmFile encaixe_files[] = {
    {"teste.c", PROGRAM("void encaixa(int *v, int i);\n",
                        "    for (int i = 1; i < n; i++) { encaixa(v, i); }\n")},
};

/* --- shell -------------------------------------------------------------------- */

static const VmFile salto_files[] = {
    {"teste.c", PROGRAM("void passo(int *v, int n, int salto);\n",
                        "    passo(v, n, 3);\n"
                        SHOW_V
                        "    passo(v, n, 1);\n")},
};

static void salto_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{8, {7, 7, 6, 5, 4, 3, 2, 1}}, {5, {4, 9, 1, 2, 3}}, {3, {2, 2, 1}}, {8, {7, 5, 1, 1, 3, 1, 1, 2}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 4, 16), 1, 99);
    }
}

static void salto_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = in->count - 1;
    memcpy(v, in->v + 1, sizeof v[0] * (size_t)n);
    ascending(v, n, 3);
    case_print(v, n, out, size);
    ascending(v, n, 1);
    const size_t used = strlen(out);
    case_print(v, n, out + used, size - used);
}

/* --- merge -------------------------------------------------------------------- */

static const VmFile intercala_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "int *intercala(int *a, int n, int *b, int m);\n"
                "int main(void) {\n"
                "    int a[24] = {0};\n"
                "    int b[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { a[i] = ler(); }\n"
                "    int m = ler();\n"
                "    for (int i = 0; i < m; i++) { b[i] = ler(); }\n"
                "    int *v = intercala(a, n, b, m);\n"
                "    for (int i = 0; i < n + m; i++) { printf(\"%d \", v[i]); }\n"
                "    printf(\"\\n\");\n"
                "    free(v);\n"
                "    return 0;\n"
                "}\n"},
};

static void intercala_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {2, 1, 3, 1, 2}}, {3, {1, 5, 0}}, {5, {1, 4, 2, 1, 4}}, {6, {2, 8, 9, 2, 1, 2}}, {3, {0, 1, 6}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    for (int side = 0; side < 2; side++) {
        const int at = in->count + 1;
        const int n = case_pick(rng, 1, 10);
        case_list(in, rng, n, 1, 99);
        ascending(in->v + at, n, 1);
    }
}

static void intercala_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = in->v[0];
    const int m = in->v[n + 1];
    memcpy(v, in->v + 1, sizeof v[0] * (size_t)n);
    memcpy(v + n, in->v + n + 2, sizeof v[0] * (size_t)m);
    ascending(v, n + m, 1);
    case_print(v, n + m, out, size);
}

/* --- quick -------------------------------------------------------------------- */

static const VmFile pivo_files[] = {
    {"teste.c", PROGRAM("int separa(int *v, int a, int b);\n"
                        "void ordena(int *v, int a, int b) {\n"
                        "    if (a >= b) { return; }\n"
                        "    int p = separa(v, a, b);\n"
                        "    ordena(v, a, p - 1);\n"
                        "    ordena(v, p + 1, b);\n"
                        "}\n",
                        "    ordena(v, 0, n - 1);\n")},
};

/* --- counting ----------------------------------------------------------------- */

static const VmFile gavetas_files[] = {
    {"teste.c", PROGRAM("void conta(int *v, int n);\n", "    conta(v, n);\n")},
};

static void gavetas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 2, 1, 2}}, {4, {3, 9, 0, 5}}, {2, {1, 9}}, {5, {4, 7, 7, 7, 7}}, {5, {4, 3, 0, 0, 1}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 3, 20), 0, 9);
    }
}

/* --- memoization -------------------------------------------------------------- */

static const VmFile degraus_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int caminhos(int n);\n"
                "int main(void) {\n"
                "    printf(\"Jeitos: %d\\n\", caminhos(ler()));\n"
                "    return 0;\n"
                "}\n"},
};

static void degraus_make(int i, uint32_t *rng, MissionInput *in)
{
    static const int32_t first[] = {3, 2, 1, 4, 5, 30};
    case_add(in, i < 6 ? first[i] : case_pick(rng, 5, 30));
}

static void degraus_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t ways[3] = {1, 0, 0}; /* to here, to one step below, to two */
    for (int n = 0; n < in->v[0]; n++) {
        const int32_t next = ways[0] + ways[1] + ways[2];
        ways[2] = ways[1];
        ways[1] = ways[0];
        ways[0] = next;
    }
    snprintf(out, size, "Jeitos: %d\n", (int)ways[0]);
}

/* --- the list ----------------------------------------------------------------- */

const Mission algorithm_missions[ALGORITHM_MISSIONS] = {
    {
        .id = "bolha", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"Bolhas na tubulação", "Bubbles in the pipes"},
        .brief = {"Escreva int passada(int *v, int n): anda pelo vetor, troca cada par de vizinhos fora de ordem e devolve quantas "
                  "trocas fez. teste.c repete a passada até ela devolver 0.",
                  "Write int passada(int *v, int n): walks along the array, swaps every pair of neighbours out of order and returns "
                  "how many swaps it made. teste.c repeats the pass until it returns 0."},
        .hint = {"trocas++; junto da troca, dentro do if.", "swaps++; next to the swap, inside the if."},
        .starter = "int passada(int *v, int n) {\n"
                   "    int trocas = 0;\n"
                   "\n"
                   "    for (int i = 0; i < n - 1; i++) {\n"
                   "        if (v[i] > v[i + 1]) {\n"
                   "            int t = v[i];\n"
                   "            v[i] = v[i + 1];\n"
                   "            v[i + 1] = t;\n"
                   "            // Houve uma troca. Quem chama\n"
                   "            // fica sabendo?\n"
                   "        }\n"
                   "    }\n"
                   "    return trocas;\n"
                   "}\n",
        .starter_en = "int passada(int *v, int n) {\n"
                      "    int swaps = 0;\n"
                      "\n"
                      "    for (int i = 0; i < n - 1; i++) {\n"
                      "        if (v[i] > v[i + 1]) {\n"
                      "            int tmp = v[i];\n"
                      "            v[i] = v[i + 1];\n"
                      "            v[i + 1] = tmp;\n"
                      "            // A swap happened. Does the caller\n"
                      "            // find out?\n"
                      "        }\n"
                      "    }\n"
                      "    return swaps;\n"
                      "}\n",
        .function = "passada", FILES(bolha_files),
        .make = mixed_make, .expect = sorted_expect, .par = 260,
    },
    {
        .id = "encaixe", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"Cada peça no seu lugar", "Each part in its place"},
        .brief = {"As peças de v[0] a v[i - 1] já estão em ordem. Escreva void encaixa(int *v, int i): leva v[i] para o lugar dele "
                  "entre elas. teste.c chama com i = 1, 2, 3...",
                  "The parts from v[0] to v[i - 1] are already in order. Write void encaixa(int *v, int i): it takes v[i] to its place "
                  "among them. teste.c calls it with i = 1, 2, 3..."},
        .hint = {"Troque o if por while (i > 0 && v[i - 1] > x): cada volta empurra um vizinho maior para a direita.",
                 "Change the if to while (i > 0 && v[i - 1] > x): each time around pushes a larger neighbour to the right."},
        .starter = "void encaixa(int *v, int i) {\n"
                   "    int x = v[i];\n"
                   "\n"
                   "    // Só olha um vizinho. E se x for menor\n"
                   "    // que todos os que já estão em ordem?\n"
                   "    if (i > 0 && v[i - 1] > x) {\n"
                   "        v[i] = v[i - 1];\n"
                   "        i--;\n"
                   "    }\n"
                   "    v[i] = x;\n"
                   "}\n",
        .starter_en = "void encaixa(int *v, int i) {\n"
                      "    int x = v[i];\n"
                      "\n"
                      "    // Only checks one neighbor. What if x is\n"
                      "    // smaller than all sorted items before it?\n"
                      "    if (i > 0 && v[i - 1] > x) {\n"
                      "        v[i] = v[i - 1];\n"
                      "        i--;\n"
                      "    }\n"
                      "    v[i] = x;\n"
                      "}\n",
        .function = "encaixa", FILES(encaixe_files),
        .make = mixed_make, .expect = sorted_expect, .par = 160,
    },
    {
        .id = "salto", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"Encaixar aos saltos", "Fitting in leaps"},
        .brief = {"Escreva void passo(int *v, int n, int salto): o encaixe, mas entre quem está a salto casas de distância. "
                  "teste.c chama com salto 3, mostra v, chama com salto 1 e mostra de novo.",
                  "Write void passo(int *v, int n, int gap): the same insertion step, among elements gap cells apart. "
                  "teste.c calls it with gap 3, prints v, calls it with gap 1 and prints again."},
        .hint = {"while (k >= salto && v[k - salto] > x): e k anda de salto em salto.",
                 "while (k >= gap && v[k - gap] > x): and k steps by gap each time."},
        .starter = "void passo(int *v, int n, int salto) {\n"
                   "    for (int i = salto; i < n; i++) {\n"
                   "        int x = v[i];\n"
                   "        int k = i;\n"
                   "\n"
                   "        // Dá um salto para trás só. Pode ser\n"
                   "        // que ainda haja alguém maior lá.\n"
                   "        if (k >= salto && v[k - salto] > x) {\n"
                   "            v[k] = v[k - salto];\n"
                   "            k -= salto;\n"
                   "        }\n"
                   "        v[k] = x;\n"
                   "    }\n"
                   "}\n",
        .starter_en = "void passo(int *v, int n, int gap) {\n"
                      "    for (int i = gap; i < n; i++) {\n"
                      "        int x = v[i];\n"
                      "        int k = i;\n"
                      "\n"
                      "        // Only leaps back once. There may still\n"
                      "        // be larger values further back.\n"
                      "        if (k >= gap && v[k - gap] > x) {\n"
                      "            v[k] = v[k - gap];\n"
                      "            k -= gap;\n"
                      "        }\n"
                      "        v[k] = x;\n"
                      "    }\n"
                      "}\n",
        .function = "passo", FILES(salto_files),
        .make = salto_make, .expect = salto_expect, .par = 330,
    },
    {
        .id = "intercala", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"Duas filas viram uma", "Two lines become one"},
        .brief = {"a tem n valores em ordem, e b tem m. Escreva int *intercala(int *a, int n, int *b, int m): pede memória para "
                  "n + m, junta os dois em ordem e devolve o vetor novo. Quem chama dá o free.",
                  "a holds n values in order, and b holds m. Write int *intercala(int *a, int n, int *b, int m): it asks for memory "
                  "for n + m, joins both in order and returns the new array. The caller frees it."},
        .hint = {"Depois do laço, mais dois: while (i < n) copia o resto de a, e while (j < m), o resto de b.",
                 "After the loop, two more: while (i < n) copies the rest of a, and while (j < m), the rest of b."},
        .starter = "#include <stdlib.h>\n"
                   "\n"
                   "int *intercala(int *a, int n, int *b, int m) {\n"
                   "    int *v = calloc(n + m, sizeof(int));\n"
                   "    int i = 0;\n"
                   "    int j = 0;\n"
                   "\n"
                   "    while (i < n && j < m) {\n"
                   "        if (a[i] <= b[j]) {\n"
                   "            v[i + j] = a[i];\n"
                   "            i++;\n"
                   "        } else {\n"
                   "            v[i + j] = b[j];\n"
                   "            j++;\n"
                   "        }\n"
                   "    }\n"
                   "    // Uma das filas acabou. E quem ficou\n"
                   "    // na outra?\n"
                   "    return v;\n"
                   "}\n",
        .starter_en = "#include <stdlib.h>\n"
                      "\n"
                      "int *intercala(int *a, int n, int *b, int m) {\n"
                      "    int *out = calloc(n + m, sizeof(int));\n"
                      "    int i = 0;\n"
                      "    int j = 0;\n"
                      "\n"
                      "    while (i < n && j < m) {\n"
                      "        if (a[i] <= b[j]) {\n"
                      "            out[i + j] = a[i];\n"
                      "            i++;\n"
                      "        } else {\n"
                      "            out[i + j] = b[j];\n"
                      "            j++;\n"
                      "        }\n"
                      "    }\n"
                      "    // One line finished. What about whoever\n"
                      "    // is left in the other line?\n"
                      "    return out;\n"
                      "}\n",
        .function = "intercala", FILES(intercala_files),
        .make = intercala_make, .expect = intercala_expect, .need = NEED_HEAP, .par = 160,
    },
    {
        .id = "pivo", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"Menores para cá", "Smaller ones this way"},
        .brief = {"Escreva int separa(int *v, int a, int b): usa v[b] como pivô, põe os menores que ele antes e os outros depois, "
                  "e devolve onde o pivô ficou. teste.c repete em cada lado.",
                  "Write int separa(int *v, int a, int b): it takes v[b] as the pivot, puts those smaller before it and the others "
                  "after, and returns where the pivot ended up. teste.c repeats it on each side."},
        .hint = {"Antes do return: int t = v[lugar]; v[lugar] = v[b]; v[b] = t;", "Before the return: int tmp = v[pos]; v[pos] = v[b]; v[b] = tmp;"},
        .starter = "int separa(int *v, int a, int b) {\n"
                   "    int pivo = v[b];\n"
                   "    int lugar = a;\n"
                   "\n"
                   "    for (int i = a; i < b; i++) {\n"
                   "        if (v[i] < pivo) {\n"
                   "            int t = v[i];\n"
                   "            v[i] = v[lugar];\n"
                   "            v[lugar] = t;\n"
                   "            lugar++;\n"
                   "        }\n"
                   "    }\n"
                   "    // Os menores vão de a até lugar - 1.\n"
                   "    // E o pivô, que ainda está em b?\n"
                   "    return lugar;\n"
                   "}\n",
        .starter_en = "int separa(int *v, int a, int b) {\n"
                      "    int pivot = v[b];\n"
                      "    int pos = a;\n"
                      "\n"
                      "    for (int i = a; i < b; i++) {\n"
                      "        if (v[i] < pivot) {\n"
                      "            int tmp = v[i];\n"
                      "            v[i] = v[pos];\n"
                      "            v[pos] = tmp;\n"
                      "            pos++;\n"
                      "        }\n"
                      "    }\n"
                      "    // Smaller values sit from a to pos - 1.\n"
                      "    // What about the pivot still at b?\n"
                      "    return pos;\n"
                      "}\n",
        .function = "separa", FILES(pivo_files),
        .make = mixed_make, .expect = sorted_expect, .par = 290,
    },
    {
        .id = "gavetas", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"Ordenar sem comparar", "Sorting with no compare"},
        .brief = {"Os valores vão de 0 a 9. Escreva void conta(int *v, int n): conta quantos há de cada um, e reescreve v do menor "
                  "para o maior.",
                  "The values go from 0 to 9. Write void conta(int *v, int n): it counts how many there are of each, and writes v "
                  "again from the smallest to the largest."},
        .hint = {"Troque o if por while (quantas[x] > 0), e tire um da gaveta a cada volta: quantas[x]--.",
                 "Change the if to while (counts[x] > 0), and take one from the bucket each time around: counts[x]--."},
        .starter = "void conta(int *v, int n) {\n"
                   "    int quantas[10] = {0};\n"
                   "    int fim = 0;\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        quantas[v[i]]++;\n"
                   "    }\n"
                   "    for (int x = 0; x < 10; x++) {\n"
                   "        // Escreve cada valor uma vez só.\n"
                   "        // E se a gaveta tiver três?\n"
                   "        if (quantas[x] > 0) {\n"
                   "            v[fim] = x;\n"
                   "            fim++;\n"
                   "        }\n"
                   "    }\n"
                   "}\n",
        .starter_en = "void conta(int *v, int n) {\n"
                      "    int counts[10] = {0};\n"
                      "    int end = 0;\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        counts[v[i]]++;\n"
                      "    }\n"
                      "    for (int x = 0; x < 10; x++) {\n"
                      "        // Writes each value only once.\n"
                      "        // What if a bucket holds three?\n"
                      "        if (counts[x] > 0) {\n"
                      "            v[end] = x;\n"
                      "            end++;\n"
                      "        }\n"
                      "    }\n"
                      "}\n",
        .function = "conta", FILES(gavetas_files),
        .make = gavetas_make, .expect = sorted_expect, .par = 230,
    },
    {
        .id = "degraus", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"Contas que se repetem", "Sums that repeat"},
        .brief = {"Um rato sobe n degraus pulando 1, 2 ou 3 por vez. Escreva int caminhos(int n): de quantos jeitos ele chega ao topo? "
                  "n vai até 30, e aí refazer cada conta não cabe nos passos: guarde as respostas.",
                  "A rat climbs n steps, leaping 1, 2 or 3 at a time. Write int caminhos(int n): in how many ways does it reach the top? "
                  "n goes up to 30, and then doing every sum again does not fit in the steps: keep the answers."},
        .hint = {"if (sabe[n] == 0) { sabe[n] = a soma dos três; } return sabe[n];",
                 "if (memo[n] == 0) { memo[n] = the three added; } return memo[n];"},
        .starter = "// Uma casa para cada degrau.\n"
                   "// Global: começa em 0, que quer dizer \"não sei\".\n"
                   "int sabe[31];\n"
                   "\n"
                   "int caminhos(int n) {\n"
                   "    if (n < 0) {\n"
                   "        return 0;\n"
                   "    }\n"
                   "    if (n == 0) {\n"
                   "        return 1;\n"
                   "    }\n"
                   "    // Está certo, mas refaz a mesma conta\n"
                   "    // milhões de vezes. Olhe sabe[n] antes\n"
                   "    // de calcular, e guarde depois.\n"
                   "    return caminhos(n - 1) + caminhos(n - 2)\n"
                   "         + caminhos(n - 3);\n"
                   "}\n",
        .starter_en = "// One slot for each step.\n"
                      "// Global: starts at 0, meaning \"not computed yet\".\n"
                      "int memo[31];\n"
                      "\n"
                      "int caminhos(int n) {\n"
                      "    if (n < 0) {\n"
                      "        return 0;\n"
                      "    }\n"
                      "    if (n == 0) {\n"
                      "        return 1;\n"
                      "    }\n"
                      "    // Correct, yet repeats the same work\n"
                      "    // millions of times. Check memo[n] before\n"
                      "    // computing, and store it afterwards.\n"
                      "    return caminhos(n - 1) + caminhos(n - 2)\n"
                      "         + caminhos(n - 3);\n"
                      "}\n",
        .function = "caminhos", FILES(degraus_files),
        .make = degraus_make, .expect = degraus_expect, .par = 280,
    },
};
