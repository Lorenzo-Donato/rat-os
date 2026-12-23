/* Acts 1 and 2: variables, conditions and loops. */
#include <stdio.h>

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

void maior_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 2, 9, 4}}, {3, {2, -7, -3}}, {2, {1, -5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -99, i % 2 == 0 ? 99 : -1);
    }
}

int largest(const int32_t *v, int n)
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

/* --- the list ----------------------------------------------------------------- */


const Mission basic_missions[BASIC_MISSIONS] = {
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
};
