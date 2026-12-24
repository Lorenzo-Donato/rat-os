/* Drawings made with loops: the staircase, the pyramid, the diamond and a
 * canvas of characters. The spaces are part of the answer. */
#include <stdio.h>

#include "core/campaign_parts.h"

static void size_make(int i, uint32_t *rng, MissionInput *in, int most)
{
    static const Fixed cases[] = {{1, {3}}, {1, {1}}, {1, {2}}, {1, {5}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, most));
    }
}

static void lines_make(int i, uint32_t *rng, MissionInput *in) { size_make(i, rng, in, 9); }
static void halves_make(int i, uint32_t *rng, MissionInput *in) { size_make(i, rng, in, 7); }

static void escada_expect(const MissionInput *in, char *out, size_t size)
{
    out[0] = 0;
    for (int i = 1; i <= in->v[0]; i++) {
        case_line(0, '*', i, out, size);
    }
}

static void piramide_expect(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        case_line(n - 1 - i, '#', 2 * i + 1, out, size);
    }
}

static void losango_expect(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0];
    out[0] = 0;
    for (int i = 1 - n; i < n; i++) {
        int blanks = i < 0 ? -i : i;
        case_line(blanks, '*', 2 * (n - blanks) - 1, out, size);
    }
}

static void tela_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {4, 6, 1, 3}}, {4, {3, 3, 1, 1}}, {4, {5, 4, 3, 1}}};
    if (!FIXED(cases, i, in)) {
        int h = case_pick(rng, 3, 7);
        int w = case_pick(rng, 3, 9);
        case_add(in, h);
        case_add(in, w);
        case_add(in, case_pick(rng, 1, h - 2));
        case_add(in, case_pick(rng, 1, w - 2));
    }
}

static void tela_expect(const MissionInput *in, char *out, size_t size)
{
    case_canvas(in, true, true, true, out, size);
}

const Mission pattern_missions[PATTERN_MISSIONS] = {
    {
        .id = "escada", .act = 2, .concept = CONCEPT_LOOPS,
        .title = {"A escada de asteriscos", "The staircase of stars"},
        .brief = {"Leia n (de 1 a 9) e desenhe uma escada de n linhas: a primeira tem 1 asterisco, a segunda tem 2, "
                  "e a última tem n. Um laço conta as linhas, e outro, dentro dele, desenha cada uma.",
                  "Read n (1 to 9) and draw a staircase of n lines: the first has 1 star, the second has 2, "
                  "and the last has n. One loop counts the lines, and another, inside it, draws each one."},
        .hint = {"for (int j = 1; j <= i; j++) { printf(\"*\"); } desenha a linha i. O \\n vem depois desse laço, uma vez por linha.",
                 "for (int j = 1; j <= i; j++) { printf(\"*\"); } draws line i. The \\n comes after that loop, once per line."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int i = 1; i <= n; i++) {\n"
                   "        // A linha i precisa de i asteriscos.\n"
                   "        printf(\"*\");\n"
                   "        printf(\"\\n\");\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int i = 1; i <= n; i++) {\n"
                      "        // Line i needs i stars.\n"
                      "        printf(\"*\");\n"
                      "        printf(\"\\n\");\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        .make = lines_make, .expect = escada_expect, .drawing = true, .par = 100,
    },
    {
        .id = "piramide", .act = 2, .concept = CONCEPT_LOOPS,
        .title = {"A pirâmide de caixas", "The pyramid of boxes"},
        .brief = {"Leia n (de 1 a 9) e desenhe uma pirâmide de # com n linhas, centrada. A linha de cima tem 1 caixa, "
                  "a próxima 3, depois 5. Antes das caixas vão espaços: a última linha não tem nenhum.",
                  "Read n (1 to 9) and draw a centered pyramid of # with n lines. The top line has 1 box, "
                  "the next has 3, then 5. Spaces go before the boxes: the last line has none."},
        .hint = {"Conte as linhas a partir de 0. A linha i tem n - 1 - i espaços e depois 2 * i + 1 caixas: dois laços, um após o outro, e um \\n.",
                 "Count the lines from 0. Line i has n - 1 - i spaces and then 2 * i + 1 boxes: two loops, one after the other, and a \\n."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        // Quantos espaços vêm antes?\n"
                   "        for (int j = 0; j < 2 * i + 1; j++) {\n"
                   "            printf(\"#\");\n"
                   "        }\n"
                   "        printf(\"\\n\");\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        // How many spaces come first?\n"
                      "        for (int j = 0; j < 2 * i + 1; j++) {\n"
                      "            printf(\"#\");\n"
                      "        }\n"
                      "        printf(\"\\n\");\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        .make = lines_make, .expect = piramide_expect, .drawing = true, .par = 115,
    },
    {
        .id = "losango", .act = 3, .concept = CONCEPT_FUNCTIONS,
        .title = {"O losango em duas partes", "Two halves, one diamond"},
        .brief = {"Leia n (de 1 a 7) e desenhe um losango de asteriscos: a pirâmide de n linhas e, depois, a mesma de cabeça "
                  "para baixo, sem repetir a linha do meio. A função linha já desenha uma linha: use-a nas duas metades.",
                  "Read n (1 to 7) and draw a diamond of stars: the pyramid of n lines and then the same one upside down, "
                  "without repeating the middle line. The function linha already draws one line: use it in both halves."},
        .hint = {"A segunda metade é o mesmo laço descendo: for (int i = n - 1; i >= 1; i--), com a mesma chamada linha(n - i, 2 * i - 1).",
                 "The second half is the same loop going down: for (int i = n - 1; i >= 1; i--), with the same call linha(n - i, 2 * i - 1)."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "void linha(int espacos, int cheios) {\n"
                   "    for (int j = 0; j < espacos; j++) {\n"
                   "        printf(\" \");\n"
                   "    }\n"
                   "    for (int j = 0; j < cheios; j++) {\n"
                   "        printf(\"*\");\n"
                   "    }\n"
                   "    printf(\"\\n\");\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    int n = ler();\n"
                   "\n"
                   "    for (int i = 1; i <= n; i++) {\n"
                   "        linha(n - i, 2 * i - 1);\n"
                   "    }\n"
                   "    // Falta a metade de baixo.\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "void linha(int blanks, int stars) {\n"
                      "    for (int j = 0; j < blanks; j++) {\n"
                      "        printf(\" \");\n"
                      "    }\n"
                      "    for (int j = 0; j < stars; j++) {\n"
                      "        printf(\"*\");\n"
                      "    }\n"
                      "    printf(\"\\n\");\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    int n = ler();\n"
                      "\n"
                      "    for (int i = 1; i <= n; i++) {\n"
                      "        linha(n - i, 2 * i - 1);\n"
                      "    }\n"
                      "    // The lower half is missing.\n"
                      "    return 0;\n"
                      "}\n",
        .make = halves_make, .expect = losango_expect, .drawing = true, .par = 130,
    },
    {
        .id = "tela", .act = 4, .concept = CONCEPT_ARRAYS,
        .title = {"A tela de caracteres", "A canvas of characters"},
        .brief = {"Leia h, w (de 3 a 9), y e x. Numa matriz de char, desenhe uma sala: # em toda a borda, ponto no chão "
                  "e R na casa [y][x], onde está o rato. Só depois mostre a matriz, uma linha por vez.",
                  "Read h, w (3 to 9), y and x. In a matrix of char, draw a room: # all around the edge, a dot on the floor "
                  "and R at cell [y][x], where the rat is. Only then print the matrix, one line at a time."},
        .hint = {"Uma casa é da borda se i == 0, i == h - 1, j == 0 ou j == w - 1. Junte as quatro perguntas com || num if só.",
                 "A cell is on the edge if i == 0, i == h - 1, j == 0 or j == w - 1. Join the four questions with || in a single if."},
        .starter = "#include <stdio.h>\n"
                   "\n"
                   "int main(void) {\n"
                   "    char tela[9][9];\n"
                   "    int h = ler();\n"
                   "    int w = ler();\n"
                   "    int y = ler();\n"
                   "    int x = ler();\n"
                   "\n"
                   "    for (int i = 0; i < h; i++) {\n"
                   "        for (int j = 0; j < w; j++) {\n"
                   "            // E quando a casa é da borda?\n"
                   "            tela[i][j] = '.';\n"
                   "        }\n"
                   "    }\n"
                   "    tela[y][x] = 'R';\n"
                   "\n"
                   "    for (int i = 0; i < h; i++) {\n"
                   "        for (int j = 0; j < w; j++) {\n"
                   "            printf(\"%c\", tela[i][j]);\n"
                   "        }\n"
                   "        printf(\"\\n\");\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "\n"
                      "int main(void) {\n"
                      "    char canvas[9][9];\n"
                      "    int h = ler();\n"
                      "    int w = ler();\n"
                      "    int y = ler();\n"
                      "    int x = ler();\n"
                      "\n"
                      "    for (int i = 0; i < h; i++) {\n"
                      "        for (int j = 0; j < w; j++) {\n"
                      "            // What if the cell is on the edge?\n"
                      "            canvas[i][j] = '.';\n"
                      "        }\n"
                      "    }\n"
                      "    canvas[y][x] = 'R';\n"
                      "\n"
                      "    for (int i = 0; i < h; i++) {\n"
                      "        for (int j = 0; j < w; j++) {\n"
                      "            printf(\"%c\", canvas[i][j]);\n"
                      "        }\n"
                      "        printf(\"\\n\");\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n",
        .make = tela_make, .expect = tela_expect, .drawing = true, .par = 215,
    },
};
