#include <stdio.h>
#include <string.h>

#include "core/mission.h"

/* The campaign's missions, Acts 1 to 6. Each one is data: the texts, the
 * starter, a maker of inputs and a reference that computes the answer.
 * Function missions come with a main of their own (teste.c), which reads
 * the arguments with ler() and prints what the player's function did. */

/* --- inputs ------------------------------------------------------------------- */

static int32_t pick(uint32_t *rng, int32_t lo, int32_t hi)
{
    *rng ^= *rng << 13;
    *rng ^= *rng >> 17;
    *rng ^= *rng << 5;
    return lo + (int32_t)(*rng % (uint32_t)(hi - lo + 1));
}

static void add(MissionInput *in, int32_t v)
{
    in->v[in->count++] = v;
}

/* n followed by n values. */
static void add_list(MissionInput *in, uint32_t *rng, int n, int32_t lo, int32_t hi)
{
    add(in, n);
    for (int i = 0; i < n; i++) {
        add(in, pick(rng, lo, hi));
    }
}

/* The first cases are written by hand: the smallest that tell right from
 * almost right. */
typedef struct {
    int count;
    int32_t v[8];
} Fixed;

static bool fixed_case(const Fixed *list, int n, int i, MissionInput *in)
{
    if (i >= n) {
        return false;
    }
    for (int k = 0; k < list[i].count; k++) {
        add(in, list[i].v[k]);
    }
    return true;
}

#define FIXED(list, i, in) fixed_case(list, (int)(sizeof(list) / sizeof(list)[0]), i, in)

static void print_list(const int32_t *v, int n, char *out, size_t size)
{
    size_t used = 0;
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        used += (size_t)snprintf(out + used, size - used, "%d ", (int)v[i]);
    }
    snprintf(out + used, size - used, "\n");
}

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
            add(in, pick(rng, 0, 500));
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
        add(in, pick(rng, -20, 120));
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
        add_list(in, rng, pick(rng, 1, 20), 0, 99);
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
        int n = pick(rng, 0, 20);
        for (int k = 0; k < n; k++) {
            add(in, pick(rng, 60, 140));
        }
        add(in, -1);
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
        add_list(in, rng, pick(rng, 1, 20), -99, i % 2 == 0 ? 99 : -1);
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
    static const Fixed cases[] = {{3, {7, 0, 10}}, {3, {15, 0, 10}}, {3, {-3, 0, 10}}, {3, {5, 5, 5}}};
    if (!FIXED(cases, i, in)) {
        add(in, pick(rng, -50, 50));
        add(in, pick(rng, -30, 0));
        add(in, pick(rng, 0, 30));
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
        add_list(in, rng, pick(rng, 1, 20), 10, 50);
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
        int common = pick(rng, 1, 30);
        add(in, common * pick(rng, 1, 40));
        add(in, common * pick(rng, 1, 40));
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
        add_list(in, rng, i == 3 ? 20 : pick(rng, 1, 20), -50, 50);
    }
}

static void inverter_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t back[MISSION_INPUTS];
    int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        back[i] = in->v[n - i];
    }
    print_list(back, n, out, size);
}

static void ordenar_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 3, 1, 4, 2}}, {2, {1, 7}}, {4, {3, 2, 2, -1}}, {6, {5, 5, 4, 3, 2, 1}}};
    if (!FIXED(cases, i, in)) {
        add_list(in, rng, i == 4 ? 20 : pick(rng, 1, 20), -50, 50);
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
    print_list(v, n, out, size);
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
        add(in, pick(rng, -99, 99));
        add(in, pick(rng, -99, 99));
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
    print_list(in->v + 1, in->count - 1, out, size);
}

static void filtro_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 3, 8, 5, 6}}, {2, {1, 2}}, {3, {2, 1, 3}}, {4, {3, -2, 0, -3}}};
    if (!FIXED(cases, i, in)) {
        add_list(in, rng, pick(rng, 1, 20), -50, 50);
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
    print_list(kept, n, out, size);
}

/* --- the list ----------------------------------------------------------------- */

#define FILES(list) .files = list, .file_count = (int)(sizeof(list) / sizeof(list)[0])

static const Mission missions[] = {
    {
        .id = "acordar", .act = 1, .concept = CONCEPT_VARIABLES,
        .title = {"Acordar o terminal", "Wake the terminal"},
        .brief = {"O terminal do setor 7 está mudo. Calcule quantos ratos estão ativos "
                  "(2 duplas de 2) e mostre a mensagem de restauração.",
                  "Sector 7's terminal is silent. Compute how many rats are active "
                  "(2 pairs of 2) and print the restoration message."},
        .hint = {"Uma variável guarda uma conta: int ratos = 2 * 2;",
                 "A variable can hold a calculation: int ratos = 2 * 2;"},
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
                 "if (t > 70) { ... } else if (t < 10) { ... } else { ... }. '>' does not include 70 itself."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int t = ler();\n\n    if (t > 70) {\n"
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
        .hint = {"for (int i = 0; i < n; i++) repete n vezes, e nenhuma quando n é 0. A soma começa em 0.",
                 "for (int i = 0; i < n; i++) repeats n times, and none when n is 0. The sum starts at 0."},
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
                 "Read before the while and again at the end of each turn: while (x != -1) { ... x = ler(); }"},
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
        .make = alarme_make, .expect = alarme_expect, .par = 55,
    },
    {
        .id = "maior", .act = 2, .concept = CONCEPT_LOOPS,
        .title = {"O pico da noite", "The night's peak"},
        .brief = {"Primeiro a quantidade (pelo menos 1), depois as leituras. Mostre a maior: \"Maior: 9\". "
                  "No inverno, todas podem ser negativas.",
                  "First the count (at least 1), then the readings. Print the largest: \"Maior: 9\". "
                  "In winter they may all be negative."},
        .hint = {"Se maior começa em 0, nenhuma leitura negativa ganha dele. Comece pela primeira leitura.",
                 "If maior starts at 0, no negative reading beats it. Start with the first reading."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int maior = 0;\n\n"
                   "    for (int i = 0; i < n; i++) {\n        int x = ler();\n        if (x > maior) {\n"
                   "            maior = x;\n        }\n    }\n    printf(\"Maior: %d\\n\", maior);\n    return 0;\n}\n",
        .make = maior_make, .expect = maior_expect, .par = 70,
    },
    {
        .id = "limita", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"Válvula de segurança", "Safety valve"},
        .brief = {"Escreva só a função: int limita(int valor, int min, int max). Ela devolve o valor, "
                  "preso entre min e max. O main que a chama já existe, em teste.c.",
                  "Write only the function: int limita(int valor, int min, int max). It returns the value, "
                  "held between min and max. The main that calls it already exists, in teste.c."},
        .hint = {"return encerra a função na hora: if (valor < min) { return min; }",
                 "return ends the function at once: if (valor < min) { return min; }"},
        .starter = "int limita(int valor, int min, int max) {\n"
                   "    if (valor < min) {\n"
                   "        return min;\n"
                   "    }\n"
                   "\n"
                   "    // E quando passa de max?\n"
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
        .hint = {"int v[20] tem índices de 0 a 19. O último dos n valores está em v[n - 1], não em v[n].",
                 "int v[20] has indices 0 to 19. The last of the n values is at v[n - 1], not v[n]."},
        .starter = "#include <stdio.h>\n\nint main(void) {\n    int v[20];\n    int n = ler();\n\n"
                   "    for (int i = 0; i < n; i++) {\n        v[i] = ler();\n    }\n"
                   "    for (int i = n; i >= 0; i--) {\n        printf(\"%d \", v[i]);\n    }\n"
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
        .function = "troca", FILES(troca_files),
        .make = troca_make, .expect = troca_expect, .par = 14,
    },
    {
        .id = "extremos", .act = 5, .concept = CONCEPT_POINTERS,
        .title = {"Duas respostas", "Two answers"},
        .brief = {"Uma função só devolve um valor, mas pode escrever em endereços. Escreva void extremos(int *v, "
                  "int n, int *menor, int *maior), com n de pelo menos 1.",
                  "A function returns only one value, but it can write to addresses. Write void extremos(int *v, "
                  "int n, int *menor, int *maior), with n at least 1."},
        .hint = {"Comece com *menor = v[0] e *maior = v[0]. Depois compare cada v[i] com *menor e *maior.",
                 "Start with *menor = v[0] and *maior = v[0]. Then compare each v[i] with *menor and *maior."},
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
        .make = filtro_make, .expect = filtro_expect, .need = NEED_HEAP, .par = 110,
    },
};

int mission_count(void)
{
    return (int)(sizeof missions / sizeof missions[0]);
}

const Mission *mission_at(int i)
{
    return &missions[i];
}

int mission_find(const char *id)
{
    for (int i = 0; i < mission_count(); i++) {
        if (strcmp(missions[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

void mission_file_name(int mission, char *out, size_t size)
{
    if (mission == 0) {
        snprintf(out, size, "missao1.c"); /* its name since before the campaign */
    } else {
        snprintf(out, size, "missao-%s.c", missions[mission].id);
    }
}
