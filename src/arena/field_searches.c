/* Training grounds on finding a way: a wall, a stack, a search and values. */
#include "arena/field_lesson_parts.h"

/* --- one hand on the wall --- */

static const char *const rows_desvio[] = {
    "###########",
    "#####....X#",
    "#####.#####",
    "#####...###",
    "#.........#",
    "#.#######.#",
    "#.#######.#",
    "#........r#",
    "#########N#",
    "###########",
    NULL,
};
const ArenaScenario map_desvio = {
    .id = "desvio", .rows = rows_desvio, .goal_kind = GOAL_REACH, .max_turns = 30,
};
const char *const code_desvio =
    SIDES
    "\n"
    "void on_turn_started(void) {\n"
    "    // A direção do último passo fica na memória.\n"
    "    // d + 1 é a direita de d, d + 3 é a esquerda,\n"
    "    // d + 2 é dar meia-volta.\n"
    "    int d = recall(0);\n"
    "\n"
    "    // TODO: a ordem em que o rato tenta os lados\n"
    "    // é o algoritmo inteiro. Qual vem primeiro,\n"
    "    // para não tirar a mão da parede da direita?\n"
    "    int tenta[4] = {d, d + 1, d + 3, d + 2};\n"
    "\n"
    "    for (int i = 0; i < 4; i++) {\n"
    "        int t = tenta[i] % 4;\n"
    "        if (vejo(t) == FLOOR) {\n"
    "            remember(0, t);\n"
    "            move(t);\n"
    "            return;\n"
    "        }\n"
    "    }\n"
    "}\n";

/* --- a stack of steps --- */

static const char *const rows_fio[] = {
    "###########",
    "#Nr.#.....#",
    "###.#.###.#",
    "#.....#...#",
    "#.###.#.###",
    "#...#.#...#",
    "###.#.###*#",
    "###########",
    NULL,
};
const ArenaScenario map_fio = {
    .id = "fio", .rows = rows_fio, .deposit_amount = 3, .goal_kind = GOAL_STORE, .goal = 3, .max_turns = 70,
};
const char *const code_fio =
    SIDES
    "\n"
    BESIDE
    "\n"
    "// A pilha mora no mural, que dura entre turnos:\n"
    "// shared(0) é o total; o passo i fica em\n"
    "// shared(i). Desfazer o último passo tira do topo.\n"
    "void anota(int d) {\n"
    "    int topo = shared(0);\n"
    "    if (topo > 0 && shared(topo) == (d + 2) % 4) {\n"
    "        share(0, topo - 1);\n"
    "    } else {\n"
    "        share(topo + 1, d);\n"
    "        share(0, topo + 1);\n"
    "    }\n"
    "}\n"
    "\n"
    "int volta(void) {\n"
    "    int topo = shared(0);\n"
    "    // TODO: tire o passo do topo e devolva a\n"
    "    // direção contrária. d + 2 é a meia-volta.\n"
    "    return NORTH;\n"
    "}\n"
    "\n"
    "void explora(void) {\n"
    "    int d = recall(0);\n"
    "    int tenta[4] = {d + 1, d, d + 3, d + 2};\n"
    "    for (int i = 0; i < 4; i++) {\n"
    "        int t = tenta[i] % 4;\n"
    "        if (vejo(t) == FLOOR) {\n"
    "            remember(0, t);\n"
    "            anota(t);\n"
    "            move(t);\n"
    "            return;\n"
    "        }\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        int d = ao_lado(CRUMBS);\n"
    "        if (d >= 0) { gather(d); }\n"
    "        else { explora(); }\n"
    "    } else {\n"
    "        int d = ao_lado(NEST);\n"
    "        if (d >= 0) { drop(d); }\n"
    "        else { move(volta()); }\n"
    "    }\n"
    "}\n";

/* --- breadth-first search --- */

static const char *const rows_busca[] = {
    "#########",
    "#...#..N#",
    "#.#.#.#.#",
    "#r#...#.#",
    "#.#####.#",
    "#.#...#.#",
    "#...#..X#",
    "#########",
    NULL,
};
const ArenaScenario map_busca = {
    .id = "busca", .rows = rows_busca, .goal_kind = GOAL_REACH, .max_turns = 14,
};
const char *const code_busca =
    "// NORTH=0, EAST=1, SOUTH=2, WEST=3. Para d=1,\n"
    "// some DX[1] a x e DY[1] a y. É um passo à direita.\n"
    "int DX[4] = {0, 1, 0, -1};\n"
    "int DY[4] = {-1, 0, 1, 0};\n"
    "\n"
    "// Para cada célula, o primeiro passo até ela, mais\n"
    "// 1. Zero: ainda não foi vista.\n"
    "int primeiro[150];\n"
    "int fila[150];\n"
    "\n"
    "// Cada linha tem map_width() casas. Com largura 10,\n"
    "// (3,2) vira 23. O resto 23 % 10 dá a coluna 3.\n"
    "// A divisão inteira 23 / 10 dá a linha 2.\n"
    "int numero(int x, int y) {\n"
    "    return y * map_width() + x;\n"
    "}\n"
    "\n"
    "int fechada(int x, int y) {\n"
    "    int o = look(x, y);\n"
    "    return o == WALL || o == NEST;\n"
    "}\n"
    "\n"
    "// Busca em largura. Primeiro vêm os vizinhos,\n"
    "// depois os vizinhos deles. Cada passo custa um.\n"
    "// inicio indica quem sai e fim, a próxima vaga.\n"
    "int rota(int tx, int ty) {\n"
    "    int inicio = 0;\n"
    "    int fim = 1;\n"
    "    fila[0] = numero(my_x(), my_y());\n"
    "    while (inicio < fim) {\n"
    "        // Leia antes de avançar. inicio++ soma 1.\n"
    "        int c = fila[inicio];\n"
    "        inicio++;\n"
    "        int x = c % map_width();\n"
    "        int y = c / map_width();\n"
    "        if (x == tx && y == ty) {\n"
    "            return primeiro[c] - 1;\n"
    "        }\n"
    "        for (int d = 0; d < 4; d++) {\n"
    "            int nx = x + DX[d];\n"
    "            int ny = y + DY[d];\n"
    "            int v = numero(nx, ny);\n"
    "            if (fechada(nx, ny) ||\n"
    "                primeiro[v] != 0 || v == fila[0]) {\n"
    "                continue;\n"
    "            }\n"
    "            // Herde o primeiro passo da rota até c.\n"
    "            primeiro[v] = primeiro[c];\n"
    "            if (c == fila[0]) {\n"
    "                primeiro[v] = d + 1;\n"
    "            }\n"
    "            // TODO: quem foi visto agora entra\n"
    "            // no fim da fila.\n"
    "        }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int d = rota(7, 6);\n"
    "    if (d >= 0) { move(d); }\n"
    "}\n";

/* --- what is worth the walk --- */

static const char *const rows_achados[] = {
    "############",
    "#N.r.V.....#",
    "#..........#",
    "#.L........#",
    "#..........#",
    "#....M.....#",
    "#..........#",
    "#........**#",
    "############",
    NULL,
};
const ArenaScenario map_achados = {
    .id = "achados", .rows = rows_achados, .deposit_amount = 7, .goal_kind = GOAL_STORE, .goal = 14, .max_turns = 85,
};
const char *const code_achados =
    "// Quanto uma peça vale para este rato: 0 se nada,\n"
    "// e quanto maior, melhor. O jogo chama esta função\n"
    "// quando o rato pisa em uma peça, e compara com a\n"
    "// que ele veste. A escolha lá embaixo usa a mesma.\n"
    "int on_item(int item, int grade) {\n"
    "    // TODO: todas valem o mesmo? BAG leva mais por\n"
    "    // viagem. LAMP vê mais longe. FAN só serve a\n"
    "    // quem pensa demais, e toma um lugar da carga.\n"
    "    return 1;\n"
    "}\n"
    "\n"
    SIDES
    "\n"
    BESIDE
    "\n"
    FREE
    "\n"
    WALKS
    "\n"
    "int distancia(int x, int y) {\n"
    "    int a = x - my_x();\n"
    "    int b = y - my_y();\n"
    "    if (a < 0) { a = -a; }\n"
    "    if (b < 0) { b = -b; }\n"
    "    return a + b;\n"
    "}\n"
    "\n"
    "// O achado que compensa mais: a nota dele, menos o\n"
    "// caminho até lá. -1 se nenhum ganha do que veste.\n"
    "int melhor(void) {\n"
    "    int qual = -1;\n"
    "    int maior = 10 * on_item(my_item(), my_grade());\n"
    "    for (int i = 0; i < finds(); i++) {\n"
    "        int peca = find_item(i);\n"
    "        int nota = on_item(peca, find_grade(i));\n"
    "        int d = distancia(find_x(i), find_y(i));\n"
    "        int vale = 10 * nota - d;\n"
    "        if (vale > maior) {\n"
    "            maior = vale;\n"
    "            qual = i;\n"
    "        }\n"
    "    }\n"
    "    return qual;\n"
    "}\n"
    "\n"
    "void colhe(void) {\n"
    "    int d = ao_lado(NEST);\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        if (d >= 0) { drop(d); }\n"
    "        else { anda(nest_x(), nest_y()); }\n"
    "        return;\n"
    "    }\n"
    "    d = ao_lado(CRUMBS);\n"
    "    if (d >= 0) { gather(d); }\n"
    "    else { anda(10, 6); }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int i = melhor();\n"
    "    if (i >= 0) { anda(find_x(i), find_y(i)); }\n"
    "    else { colhe(); }\n"
    "}\n";
