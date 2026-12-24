/* The exit code and the first functions; what a function can do with an
 * array; matrices of rows on the heap. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

/* --- functions ---------------------------------------------------------------- */

static void saida_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {50}}, {1, {95}}, {1, {90}}, {1, {91}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 180));
    }
}

static void saida_expect(const MissionInput *in, char *out, size_t size)
{
    bool failed = in->v[0] > 90;
    snprintf(out, size, "%s\n" MISSION_EXIT_LINE, failed ? "falha" : "ok", failed);
}

static const VmFile area_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int area(int largura, int altura);\n"
                "int main(void) {\n"
                "    int largura = ler();\n"
                "    int altura = ler();\n"
                "    printf(\"Area: %d\\n\", area(largura, altura));\n"
                "    return 0;\n"
                "}\n"},
};

static void area_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {3, 4}}, {2, {1, 7}}, {2, {5, 5}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 40));
        case_add(in, case_pick(rng, 1, 40));
    }
}

static void area_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "Area: %d\n", (int)(in->v[0] * in->v[1]));
}

static const VmFile senha_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int senha(void);\n"
                "int main(void) {\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        printf(\"%d \", senha());\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void senha_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {3}}, {1, {1}}, {1, {12}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 20));
    }
}

static void senha_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    for (int i = 0; i < in->v[0]; i++) {
        v[i] = i + 1;
    }
    case_print(v, (int)in->v[0], out, size);
}

/* --- arrays and matrices ------------------------------------------------------ */

static const VmFile esteira_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "void gira(int v[], int n);\n"
                "int main(void) {\n"
                "    int v[20];\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        v[i] = ler();\n"
                "    }\n"
                "    gira(v, n);\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        printf(\"%d \", v[i]);\n"
                "    }\n"
                "    printf(\"\\n\");\n"
                "    return 0;\n"
                "}\n"},
};

static void esteira_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 1, 2, 3, 4}}, {2, {1, 7}}, {3, {2, 5, 9}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, i == 3 ? 20 : case_pick(rng, 1, 20), -50, 50);
    }
}

static void esteira_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    int n = (int)in->v[0];
    for (int i = 0; i < n; i++) {
        v[(i + 1) % n] = in->v[i + 1];
    }
    case_print(v, n, out, size);
}

static void transposta_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{8, {2, 3, 1, 2, 3, 4, 5, 6}}, {3, {1, 1, 7}}, {5, {1, 3, 4, 5, 6}}, {6, {2, 2, 1, 2, 3, 4}}};
    if (!FIXED(cases, i, in)) {
        int h = case_pick(rng, 1, 4);
        int w = case_pick(rng, 1, 5);
        case_add(in, h);
        case_add(in, w);
        for (int k = 0; k < h * w; k++) {
            case_add(in, case_pick(rng, 0, 99));
        }
    }
}

static void transposta_expect(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0];
    int w = (int)in->v[1];
    out[0] = 0;
    for (int x = 0; x < w; x++) {
        int32_t line[4];
        for (int y = 0; y < h; y++) {
            line[y] = in->v[2 + y * w + x];
        }
        size_t used = strlen(out);
        case_print(line, h, out + used, size - used);
    }
}

/* --- rows on the heap --------------------------------------------------------- */

static const VmFile linhas_files[] = {
    {"teste.c", "#include <stdio.h>\n"
                "int **cria(int h, int w);\n"
                "void libera(int **m, int h);\n"
                "int main(void) {\n"
                "    int h = ler();\n"
                "    int w = ler();\n"
                "    int **m = cria(h, w);\n"
                "    for (int y = 0; y < h; y++) {\n"
                "        for (int x = 0; x < w; x++) {\n"
                "            m[y][x] = y * w + x;\n"
                "        }\n"
                "    }\n"
                "    for (int y = 0; y < h; y++) {\n"
                "        for (int x = 0; x < w; x++) {\n"
                "            printf(\"%d \", m[y][x]);\n"
                "        }\n"
                "        printf(\"\\n\");\n"
                "    }\n"
                "    libera(m, h);\n"
                "    return 0;\n"
                "}\n"},
};

static void linhas_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {2, 3}}, {2, {1, 1}}, {2, {4, 2}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 5));
        case_add(in, case_pick(rng, 1, 5));
    }
}

static void linhas_expect(const MissionInput *in, char *out, size_t size)
{
    int w = (int)in->v[1];
    out[0] = 0;
    for (int y = 0; y < in->v[0]; y++) {
        int32_t line[5];
        for (int x = 0; x < w; x++) {
            line[x] = y * w + x;
        }
        size_t used = strlen(out);
        case_print(line, w, out + used, size - used);
    }
}

static void pascal_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {4}}, {1, {1}}, {1, {2}}, {1, {10}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 10));
    }
}

static void pascal_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t row[MISSION_INPUTS] = {1};
    out[0] = 0;
    for (int i = 0; i < in->v[0]; i++) {
        for (int j = i; j > 0; j--) {
            row[j] += row[j - 1];
        }
        size_t used = strlen(out);
        case_print(row, i + 1, out + used, size - used);
    }
}

const Mission craft_missions[CRAFT_MISSIONS] = {
    {
        .id = "saida", .act = 1, .concept = CONCEPT_FUNCTIONS,
        .title = {"A resposta da main", "What main answers"},
        .brief = {"Leia a pressão da caldeira. Até 90, mostre \"ok\" e devolva 0. Acima de 90, mostre \"falha\" e devolva 1. "
                  "O terminal escreve [saida: N] com o número que a main devolveu.",
                  "Read the boiler's pressure. Up to 90, print \"ok\" and return 0. Above 90, print \"falha\" and return 1. "
                  "The terminal writes [saida: N] with the number main returned."},
        .hint = {"Dentro do if, depois do printf, escreva return 1; O programa acaba ali e não chega ao return 0; do fim.",
                 "Inside the if, after the printf, write return 1; The program ends there and never reaches the return 0; below."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int pressao = ler();\n"
                   "\n"
                   "    if (pressao > 90) {\n"
                   "        // O terminal não lê textos, só o número.\n"
                   "        printf(\"falha\\n\");\n"
                   "    } else {\n"
                   "        printf(\"ok\\n\");\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int pressure = ler();\n"
                      "\n"
                      "    if (pressure > 90) {\n"
                      "        // The terminal reads no text, only the number.\n"
                      "        printf(\"falha\\n\");\n"
                      "    } else {\n"
                      "        printf(\"ok\\n\");\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        .make = saida_make, .expect = saida_expect, .shows_exit = true, .par = 8,
    },
    {
        .id = "area", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"A primeira função", "The first function"},
        .brief = {"Escreva só a função: int area(int largura, int altura). Ela devolve a área da sala, em azulejos. "
                  "Quem mostra o resultado é a main de teste.c, que já existe e chama a sua função.",
                  "Write only the function: int area(int width, int height). It returns the room's area, in tiles. "
                  "The one that prints the result is the main in teste.c, which already exists and calls your function."},
        .hint = {"Troque o printf por um return: return largura * altura; O valor vai para o lugar da chamada.",
                 "Put a return in place of the printf: return width * height; The value goes to where the call is."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int area(int largura, int altura) {\n"
                   "    int total = largura * altura;\n"
                   "\n"
                   "    // Mostrar é o mesmo que devolver?\n"
                   "    printf(\"%d\\n\", total);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int area(int width, int height) {\n"
                      "    int total = width * height;\n"
                      "\n"
                      "    // Is printing the same as returning?\n"
                      "    printf(\"%d\\n\", total);\n"
                      "    return 0;\n"
                      "}\n",
        .function = "area", FILES(area_files),
        .make = area_make, .expect = area_expect, .par = 12,
    },
    {
        .id = "senha", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"A fila da cantina", "The canteen's line"},
        .brief = {"Escreva int senha(void): a primeira chamada devolve 1, a segunda 2, a terceira 3. A main de teste.c chama "
                  "n vezes. A função precisa se lembrar de quantas senhas já deu.",
                  "Write int senha(void), the ticket machine: the first call returns 1, the second 2, the third 3. The main in "
                  "teste.c calls it n times. The function must remember how many tickets it gave."},
        .hint = {"static int numero = 0; o static faz a variável durar o programa inteiro, e o = 0 só acontece uma vez.",
                 "static int number = 0; static makes the variable last for the whole program, and the = 0 happens only once."},
        .starter = "int senha(void) {\n"
                   "    // Esta variável nasce de novo em cada chamada.\n"
                   "    int numero = 0;\n"
                   "\n"
                   "    numero++;\n"
                   "    return numero;\n"
                   "}\n",
        .starter_en = "int senha(void) {\n"
                      "    // This variable is born again on every call.\n"
                      "    int number = 0;\n"
                      "\n"
                      "    number++;\n"
                      "    return number;\n"
                      "}\n",
        FILES(senha_files),
        .make = senha_make, .expect = senha_expect, .par = 95,
    },
    {
        .id = "esteira", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"A esteira circular", "The circular belt"},
        .brief = {"Escreva void gira(int v[], int n): cada caixa anda uma casa para a direita, e a última volta para o começo. "
                  "1 2 3 4 vira 4 1 2 3. A função muda o vetor de quem chamou.",
                  "Write void gira(int v[], int n): each box moves one cell to the right, and the last goes back to the start. "
                  "1 2 3 4 becomes 4 1 2 3. The function changes the caller's array."},
        .hint = {"Guarde v[n - 1] antes de tudo. Depois ande de trás para frente: for (int i = n - 1; i > 0; i--) v[i] = v[i - 1];",
                 "Keep v[n - 1] before anything else. Then walk backwards: for (int i = n - 1; i > 0; i--) v[i] = v[i - 1];"},
        .starter = "void gira(int v[], int n) {\n"
                   "    // Em que ordem copiar sem apagar ninguém?\n"
                   "    for (int i = 1; i < n; i++) {\n"
                   "        v[i] = v[i - 1];\n"
                   "    }\n"
                   "}\n",
        .starter_en = "void gira(int v[], int n) {\n"
                      "    // In which order to copy and erase nobody?\n"
                      "    for (int i = 1; i < n; i++) {\n"
                      "        v[i] = v[i - 1];\n"
                      "    }\n"
                      "}\n",
        .function = "gira", FILES(esteira_files),
        .make = esteira_make, .expect = esteira_expect, .par = 125,
    },
    {
        .id = "transposta", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"A planilha deitada", "The table on its side"},
        .brief = {"Leia h (até 4), w (até 5) e uma matriz de h linhas e w colunas. Mostre-a deitada: cada coluna vira uma linha. "
                  "1 2 3 / 4 5 6 vira 1 4 / 2 5 / 3 6.",
                  "Read h (up to 4), w (up to 5) and a matrix of h rows and w columns. Print it on its side: each column becomes "
                  "a row. 1 2 3 / 4 5 6 becomes 1 4 / 2 5 / 3 6."},
        .hint = {"Ao mostrar, o laço de fora anda pelas colunas (x < w) e o de dentro pelas linhas (y < h). A casa continua sendo m[y][x].",
                 "When printing, the outer loop walks the columns (x < w) and the inner one the rows (y < h). The cell is still m[y][x]."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int m[4][5];\n"
                   "    int h = ler();\n"
                   "    int w = ler();\n"
                   "    for (int y = 0; y < h; y++) {\n"
                   "        for (int x = 0; x < w; x++) {\n"
                   "            m[y][x] = ler();\n"
                   "        }\n"
                   "    }\n"
                   "\n"
                   "    // Assim ela sai como entrou.\n"
                   "    for (int y = 0; y < h; y++) {\n"
                   "        for (int x = 0; x < w; x++) {\n"
                   "            printf(\"%d \", m[y][x]);\n"
                   "        }\n"
                   "        printf(\"\\n\");\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int m[4][5];\n"
                      "    int h = ler();\n"
                      "    int w = ler();\n"
                      "    for (int y = 0; y < h; y++) {\n"
                      "        for (int x = 0; x < w; x++) {\n"
                      "            m[y][x] = ler();\n"
                      "        }\n"
                      "    }\n"
                      "\n"
                      "    // This prints it the way it came in.\n"
                      "    for (int y = 0; y < h; y++) {\n"
                      "        for (int x = 0; x < w; x++) {\n"
                      "            printf(\"%d \", m[y][x]);\n"
                      "        }\n"
                      "        printf(\"\\n\");\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        .make = transposta_make, .expect = transposta_expect, .par = 70,
    },
    {
        .id = "linhas", .act = 6, .concept = CONCEPT_HEAP,
        .title = {"Uma linha por malloc", "One malloc per row"},
        .brief = {"Escreva int **cria(int h, int w), que devolve uma matriz usada como m[y][x]: um bloco com h ponteiros, e um bloco "
                  "de w inteiros para cada um. E void libera(int **m, int h), que devolve tudo.",
                  "Write int **cria(int h, int w), which returns a matrix used as m[y][x]: a block with h pointers, and a block "
                  "of w ints for each. And void libera(int **m, int h), which gives everything back."},
        .hint = {"Em cria, para cada y: m[y] = malloc(w * sizeof(int)); Em libera, free(m[y]) para cada linha e, só no fim, free(m).",
                 "In cria, for each y: m[y] = malloc(w * sizeof(int)); In libera, free(m[y]) for each row and, only at the end, free(m)."},
        .starter = "#include <stdlib.h>\n"
                   "\n"
                   "int **cria(int h, int w) {\n"
                   "    int **m = malloc(h * sizeof(int *));\n"
                   "\n"
                   "    // m tem h ponteiros. Para onde apontam?\n"
                   "    return m;\n"
                   "}\n"
                   "\n"
                   "void libera(int **m, int h) {\n"
                   "    // Quem devolve cada linha?\n"
                   "    free(m);\n"
                   "}\n",
        .starter_en = "#include <stdlib.h>\n"
                      "\n"
                      "int **cria(int h, int w) {\n"
                      "    int **m = malloc(h * sizeof(int *));\n"
                      "\n"
                      "    // m has h pointers. Where do they point?\n"
                      "    return m;\n"
                      "}\n"
                      "\n"
                      "void libera(int **m, int h) {\n"
                      "    // Who gives each row back?\n"
                      "    free(m);\n"
                      "}\n",
        FILES(linhas_files),
        .make = linhas_make, .expect = linhas_expect, .need = NEED_HEAP, .par = 135,
    },
    {
        .id = "pascal", .act = 6, .concept = CONCEPT_HEAP,
        .title = {"O triângulo de Pascal", "Pascal's triangle"},
        .brief = {"Leia n (de 1 a 10) e mostre n linhas do triângulo de Pascal. As pontas valem 1, e cada número do meio é a soma "
                  "dos dois acima dele. A linha i mora num bloco próprio, com i + 1 inteiros.",
                  "Read n (1 to 10) and print n rows of Pascal's triangle. The ends are 1, and each number in the middle is the sum "
                  "of the two above it. Row i lives in a block of its own, with i + 1 ints."},
        .hint = {"Se j > 0 e j < i, t[i][j] = t[i - 1][j - 1] + t[i - 1][j]; Se não, é 1.",
                 "If j > 0 and j < i, t[i][j] = t[i - 1][j - 1] + t[i - 1][j]; Otherwise it is 1."},
        .starter = "#include <stdio.h>\n"
                   "#include <stdlib.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = ler();\n"
                   "    int **t = malloc(n * sizeof(int *));\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        t[i] = malloc((i + 1) * sizeof(int));\n"
                   "        for (int j = 0; j <= i; j++) {\n"
                   "            // Só as pontas valem 1.\n"
                   "            t[i][j] = 1;\n"
                   "            printf(\"%d \", t[i][j]);\n"
                   "        }\n"
                   "        printf(\"\\n\");\n"
                   "    }\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        free(t[i]);\n"
                   "    }\n"
                   "    free(t);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "#include <stdlib.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = ler();\n"
                      "    int **t = malloc(n * sizeof(int *));\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        t[i] = malloc((i + 1) * sizeof(int));\n"
                      "        for (int j = 0; j <= i; j++) {\n"
                      "            // Only the ends are 1.\n"
                      "            t[i][j] = 1;\n"
                      "            printf(\"%d \", t[i][j]);\n"
                      "        }\n"
                      "        printf(\"\\n\");\n"
                      "    }\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        free(t[i]);\n"
                      "    }\n"
                      "    free(t);\n"
                      "    return 0;\n"
                      "}\n",
        .make = pascal_make, .expect = pascal_expect, .need = NEED_HEAP, .par = 170,
    },
};
