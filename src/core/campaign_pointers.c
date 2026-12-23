/* Acts 5 and 6: pointers and the heap. */
#include <stdio.h>

#include "core/campaign_parts.h"

/* --- Act 5: pointers ---------------------------------------------------------- */

static const VmFile troca_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void troca(int *a, int *b);\n"
                "int main(void) {\n"
                "    int a = ler();\n"
                "    int b = ler();\n"
                "    troca(&a, &b);\n"
                "    printf(\"a=%d b=%d\\n\", a, b);\n"
                "    return 0;\n"
                "}\n"},
};

static void troca_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {1, 2}}, {2, {0, 9}}, {2, {5, 5}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -99, 99));
        case_add(in, case_pick(rng, -99, 99));
    }
}

static void troca_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "a=%d b=%d\n", (int)in->v[1], (int)in->v[0]);
}

static const VmFile extremos_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void extremos(int *v, int n, int *menor, int *maior);\n"
                "int main(void) {\n"
                "    int v[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    int menor = 0;\n"
                "    int maior = 0;\n"
                "    extremos(v, n, &menor, &maior);\n"
                "    printf(\"menor=%d maior=%d\\n\", menor, maior);\n"
                "    return 0;\n"
                "}\n"},
};

static void extremos_expect(const MissionInput *in, char *out, size_t size)
{
    int min = in->v[1];
    for (int i = 2; i < in->count; i++) {
        min = in->v[i] < min ? in->v[i] : min;
    }
    snprintf(out, size, "menor=%d maior=%d\n", min, largest(in->v + 1, in->count - 1));
}

/* --- Act 6: heap -------------------------------------------------------------- */

static const VmFile duplica_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "int *duplica(int *v, int n);\n"
                "int main(void) {\n"
                "    int v[24] = {0};\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
                "    int *copia = duplica(v, n);\n"
                "    for (int i = 0; i < n; i++) { v[i] = 0; } /* o original some */\n"
                "    for (int i = 0; i < n; i++) { printf(\"%d \", copia[i]); }\n"
                "    printf(\"\\n\");\n"
                "    free(copia);\n"
                "    return 0;\n"
                "}\n"},
};

static void duplica_expect(const MissionInput *in, char *out, size_t size)
{
    case_print(in->v + 1, in->count - 1, out, size);
}

static void filtro_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 3, 8, 5, 6}}, {2, {1, 2}}, {3, {2, 1, 3}}, {4, {3, -2, 0, -3}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -50, 50);
    }
}

/* The even values, last to first. */
static void filtro_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t kept[MISSION_INPUTS];
    int n = 0;
    for (int i = in->count - 1; i >= 1; i--) {
        if (in->v[i] % 2 == 0) {
            kept[n++] = in->v[i];
        }
    }
    case_print(kept, n, out, size);
}

const Mission pointer_missions[POINTER_MISSIONS] = {
    {
        .id = "troca", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"Trocar de toca", "Swap burrows"},
        .brief = {"Escreva void troca(int *a, int *b): troca os valores das duas variáveis de quem chamou. "
                  "Os parâmetros são endereços; *a é o que mora lá.",
                  "Write void troca(int *a, int *b): swaps the values of the caller's two variables. "
                  "The parameters are addresses; *a is what lives there."},
        .hint = {"Ao fazer *a = *b, o valor antigo de *a some. Guarde-o antes numa variável.",
                 "Doing *a = *b loses the old value of *a. Keep it in a variable first."},
        .starter = "void troca(int *a, int *b) {\n"
                   "    // Isto troca os endereços, não os valores.\n"
                   "    int *t = a;\n"
                   "    a = b;\n"
                   "    b = t;\n"
                   "}\n",
        .starter_en = "void troca(int *a, int *b) {\n"
                      "    // This swaps the addresses, not the values.\n"
                      "    int *tmp = a;\n"
                      "    a = b;\n"
                      "    b = tmp;\n"
                      "}\n",
        .function = "troca", FILES(troca_files),
        .make = troca_make, .expect = troca_expect, .par = 14,
    },
    {
        .id = "extremos", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"Duas respostas", "Two answers"},
        .brief = {"Uma função só devolve um valor, mas pode escrever em endereços. Escreva void extremos(int *v, "
                  "int n, int *menor, int *maior), com n de pelo menos 1.",
                  "A function returns only one value, but it can write to addresses. Write void extremos(int *v, "
                  "int n, int *min_val, int *max_val), with n at least 1."},
        .hint = {"Comece com *menor = v[0] e *maior = v[0]. Depois compare cada v[i] com *menor e *maior.",
                 "Start with *min_val = v[0] and *max_val = v[0]. Then compare each v[i] with *min_val and *max_val."},
        .starter = "void extremos(int *v, int n,\n"
                   "              int *menor, int *maior) {\n"
                   "    *menor = v[0];\n"
                   "    *maior = v[0];\n"
                   "    for (int i = 1; i <= n; i++) {\n"
                   "        if (v[i] < *menor) {\n"
                   "            *menor = v[i];\n"
                   "        }\n"
                   "    }\n"
                   "}\n",
        .starter_en = "void extremos(int *v, int n,\n"
                      "              int *min_val, int *max_val) {\n"
                      "    *min_val = v[0];\n"
                      "    *max_val = v[0];\n"
                      "    for (int i = 1; i <= n; i++) {\n"
                      "        if (v[i] < *min_val) {\n"
                      "            *min_val = v[i];\n"
                      "        }\n"
                      "    }\n"
                      "}\n",
        .function = "extremos", FILES(extremos_files),
        .make = maior_make, .expect = extremos_expect, .par = 110,
    },
    {
        .id = "duplica", .act = 6, .concept = CONCEPT_HEAP,
        .title = {"Cópia de segurança", "Backup copy"},
        .brief = {"Escreva int *duplica(int *v, int n): devolve uma cópia dos n valores, que continua válida "
                  "depois que a função termina. Quem chamou faz o free.",
                  "Write int *duplica(int *v, int n): returns a copy of the n values that stays valid after "
                  "the function ends. The caller does the free."},
        .hint = {"Um vetor local morre com a função. malloc(n * sizeof(int)) dá um bloco que fica até o free.",
                 "A local array dies with the function. malloc(n * sizeof(int)) gives a block that stays until free."},
        .starter = "#include <stdlib.h>\n\nint *duplica(int *v, int n) {\n    int copia[24];\n"
                   "    for (int i = 0; i < n; i++) {\n        copia[i] = v[i];\n    }\n    return copia;\n}\n",
        .starter_en = "#include <stdlib.h>\n\nint *duplica(int *v, int n) {\n    int copy[24];\n"
                      "    for (int i = 0; i < n; i++) {\n        copy[i] = v[i];\n    }\n    return copy;\n}\n",
        .function = "duplica", FILES(duplica_files),
        .make = inverter_make, .expect = duplica_expect, .par = 140,
    },
    {
        .id = "filtro", .act = 6, .concept = CONCEPT_HEAP,
        .title = {"Nada fica para trás", "Nothing left behind"},
        .brief = {"Leia n e n valores. Mostre só os pares, do último para o primeiro, cada um seguido de um "
                  "espaço. Guarde-os num bloco do malloc do tamanho certo, e devolva o bloco no fim.",
                  "Read n and n values. Print only the even ones, last to first, each followed by a space. "
                  "Keep them in a malloc block of the right size, and give it back at the end."},
        .hint = {"Todo malloc pede um free. Se o programa para no meio, confira se o bloco tem n * sizeof(int) bytes.",
                 "Every malloc asks for a free. If the program stops midway, check the block has n * sizeof(int) bytes."},
        .starter = "#include <stdio.h>\n#include <stdlib.h>\n\nint main(void) {\n    int n = ler();\n"
                   "    int *pares = malloc(n);\n    int quantos = 0;\n\n    for (int i = 0; i < n; i++) {\n"
                   "        int x = ler();\n        if (x % 2 == 0) {\n            pares[quantos] = x;\n"
                   "            quantos++;\n        }\n    }\n    for (int i = quantos - 1; i >= 0; i--) {\n"
                   "        printf(\"%d \", pares[i]);\n    }\n    printf(\"\\n\");\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n#include <stdlib.h>\n\nint main(void) {\n    int n = ler();\n"
                      "    int *evens = malloc(n);\n    int count = 0;\n\n    for (int i = 0; i < n; i++) {\n"
                      "        int x = ler();\n        if (x % 2 == 0) {\n            evens[count] = x;\n"
                      "            count++;\n        }\n    }\n    for (int i = count - 1; i >= 0; i--) {\n"
                      "        printf(\"%d \", evens[i]);\n    }\n    printf(\"\\n\");\n    return 0;\n}\n",
        .make = filtro_make, .expect = filtro_expect, .need = NEED_HEAP, .par = 110,
    },
};
