#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* The campaign's missions, Acts 1 to 6; Act 7 is in campaign_structures.c. Each one is data: the texts, the
 * starter, a maker of inputs and a reference that computes the answer.
 * Function missions come with a main of their own (teste.c), which reads
 * the arguments with ler() and prints what the player's function did. */

/* --- Act 1: fundamentals ------------------------------------------------------ */

static void acordar_expect(const MissionInput *in, char *out, size_t size)
{
    (void)in;
    snprintf(out, size, "Terminal restaurado: 4 ratos.\n");
}

static void racao_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {3, 6, 9}}, {3, {1, 1, 2}}, {3, {0, 0, 0}}};
    if (!FIXED(cases, i, in)) {
        for (int k = 0; k < 3; k++) {
            case_add(in, case_pick(rng, 0, 500));
        }
    }
}

static void racao_expect(const MissionInput *in, char *out, size_t size)
{
    int total = in->v[0] + in->v[1] + in->v[2];
    snprintf(out, size, "Total: %d\nMedia: %d\n", total, total / 3);
}

static void porta_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {50}}, {1, {71}}, {1, {9}}, {1, {70}}, {1, {10}}, {1, {-5}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -20, 120));
    }
}

static void porta_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%s\n", in->v[0] > 70 ? "ventilar" : in->v[0] < 10 ? "aquecer" : "ok");
}

/* --- Act 2: automation -------------------------------------------------------- */

static void ronda_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 5, 1, 4}}, {1, {0}}, {2, {1, 8}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), 0, 99);
    }
}

static void ronda_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        sum += in->v[i];
    }
    snprintf(out, size, "Soma: %d\n", sum);
}

static void alarme_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {120, 40, 101, 100, -1}}, {1, {-1}}, {2, {100, -1}}};
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 0, 20);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 60, 140));
        }
        case_add(in, -1);
    }
}

static void alarme_expect(const MissionInput *in, char *out, size_t size)
{
    int count = 0;
    for (int i = 0; in->v[i] != -1; i++) {
        count += in->v[i] > 100;
    }
    snprintf(out, size, "Alarmes: %d\n", count);
}

static void maior_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 2, 9, 4}}, {3, {2, -7, -3}}, {2, {1, -5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -99, i % 2 == 0 ? 99 : -1);
    }
}

static int largest(const int32_t *v, int n)
{
    int max = v[0];
    for (int i = 1; i < n; i++) {
        max = v[i] > max ? v[i] : max;
    }
    return max;
}

static void maior_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "Maior: %d\n", largest(in->v + 1, in->count - 1));
}

/* --- Act 3: functions and modules --------------------------------------------- */

static const VmFile limita_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int limita(int valor, int min, int max);\n"
                "int main(void) {\n"
                "    int valor = ler();\n"
                "    int min = ler();\n"
                "    int max = ler();\n"
                "    printf(\"%d\\n\", limita(valor, min, max));\n"
                "    return 0;\n"
                "}\n"},
};

static void limita_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {7, 0, 10}}, {3, {15, 0, 10}}, {3, {-3, 0, 10}}, {3, {5, 5, 5}}, {3, {18, 0, 16}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -50, 50));
        case_add(in, case_pick(rng, -30, 0));
        case_add(in, case_pick(rng, 0, 30));
    }
}

static void limita_expect(const MissionInput *in, char *out, size_t size)
{
    int v = in->v[0];
    snprintf(out, size, "%d\n", (int)(v < in->v[1] ? in->v[1] : v > in->v[2] ? in->v[2] : v));
}

static const VmFile salas_files[] = {
    {"sensores.h", "#ifndef SENSORES_H\n"
                   "#define SENSORES_H\n"
                   "int quantas_salas(void);\n"
                   "int temperatura(void);\n"
                   "#endif\n"},
    {"sensores.c", "#include \"sensores.h\"\n"
                   "int quantas_salas(void) { return ler(); }\n"
                   "int temperatura(void) { return ler(); }\n"},
};

static void salas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 20, 31, 30}}, {2, {1, 30}}, {3, {2, 45, 50}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), 10, 50);
    }
}

static void salas_expect(const MissionInput *in, char *out, size_t size)
{
    int hot = 0;
    for (int i = 1; i < in->count; i++) {
        hot += in->v[i] > 30;
    }
    snprintf(out, size, "Salas quentes: %d de %d\n", hot, in->count - 1);
}

static const VmFile mdc_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int mdc(int a, int b);\n"
                "int main(void) {\n"
                "    int a = ler();\n"
                "    int b = ler();\n"
                "    printf(\"%d\\n\", mdc(a, b));\n"
                "    return 0;\n"
                "}\n"},
};

static void mdc_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {12, 8}}, {2, {7, 7}}, {2, {9, 0}}, {2, {6, 18}}, {2, {13, 5}}};
    if (!FIXED(cases, i, in)) {
        int common = case_pick(rng, 1, 30);
        case_add(in, common * case_pick(rng, 1, 40));
        case_add(in, common * case_pick(rng, 1, 40));
    }
}

static void mdc_expect(const MissionInput *in, char *out, size_t size)
{
    int a = in->v[0];
    int b = in->v[1];
    while (b != 0) {
        int rest = a % b;
        a = b;
        b = rest;
    }
    snprintf(out, size, "%d\n", a);
}

/* --- Act 4: arrays ------------------------------------------------------------ */

static void inverter_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 1, 2, 3}}, {2, {1, 7}}, {5, {4, 4, 0, 0, 9}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, i == 3 ? 20 : case_pick(rng, 1, 20), -50, 50);
    }
}

static void inverter_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t back[MISSION_INPUTS];
    int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        back[i] = in->v[n - i];
    }
    case_print(back, n, out, size);
}

static void ordenar_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 3, 1, 4, 2}}, {2, {1, 7}}, {4, {3, 2, 2, -1}}, {6, {5, 5, 4, 3, 2, 1}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, i == 4 ? 20 : case_pick(rng, 1, 20), -50, 50);
    }
}

static void ordenar_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        int k = i;
        while (k > 0 && v[k - 1] > in->v[i + 1]) {
            v[k] = v[k - 1];
            k--;
        }
        v[k] = in->v[i + 1];
    }
    case_print(v, n, out, size);
}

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

/* --- the list ----------------------------------------------------------------- */


static const Mission missions[] = {
    {
        .id = "acordar", .act = 1, .concept = CONCEPT_VARIABLES,
        .title = {"Acordar o terminal", "Wake the terminal"},
        .brief = {"O terminal do setor 7 está mudo. Calcule quantos ratos estão ativos "
                  "(2 duplas de 2) e mostre a mensagem de restauração.",
                  "Sector 7's terminal is silent. Compute how many rats are active "
                  "(2 pairs of 2) and print the restoration message."},
        .hint = {"Uma variável guarda uma conta: int ratos = 2 * 2;",
                 "A variable can hold a calculation: int rats = 2 * 2;"},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    // São 2 duplas de 2 ratos. Faça a conta aqui:\n"
                   "    int ratos = 0;\n"
                   "\n"
                   "    printf(\"Terminal restaurado: %d ratos.\\n\",\n"
                   "           ratos);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    // There are 2 pairs of 2 rats. Compute it here:\n"
                      "    int rats = 0;\n"
                      "\n"
                      "    printf(\"Terminal restaurado: %d ratos.\\n\",\n"
                      "           rats);\n"
                      "    return 0;\n"
                      "}\n",
        .expect = acordar_expect, .need = NEED_SHOWN_VARIABLE, .par = 20,
    },
    {
        .id = "racao", .act = 1, .concept = CONCEPT_VARIABLES,
        .title = {"Dividir a ração", "Split the rations"},
        .brief = {"Três depósitos informam quantos grãos têm: chame ler() três vezes. "
                  "Mostre o total e a média inteira, uma por linha: \"Total: 18\" e \"Media: 6\".",
                  "Three depots report their grain: call ler() three times. "
                  "Print the total and the whole average, one per line: \"Total: 18\" and \"Media: 6\"."},
        .hint = {"Cada ler() devolve o próximo valor: guarde cada um numa variável. A divisão de int joga fora o resto.",
                 "Each ler() returns the next value: keep each in a variable. int division drops the remainder."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int a = ler();\n"
                   "\n"
                   "    // Faltam dois depósitos.\n"
                   "\n"
                   "    printf(\"Total: %d\\n\", a);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int first = ler();\n"
                      "\n"
                      "    // Two depots are still missing.\n"
                      "\n"
                      "    printf(\"Total: %d\\n\", first);\n"
                      "    return 0;\n"
                      "}\n",
        .make = racao_make, .expect = racao_expect, .par = 12,
    },
    {
        .id = "porta", .act = 1, .concept = CONCEPT_CONDITIONS,
        .title = {"A porta térmica", "The thermal door"},
        .brief = {"ler() devolve a temperatura. Acima de 70, mostre \"ventilar\". Abaixo de 10, \"aquecer\". "
                  "No resto, \"ok\". Cuidado com os limites: 70 e 10 ainda são \"ok\".",
                  "ler() returns the temperature. Above 70, print \"ventilar\". Below 10, \"aquecer\". "
                  "Otherwise \"ok\". Mind the limits: 70 and 10 are still \"ok\"."},
        .hint = {"if (t > 70) { ... } else if (t < 10) { ... } else { ... }. '>' não inclui o próprio 70.",
                 "if (temp > 70) { ... } else if (temp < 10) { ... } else { ... }. '>' does not include 70 itself."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int t = ler();\n\n    if (t > 70) {\n"
                   "        printf(\"ventilar\\n\");\n    }\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n\nint main(void) {\n    int temp = ler();\n\n    if (temp > 70) {\n"
                      "        printf(\"ventilar\\n\");\n    }\n    return 0;\n}\n",
        .make = porta_make, .expect = porta_expect, .par = 8,
    },
    {
        .id = "ronda", .act = 2, .concept = CONCEPT_LOOPS,
        .title = {"A ronda dos sensores", "The sensor round"},
        .brief = {"A primeira leitura diz quantos sensores existem. Leia todos e mostre a soma: \"Soma: 10\". "
                  "Pode não haver nenhum.",
                  "The first reading says how many sensors there are. Read them all and print the sum: \"Soma: 10\". "
                  "There may be none."},
        .hint = {"for (int i = 0; i < n; i++) repete n vezes, e nenhuma quando n é 0. A soma começa em 0. Marque a soma com Ctrl+B, rode F5 e avance com Ctrl+J.",
                 "for (int i = 0; i < n; i++) repeats n times, and none when n is 0. sum starts at 0. Mark the addition with Ctrl+B, run F5 and advance with Ctrl+J."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = ler();\n"
                   "    int soma = 0;\n"
                   "\n"
                   "    // Repita n vezes: leia um sensor e some.\n"
                   "    soma = soma + n;\n"
                   "\n"
                   "    printf(\"Soma: %d\\n\", soma);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = ler();\n"
                      "    int sum = 0;\n"
                      "\n"
                      "    // Repeat n times: read a sensor and add it.\n"
                      "    sum = sum + n;\n"
                      "\n"
                      "    printf(\"Soma: %d\\n\", sum);\n"
                      "    return 0;\n"
                      "}\n",
        .make = ronda_make, .expect = ronda_expect, .par = 45,
    },
    {
        .id = "alarme", .act = 2, .concept = CONCEPT_LOOPS,
        .title = {"Até o silêncio", "Until silence"},
        .brief = {"Agora ninguém diz quantas leituras virão: a leitura -1 encerra. "
                  "Conte as que passam de 100 e mostre \"Alarmes: 2\".",
                  "Now nobody says how many readings will come: -1 ends them. "
                  "Count the ones above 100 and print \"Alarmes: 2\"."},
        .hint = {"Leia antes do while e de novo no fim de cada volta: while (x != -1) { ... x = ler(); }",
                 "Read before the while and again at the end of each turn: while (reading != -1) { ... reading = ler(); }"},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int alarmes = 0;\n"
                   "    int x = ler();\n"
                   "\n"
                   "    while (x != -1) {\n"
                   "        // Conte o alarme, e leia a próxima.\n"
                   "        x = -1;\n"
                   "    }\n"
                   "\n"
                   "    printf(\"Alarmes: %d\\n\", alarmes);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int alarms = 0;\n"
                      "    int reading = ler();\n"
                      "\n"
                      "    while (reading != -1) {\n"
                      "        // Count the alarm, then read the next one.\n"
                      "        reading = -1;\n"
                      "    }\n"
                      "\n"
                      "    printf(\"Alarmes: %d\\n\", alarms);\n"
                      "    return 0;\n"
                      "}\n",
        .make = alarme_make, .expect = alarme_expect, .par = 55,
    },
    {
        .id = "maior", .act = 2, .concept = CONCEPT_LOOPS,
        .title = {"O pico da noite", "The night's peak"},
        .brief = {"Primeiro a quantidade (pelo menos 1), depois as leituras. Mostre a maior: \"Maior: 9\". "
                  "No inverno, todas podem ser negativas. Na Arena, o destaque também usa um máximo, o da prioridade.",
                  "First the count (at least 1), then the readings. Print the largest: \"Maior: 9\". "
                  "In winter they may all be negative. The Arena highlight also tracks a maximum, the highest priority."},
        .hint = {"Se maior começa em 0, nenhuma leitura negativa ganha dele. Comece pela primeira leitura.",
                 "If largest starts at 0, no negative reading beats it. Start with the first reading."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int maior = 0;\n\n"
                   "    for (int i = 0; i < n; i++) {\n        int x = ler();\n        if (x > maior) {\n"
                   "            maior = x;\n        }\n    }\n    printf(\"Maior: %d\\n\", maior);\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int largest = 0;\n\n"
                      "    for (int i = 0; i < n; i++) {\n        int x = ler();\n        if (x > largest) {\n"
                      "            largest = x;\n        }\n    }\n    printf(\"Maior: %d\\n\", largest);\n    return 0;\n}\n",
        .make = maior_make, .expect = maior_expect, .par = 70,
    },
    {
        .id = "limita", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"Válvula de segurança", "Safety valve"},
        .brief = {"Escreva só a função: int limita(int valor, int min, int max). Ela devolve o valor, "
                  "preso entre min e max. Uma torre com 15 de vida recebe 3 de reparo e para em 16. O main que a chama já existe, em teste.c.",
                  "Write only the function: int limita(int value, int min, int max). It returns value, "
                  "clamped between min and max. A tower with 15 health gains 3 from repair and stops at 16. The main that calls it already exists in teste.c."},
        .hint = {"return encerra a função na hora: if (valor < min) { return min; }",
                 "return ends the function at once: if (value < min) { return min; }"},
        .starter = "int limita(int valor, int min, int max) {\n"
                   "    if (valor < min) {\n"
                   "        return min;\n"
                   "    }\n"
                   "\n"
                   "    // E quando passa de max?\n"
                   "    return max;\n"
                   "}\n",
        .starter_en = "int limita(int value, int min, int max) {\n"
                      "    if (value < min) {\n"
                      "        return min;\n"
                      "    }\n"
                      "\n"
                      "    // What when it exceeds max?\n"
                      "    return max;\n"
                      "}\n",
        .function = "limita", FILES(limita_files),
        .make = limita_make, .expect = limita_expect, .par = 16,
    },
    {
        .id = "salas", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"O módulo dos outros", "Somebody else's module"},
        .brief = {"Outro operador escreveu sensores.c. O cabeçalho sensores.h declara quantas_salas() e "
                  "temperatura(), que devolve a próxima sala. Mostre quantas passam de 30: \"Salas quentes: 1 de 3\".",
                  "Another operator wrote sensores.c. The header sensores.h declares quantas_salas() and "
                  "temperatura(), which returns the next room. Print how many are above 30: \"Salas quentes: 1 de 3\"."},
        .hint = {"#include \"sensores.h\" traz as declarações; o código de sensores.c entra na ligação.",
                 "#include \"sensores.h\" brings the declarations; the code in sensores.c joins at link time."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "// O compilador não conhece quantas_salas().\n"
                   "// Falta incluir o cabeçalho que a declara.\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = quantas_salas();\n"
                   "    int quentes = 0;\n"
                   "\n"
                   "    printf(\"Salas quentes: %d de %d\\n\",\n"
                   "           quentes, n);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "// The compiler does not know quantas_salas().\n"
                      "// Include the header that declares it.\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = quantas_salas();\n"
                      "    int hot = 0;\n"
                      "\n"
                      "    printf(\"Salas quentes: %d de %d\\n\",\n"
                      "           hot, n);\n"
                      "    return 0;\n"
                      "}\n",
        FILES(salas_files),
        .make = salas_make, .expect = salas_expect, .need = NEED_HEADER, .par = 85,
    },
    {
        .id = "mdc", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"Turnos em sincronia", "Shifts in step"},
        .brief = {"Duas rondas têm a e b minutos. Escreva int mdc(int a, int b): o maior número que divide "
                  "os dois. mdc(9, 0) é 9. Com laço ou chamando a si mesma, tanto faz.",
                  "Two rounds take a and b minutes. Write int mdc(int a, int b): the largest number that divides "
                  "both. mdc(9, 0) is 9. With a loop or calling itself, either works."},
        .hint = {"Quem divide a e b também divide b e a % b. Quando b chega a 0, a resposta é a.",
                 "What divides a and b also divides b and a % b. When b reaches 0, the answer is a."},
        .starter = "int mdc(int a, int b) {\n"
                   "    if (b == 0) {\n"
                   "        return a;\n"
                   "    }\n"
                   "\n"
                   "    // Que par menor tem a mesma resposta?\n"
                   "    return 1;\n"
                   "}\n",
        .starter_en = "int mdc(int a, int b) {\n"
                      "    if (b == 0) {\n"
                      "        return a;\n"
                      "    }\n"
                      "\n"
                      "    // Which smaller pair has the same answer?\n"
                      "    return 1;\n"
                      "}\n",
        .function = "mdc", FILES(mdc_files),
        .make = mdc_make, .expect = mdc_expect, .par = 28,
    },
    {
        .id = "inverter", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"A fita ao contrário", "The tape in reverse"},
        .brief = {"Leia n (de 1 a 20) e depois n valores. Mostre todos de trás para frente, cada um seguido "
                  "de um espaço, e uma quebra de linha no fim: \"3 2 1 \\n\".",
                  "Read n (1 to 20) and then n values. Print them all backwards, each followed by a space, "
                  "and a line break at the end: \"3 2 1 \\n\"."},
        .hint = {"int v[20] tem índices de 0 a 19. O último dos n valores está em v[n - 1], não em v[n]. Use um índice por valor, como ao guardar x e y na Arena.",
                 "int v[20] has indices 0 to 19. The last of the n values is at v[n - 1], not v[n]. Give each value its own index, as when storing x and y in the Arena."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int v[20];\n    int n = ler();\n\n"
                   "    for (int i = 0; i < n; i++) {\n        v[i] = ler();\n    }\n"
                   "    for (int i = n; i >= 0; i--) {\n        printf(\"%d \", v[i]);\n    }\n"
                   "    printf(\"\\n\");\n    return 0;\n}\n",
        .starter_en = "#include <stdio.h>\n\nint main(void) {\n    int vals[20];\n    int n = ler();\n\n"
                      "    for (int i = 0; i < n; i++) {\n        vals[i] = ler();\n    }\n"
                      "    for (int i = n; i >= 0; i--) {\n        printf(\"%d \", vals[i]);\n    }\n"
                      "    printf(\"\\n\");\n    return 0;\n}\n",
        .make = inverter_make, .expect = inverter_expect, .par = 85,
    },
    {
        .id = "ordenar", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"Fila por tamanho", "Line up by size"},
        .brief = {"Leia n (de 1 a 20) e n valores. Mostre do menor para o maior, cada um seguido de um "
                  "espaço. Use F7 para ver o vetor mudar a cada passo.",
                  "Read n (1 to 20) and n values. Print them from smallest to largest, each followed by a "
                  "space. Press F7 to watch the array change at each step."},
        .hint = {"Compare vizinhos e troque os que estão fora de ordem. Depois de n - 1 passadas, não sobra nenhum.",
                 "Compare neighbors and swap the ones out of order. After n - 1 passes none is left."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int v[20];\n"
                   "    int n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        v[i] = ler();\n"
                   "    }\n"
                   "\n"
                   "    // Uma passada: troca os vizinhos fora de ordem.\n"
                   "    // Uma só basta?\n"
                   "    for (int i = 0; i < n - 1; i++) {\n"
                   "        if (v[i] > v[i + 1]) {\n"
                   "            int t = v[i];\n"
                   "            v[i] = v[i + 1];\n"
                   "            v[i + 1] = t;\n"
                   "        }\n"
                   "    }\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        printf(\"%d \", v[i]);\n"
                   "    }\n"
                   "    printf(\"\\n\");\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int v[20];\n"
                      "    int n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        v[i] = ler();\n"
                      "    }\n"
                      "\n"
                      "    // One pass: swaps out-of-order neighbors.\n"
                      "    // Is a single pass enough?\n"
                      "    for (int i = 0; i < n - 1; i++) {\n"
                      "        if (v[i] > v[i + 1]) {\n"
                      "            int tmp = v[i];\n"
                      "            v[i] = v[i + 1];\n"
                      "            v[i + 1] = tmp;\n"
                      "        }\n"
                      "    }\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        printf(\"%d \", v[i]);\n"
                      "    }\n"
                      "    printf(\"\\n\");\n"
                      "    return 0;\n"
                      "}\n",
        .make = ordenar_make, .expect = ordenar_expect, .par = 420,
    },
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

#define OWN_MISSIONS ((int)(sizeof missions / sizeof missions[0]))

static const Mission *const ordered[] = {
    /* Act 1 */
    &missions[0], &missions[1], &missions[2], &bridge_missions[0],
    /* Act 2 */
    &missions[3], &missions[4], &missions[5],
    /* Act 3 */
    &missions[6], &missions[7], &missions[8],
    /* Act 4 */
    &bridge_missions[1], &missions[9], &bridge_missions[2], &missions[10], &bridge_missions[3],
    /* Act 5 */
    &bridge_missions[4], &missions[11], &missions[12], &bridge_missions[5],
    /* Act 6 */
    &missions[13], &bridge_missions[6], &missions[14], &bridge_missions[7],
    /* Act 7 */
    &structure_missions[0], &structure_missions[1], &structure_missions[2],
    &structure_missions[3], &structure_missions[4], &bridge_missions[8],
    &structure_missions[5], &structure_missions[6], &structure_missions[7],
    &structure_missions[8], &structure_missions[9], &structure_missions[10],
    /* Act 9 */
    &algorithm_missions[0], &algorithm_missions[1], &algorithm_missions[2],
    &algorithm_missions[3], &algorithm_missions[4], &algorithm_missions[5],
    &algorithm_missions[6],
};

_Static_assert((int)(sizeof ordered / sizeof ordered[0]) ==
                   OWN_MISSIONS + STRUCTURE_MISSIONS + ALGORITHM_MISSIONS + BRIDGE_MISSIONS,
               "ordered[] must list every mission exactly once");

int mission_count(void)
{
    return (int)(sizeof ordered / sizeof ordered[0]);
}

const Mission *mission_at(int i)
{
    return ordered[i];
}

int mission_find(const char *id)
{
    for (int i = 0; i < mission_count(); i++) {
        if (strcmp(mission_at(i)->id, id) == 0) {
            return i;
        }
    }
    return -1;
}

const char *mission_starter(const Mission *m, Lang lang)
{
    if (m == NULL) return "";
    return (lang == LANG_EN && m->starter_en != NULL) ? m->starter_en : m->starter;
}

void mission_file_name(int mission, char *out, size_t size)
{
    if (mission == 0) {
        snprintf(out, size, "missao1.c"); /* its name since before the campaign */
    } else {
        snprintf(out, size, "missao-%s.c", mission_at(mission)->id);
    }
}
