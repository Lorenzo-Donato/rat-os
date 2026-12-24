/* Act 9: sorting by choosing the smallest, and by dealing into buckets. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

static const VmFile selecao_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int menor(int *v, int a, int n);\n"
                "int main(void) {\n"
                "    int v[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    // Uma troca por casa: o menor do resto vem para i.\n"
                "    for (int i = 0; i < n - 1; i++) {\n"
                "        int k = menor(v, i, n);\n"
                "        int t = v[i];\n"
                "        v[i] = v[k];\n"
                "        v[k] = t;\n"
                "    }\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static const VmFile baldes_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void baldes(int *v, int n);\n"
                "int main(void) {\n"
                "    int v[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    baldes(v, n);\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void selecao_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 3, 1, 2}}, {3, {2, 2, 1}}, {6, {5, 4, 2, 4, 1, 3}}, {2, {1, 7}}, {5, {4, 1, 2, 3, 4}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 14), 1, 99);
    }
}

static void baldes_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 25, 21, 7}}, {4, {3, 90, 5, 40}}, {2, {1, 99}}, {6, {5, 33, 30, 38, 30, 31}}, {4, {3, 0, 99, 9}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 4, 20), 0, 99);
    }
}

static void ascending(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = in->count - 1;
    memcpy(v, in->v + 1, sizeof v[0] * (size_t)n);
    for (int i = 1; i < n; i++) {
        const int32_t x = v[i];
        int k = i;
        for (; k > 0 && v[k - 1] > x; k--) {
            v[k] = v[k - 1];
        }
        v[k] = x;
    }
    case_print(v, n, out, size);
}

const Mission sort_missions[SORT_MISSIONS] = {
    {
        .id = "selecao", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"O menor do que sobrou", "The smallest one left"},
        .brief = {"Escreva int menor(int *v, int a, int n): devolve a posição do menor valor entre v[a] e v[n - 1]. teste.c troca esse "
                  "com v[a] e chama de novo a partir da casa seguinte.",
                  "Write int menor(int *v, int a, int n): it returns the position of the smallest value from v[a] to v[n - 1]. "
                  "teste.c swaps it with v[a] and calls again from the next cell."},
        .hint = {"Compare com o menor até agora, v[onde], e não com v[a].", "Compare with the smallest so far, v[at], and not with v[a]."},
        .starter = "int menor(int *v, int a, int n) {\n"
                   "    int onde = a;\n"
                   "\n"
                   "    for (int i = a + 1; i < n; i++) {\n"
                   "        // Compara com o primeiro. E se dois\n"
                   "        // forem menores que ele?\n"
                   "        if (v[i] < v[a]) {\n"
                   "            onde = i;\n"
                   "        }\n"
                   "    }\n"
                   "    return onde;\n"
                   "}\n",
        .starter_en = "int menor(int *v, int a, int n) {\n"
                      "    int at = a;\n"
                      "\n"
                      "    for (int i = a + 1; i < n; i++) {\n"
                      "        // Compares with the first one. What if\n"
                      "        // two are smaller than it?\n"
                      "        if (v[i] < v[a]) {\n"
                      "            at = i;\n"
                      "        }\n"
                      "    }\n"
                      "    return at;\n"
                      "}\n",
        .function = "menor", FILES(selecao_files),
        .make = selecao_make, .expect = ascending, .par = 290,
    },
    {
        .id = "baldes", .act = 9, .concept = CONCEPT_ALGORITHMS,
        .title = {"Um balde por dezena", "A bucket for each ten"},
        .brief = {"Os valores vão de 0 a 99. Escreva void baldes(int *v, int n): cada um vai para o balde v[i] / 10; dentro de cada "
                  "balde ficam em ordem; depois os baldes voltam para v, do 0 ao 9.",
                  "The values go from 0 to 99. Write void baldes(int *v, int n): each one goes to bucket v[i] / 10; inside each "
                  "bucket they are kept in order; then the buckets go back to v, from 0 to 9."},
        .hint = {"Ao entrar no balde d, empurre os maiores: while (k > 0 && b[d][k - 1] > x) { b[d][k] = b[d][k - 1]; k--; }",
                 "On entering bucket d, push the larger ones: while (k > 0 && b[d][k - 1] > x) { b[d][k] = b[d][k - 1]; k--; }"},
        .starter = "void baldes(int *v, int n) {\n"
                   "    int b[10][24];\n"
                   "    int cheio[10] = {0};\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        int x = v[i];\n"
                   "        int d = x / 10;\n"
                   "        int k = cheio[d];\n"
                   "        // Entra no fim do balde. E se já\n"
                   "        // houver um maior lá dentro?\n"
                   "        b[d][k] = x;\n"
                   "        cheio[d]++;\n"
                   "    }\n"
                   "    int fim = 0;\n"
                   "    for (int d = 0; d < 10; d++) {\n"
                   "        for (int k = 0; k < cheio[d]; k++) {\n"
                   "            v[fim] = b[d][k];\n"
                   "            fim++;\n"
                   "        }\n"
                   "    }\n"
                   "}\n",
        .starter_en = "void baldes(int *v, int n) {\n"
                      "    int b[10][24];\n"
                      "    int filled[10] = {0};\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        int x = v[i];\n"
                      "        int d = x / 10;\n"
                      "        int k = filled[d];\n"
                      "        // Goes in at the end of the bucket.\n"
                      "        // What if a larger one is in there?\n"
                      "        b[d][k] = x;\n"
                      "        filled[d]++;\n"
                      "    }\n"
                      "    int end = 0;\n"
                      "    for (int d = 0; d < 10; d++) {\n"
                      "        for (int k = 0; k < filled[d]; k++) {\n"
                      "            v[end] = b[d][k];\n"
                      "            end++;\n"
                      "        }\n"
                      "    }\n"
                      "}\n",
        .function = "baldes", FILES(baldes_files),
        .make = baldes_make, .expect = ascending, .par = 330,
    },
};
