/* What a function receives: a copy of the value, a copy of an address, or
 * the address of somebody's pointer. */
#include <stdio.h>

#include "core/campaign_parts.h"

/* --- by value ------------------------------------------------------------------ */

static void valor_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {50, 2, 10, 5}}, {3, {8, 1, 20}}, {2, {30, 0}}, {5, {9, 3, 4, 5, 1}}};
    if (FIXED(cases, i, in)) {
        return;
    }
    case_add(in, case_pick(rng, 10, 99));
    case_list(in, rng, case_pick(rng, 1, 6), 1, 30);
}

static void valor_expect(const MissionInput *in, char *out, size_t size)
{
    int energy = in->v[0];
    for (int i = 2; i < in->count; i++) {
        energy = energy > in->v[i] ? energy - in->v[i] : 0;
    }
    snprintf(out, size, "Energia: %d\n", energy);
}

/* --- a value, an address, an array ---------------------------------------------- */

static const VmFile formas_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int prova(int x);\n"
                "void come(int *x);\n"
                "void reparte(int *v, int n);\n"
                "int main(void) {\n"
                "    int fome = ler();\n"
                "    int n = ler();\n"
                "    int v[20] = {0};\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    int resposta = prova(fome);   // vai o valor\n"
                "    printf(\"prova=%d fome=%d\\n\", resposta, fome);\n"
                "    come(&fome);                  // vai o endereço\n"
                "    printf(\"fome=%d\\n\", fome);\n"
                "    reparte(v, n);                // v já é um endereço\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void formas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {7, 3, 8, 5, 2}}, {3, {1, 1, 9}}, {4, {4, 2, 0, 6}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 50));
        case_list(in, rng, case_pick(rng, 1, 12), 0, 98);
    }
}

static void formas_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t half[MISSION_INPUTS] = {0};
    const int n = in->count - 2;
    for (int i = 0; i < n; i++) {
        half[i] = in->v[2 + i] / 2;
    }
    const int used = snprintf(out, size, "prova=%d fome=%d\nfome=%d\n", (int)in->v[0] + 1, (int)in->v[0], (int)in->v[0] - 1);
    case_print(half, n, out + used, size - (size_t)used);
}

/* --- the address of a pointer ---------------------------------------------------- */

static const VmFile seta_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void aponta(int *v, int n, int **onde);\n"
                "int main(void) {\n"
                "    int v[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    int *seta = v;\n"
                "    aponta(v, n, &seta);\n"
                "    printf(\"casa=%d valor=%d\\n\", (int)(seta - v), *seta);\n"
                "    *seta = 0; // quem a seta mostra é esvaziado\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void seta_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 4, 9, 2}}, {5, {4, 1, 6, 6, 3}}, {2, {1, 5}}, {4, {3, -7, -5, -2}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 14), -20, 99);
    }
}

static void seta_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t left[MISSION_INPUTS] = {0};
    const int n = in->count - 1;
    int best = 0;
    for (int i = 0; i < n; i++) {
        left[i] = in->v[1 + i];
        best = left[i] > left[best] ? i : best;
    }
    const int used = snprintf(out, size, "casa=%d valor=%d\n", best, (int)left[best]);
    left[best] = 0;
    case_print(left, n, out + used, size - (size_t)used);
}

/* --- a block that grows, and all of it is the caller's ---------------------------- */

static const VmFile cresce_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "void guarda(int **v, int *n, int *cabem, int x);\n"
                "int main(void) {\n"
                "    int *v = NULL;\n"
                "    int n = 0;\n"
                "    int cabem = 0;\n"
                "    int chegam = ler();\n"
                "    for (int i = 0; i < chegam; i++) {\n"
                "        guarda(&v, &n, &cabem, ler());\n"
                "    }\n"
                "    printf(\"n=%d cabem=%s\\n\", n, cabem >= n ? \"sim\" : \"nao\");\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); }\n"
                "    printf(\"\\n\");\n"
                "    free(v);\n"
                "    return 0;\n"
                "}\n"},
};

static void cresce_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 7, 8, 9}}, {6, {5, 1, 2, 3, 4, 5}}, {1, {0}}, {2, {1, 6}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -99, 99);
    }
}

static void cresce_expect(const MissionInput *in, char *out, size_t size)
{
    const int used = snprintf(out, size, "n=%d cabem=sim\n", in->count - 1);
    case_print(in->v + 1, in->count - 1, out + used, size - (size_t)used);
}

/* --- the list -------------------------------------------------------------------- */

const Mission passing_missions[PASSING_MISSIONS] = {
    {
        .id = "valor", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"Só uma cópia", "Only a copy"},
        .brief = {"Leia a energia de um rato, n, e n custos. Cada custo é descontado, e a energia não fica negativa. No fim, mostre "
                  "\"Energia: 35\". A função gasta está certa, mas a energia da main não muda.",
                  "Read a rat's energy, n, and n costs. Each cost is taken off, and the energy never goes negative. At the end, "
                  "print \"Energia: 35\". The function spend is right, but main's energy does not change."},
        .hint = {"A resposta da função é o que ela devolve. Guarde-a: energia = gasta(energia, ler());",
                 "The function's answer is what it returns. Keep it: energy = spend(energy, ler());"},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "// energia, aqui, é uma cópia.\n"
                   "int gasta(int energia, int custo) {\n"
                   "    energia -= custo;\n"
                   "    if (energia < 0) {\n"
                   "        energia = 0;\n"
                   "    }\n"
                   "    return energia;\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    int energia = ler();\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        // Quem guarda a resposta?\n"
                   "        gasta(energia, ler());\n"
                   "    }\n"
                   "    printf(\"Energia: %d\\n\", energia);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "// energy, in here, is a copy.\n"
                      "int spend(int energy, int cost) {\n"
                      "    energy -= cost;\n"
                      "    if (energy < 0) {\n"
                      "        energy = 0;\n"
                      "    }\n"
                      "    return energy;\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    int energy = ler();\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        // Who keeps the answer?\n"
                      "        spend(energy, ler());\n"
                      "    }\n"
                      "    printf(\"Energia: %d\\n\", energy);\n"
                      "    return 0;\n"
                      "}\n",
        .make = valor_make, .expect = valor_expect, .par = 60,
    },
    {
        .id = "formas", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"Três jeitos de entregar", "Three ways to hand over"},
        .brief = {"Escreva três funções. int prova(int x) recebe um valor e devolve x + 1. void come(int *x) recebe um endereço e tira 1 "
                  "do que mora lá. void reparte(int *v, int n) recebe um vetor e divide cada casa por 2.",
                  "Write three functions. int prova(int x) gets a value and returns x + 1. void come(int *x) gets an address and takes 1 "
                  "from what lives there. void reparte(int *v, int n) gets an array and divides each cell by 2."},
        .hint = {"x = x - 1 anda com o endereço; *x = *x - 1 muda o que mora nele. E v[i] = v[i] / 2 escreve no vetor de quem chamou.",
                 "x = x - 1 moves the address; *x = *x - 1 changes what lives there. And v[i] = v[i] / 2 writes to the caller's array."},
        .starter = "// Por valor: x é uma cópia.\n"
                   "int prova(int x) {\n"
                   "    x = x + 1;\n"
                   "    return x;\n"
                   "}\n"
                   "\n"
                   "// Por endereço: x diz onde o valor mora.\n"
                   "void come(int *x) {\n"
                   "    x = x - 1;\n"
                   "}\n"
                   "\n"
                   "// Um vetor sempre chega como endereço.\n"
                   "void reparte(int *v, int n) {\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        int parte = v[i];\n"
                   "        parte = parte / 2;\n"
                   "    }\n"
                   "}\n",
        .starter_en = "// By value: x is a copy.\n"
                      "int prova(int x) {\n"
                      "    x = x + 1;\n"
                      "    return x;\n"
                      "}\n"
                      "\n"
                      "// By address: x says where the value lives.\n"
                      "void come(int *x) {\n"
                      "    x = x - 1;\n"
                      "}\n"
                      "\n"
                      "// An array always arrives as an address.\n"
                      "void reparte(int *v, int n) {\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        int part = v[i];\n"
                      "        part = part / 2;\n"
                      "    }\n"
                      "}\n",
        FILES(formas_files),
        .make = formas_make, .expect = formas_expect, .par = 170,
    },
    {
        .id = "seta", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"A seta de quem chamou", "The caller's arrow"},
        .brief = {"Escreva void aponta(int *v, int n, int **onde): faz o ponteiro de quem chamou apontar para o maior dos n valores; no "
                  "empate, o primeiro. onde é o endereço desse ponteiro. n é pelo menos 1.",
                  "Write void aponta(int *v, int n, int **onde): it makes the caller's pointer point at the largest of the n values; in a "
                  "tie, the first. onde is the address of that pointer. n is at least 1."},
        .hint = {"onde é a sua cópia. *onde é o ponteiro de quem chamou: *onde = maior;",
                 "onde is your copy. *onde is the caller's pointer: *onde = largest;"},
        .starter = "void aponta(int *v, int n, int **onde) {\n"
                   "    int *maior = v;\n"
                   "\n"
                   "    for (int i = 1; i < n; i++) {\n"
                   "        if (v[i] > *maior) {\n"
                   "            maior = &v[i];\n"
                   "        }\n"
                   "    }\n"
                   "    // onde: o endereço da seta de lá.\n"
                   "    // Esta linha muda a seta de quem?\n"
                   "    onde = &maior;\n"
                   "}\n",
        .starter_en = "void aponta(int *v, int n, int **onde) {\n"
                      "    int *largest = v;\n"
                      "\n"
                      "    for (int i = 1; i < n; i++) {\n"
                      "        if (v[i] > *largest) {\n"
                      "            largest = &v[i];\n"
                      "        }\n"
                      "    }\n"
                      "    // onde: the address of the arrow there.\n"
                      "    // Whose arrow does this line change?\n"
                      "    onde = &largest;\n"
                      "}\n",
        .function = "aponta", FILES(seta_files),
        .make = seta_make, .expect = seta_expect, .par = 170,
    },
    {
        .id = "cresce", .act = 6, .concept = CONCEPT_HEAP,
        .title = {"O estoque que cresce", "The stock that grows"},
        .brief = {"Escreva void guarda(int **v, int *n, int *cabem, int x): põe x no fim do bloco *v. *n diz quantos já estão lá, e "
                  "*cabem, quantos cabem. Se está cheio, peça um maior com realloc. Começa em NULL, 0 e 0.",
                  "Write void guarda(int **v, int *n, int *cabem, int x): it puts x at the end of the block *v. *n says how many are in "
                  "it, and *cabem how many fit. If it is full, ask for a larger one with realloc. It starts at NULL, 0 and 0."},
        .hint = {"n++ anda com o endereço, e *n++ também. Para somar no contador de quem chamou, use parênteses: (*n)++;",
                 "n++ moves the address, and so does *n++. To add to the caller's counter, use parentheses: (*n)++;"},
        .starter = "#include <stdlib.h>\n"
                   "\n"
                   "void guarda(int **v, int *n,\n"
                   "            int *cabem, int x) {\n"
                   "    if (*n == *cabem) {\n"
                   "        *cabem = *cabem * 2 + 4;\n"
                   "        *v = realloc(*v,\n"
                   "                *cabem * sizeof(int));\n"
                   "    }\n"
                   "    (*v)[*n] = x;\n"
                   "    // Quem cresce: n ou *n?\n"
                   "    n++;\n"
                   "}\n",
        .starter_en = "#include <stdlib.h>\n"
                      "\n"
                      "void guarda(int **v, int *n,\n"
                      "            int *cabem, int x) {\n"
                      "    if (*n == *cabem) {\n"
                      "        *cabem = *cabem * 2 + 4;\n"
                      "        *v = realloc(*v,\n"
                      "                *cabem * sizeof(int));\n"
                      "    }\n"
                      "    (*v)[*n] = x;\n"
                      "    // Which one grows: n or *n?\n"
                      "    n++;\n"
                      "}\n",
        FILES(cresce_files),
        .empty_case = 3, .make = cresce_make, .expect = cresce_expect, .need = NEED_HEAP, .par = 330,
    },
};
