/* Acts 3 and 4: functions, files and arrays. */
#include <stdio.h>

#include "core/campaign_parts.h"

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

void inverter_make(int i, uint32_t *rng, MissionInput *in)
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

const Mission function_missions[FUNCTION_MISSIONS] = {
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
};
