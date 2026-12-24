/* The first eight training grounds: their maps and starting programs. */
#include "arena/field_parts.h"

/* --- 1: one call ------------------------------------------------------------- */

static const char *const rows_passo[] = {
    "#########",
    "#Nr....X#",
    "#########",
    NULL,
};
const ArenaScenario map_passo = {
    .id = "passo", .rows = rows_passo, .goal_kind = GOAL_REACH, .max_turns = 12,
};
const char *const code_passo =
    "// O jogo chama esta função uma vez por turno,\n"
    "// para cada rato.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // Uma ação por turno: aqui, um passo.\n"
    "    // Para que lado fica a marca?\n"
    "    move(WEST);\n"
    "}\n";

/* --- 2: if / else ------------------------------------------------------------ */

static const char *const rows_curva[] = {
    "#######",
    "#Nr...#",
    "#####.#",
    "#####.#",
    "#####X#",
    "#######",
    NULL,
};
const ArenaScenario map_curva = {
    .id = "curva", .rows = rows_curva, .goal_kind = GOAL_REACH, .max_turns = 16,
};
const char *const code_curva =
    "// (0,0) fica no alto à esquerda. x cresce para\n"
    "// a direita e y para baixo. look(x,y) consulta.\n"
    "// move pede um passo. Uma ação por turno.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (look(my_x() + 1, my_y()) == FLOOR) {\n"
    "        move(EAST);\n"
    "    }\n"
    "    // TODO: e senão? O corredor vira para o sul.\n"
    "}\n";

/* --- 3: if inside if --------------------------------------------------------- */

static const char *const rows_entrega[] = {
    "#########",
    "#Nr...*.#",
    "#########",
    NULL,
};
const ArenaScenario map_entrega = {
    .id = "entrega", .rows = rows_entrega, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 40,
};
const char *const code_entrega =
    "// gather pega 1 byte das migalhas ao lado.\n"
    "// drop entrega tudo no ninho ao lado.\n"
    "// A bochecha do rato leva cargo_max() bytes.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        if (look(my_x() + 1, my_y()) == CRUMBS) {\n"
    "            gather(EAST);\n"
    "        } else {\n"
    "            move(EAST);\n"
    "        }\n"
    "    } else {\n"
    "        // TODO: bochecha cheia.\n"
    "        // O ninho fica a oeste. Ao lado dele,\n"
    "        // drop(WEST); longe dele, ande.\n"
    "    }\n"
    "}\n";

/* --- 4: a loop over the directions --------------------------------------------- */

static const char *const rows_dentes[] = {
    "###########",
    "#N...b....#",
    "#.........#",
    "#.........#",
    "#b...r..B.#",
    "#.........#",
    "#.........#",
    "#....b....#",
    "###########",
    NULL,
};
const ArenaScenario map_dentes = {
    .id = "dentes", .rows = rows_dentes, .goal_kind = GOAL_DEFEAT, .goal = 3, .max_turns = 60,
    .bug_first_turn = 8, .bug_every = 4, .bug_max = 1, /* one at a time */
};
const char *const code_dentes =
    "// Quanto x e y mudam em cada direção.\n"
    "// Estas funções estão prontas: no próximo ato\n"
    "// você escreve as suas.\n"
    "// NORTH é 0, EAST é 1, SOUTH é 2, WEST é 3.\n"
    "\n"
    "int dx(int d) {\n"
    "    if (d == EAST) { return 1; }\n"
    "    if (d == WEST) { return -1; }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "int dy(int d) {\n"
    "    if (d == SOUTH) { return 1; }\n"
    "    if (d == NORTH) { return -1; }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: este rato só olha para o leste.\n"
    "    // Repita para as quatro direções:\n"
    "    // for (int d = 0; d < 4; d++)\n"
    "    int d = EAST;\n"
    "    if (unit_at(my_x() + dx(d),\n"
    "                my_y() + dy(d)) == ENEMY) {\n"
    "        attack(d);\n"
    "        return;\n"
    "    }\n"
    "}\n";

/* --- 5: a function that decides -------------------------------------------------- */

static const char *const rows_caminho[] = {
    "##########",
    "#Nr......#",
    "#........#",
    "#........#",
    "#........#",
    "#.....*..#",
    "##########",
    NULL,
};
const ArenaScenario map_caminho = {
    .id = "caminho", .rows = rows_caminho, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 60,
};
const char *const code_caminho =
    "// A direção do próximo passo de quem está aqui\n"
    "// e quer ir a (tx, ty).\n"
    "int passo_ate(int tx, int ty) {\n"
    "    if (tx > my_x()) { return EAST; }\n"
    "\n"
    "    // TODO: faltam as outras três direções.\n"
    "    // Oeste é o x menor. No mapa, y cresce\n"
    "    // para baixo, para o sul.\n"
    "    return NORTH;\n"
    "}\n"
    "\n"
    "int modulo(int n) {\n"
    "    if (n < 0) { return -n; }\n"
    "    return n;\n"
    "}\n"
    "\n"
    "// Soma a distância em x e em y.\n"
    "// 1 quer dizer ao lado.\n"
    "int distancia(int tx, int ty) {\n"
    "    return modulo(tx - my_x())\n"
    "         + modulo(ty - my_y());\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        // As migalhas ficam em (6, 5).\n"
    "        int d = passo_ate(6, 5);\n"
    "        if (distancia(6, 5) == 1) {\n"
    "            gather(d);\n"
    "        } else {\n"
    "            move(d);\n"
    "        }\n"
    "    } else {\n"
    "        int d = passo_ate(nest_x(), nest_y());\n"
    "        if (distancia(nest_x(), nest_y()) == 1) {\n"
    "            drop(d);\n"
    "        } else {\n"
    "            move(d);\n"
    "        }\n"
    "    }\n"
    "}\n";

/* --- 6: an array as a plan --------------------------------------------------------- */

static const char *const rows_rota[] = {
    "#######",
    "#Nr..##",
    "####.##",
    "##...##",
    "##.####",
    "##...X#",
    "#######",
    NULL,
};
const ArenaScenario map_rota = {
    .id = "rota", .rows = rows_rota, .goal_kind = GOAL_REACH, .max_turns = 20,
};
const char *const code_rota =
    "// As variáveis somem no fim do turno.\n"
    "// O que o rato precisa lembrar vai em\n"
    "// remember(i, valor) e volta com recall(i).\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: a rota acaba no meio do labirinto.\n"
    "    // São 11 passos.\n"
    "    int rota[4] = {EAST, EAST, SOUTH, SOUTH};\n"
    "\n"
    "    // recall(0) começa em 0.\n"
    "    int i = recall(0);\n"
    "    move(rota[i]);\n"
    "    remember(0, i + 1);\n"
    "}\n";

/* --- 7: an answer through pointers ---------------------------------------------------- */

static const char *const rows_radar[] = {
    "############",
    "#N.r.......#",
    "#....*.....#",
    "#.....*....#",
    "#.*........#",
    "#..........#",
    "############",
    NULL,
};
const ArenaScenario map_radar = {
    .id = "radar", .rows = rows_radar, .deposit_amount = 3, .goal_kind = GOAL_STORE, .goal = 9, .max_turns = 90,
};
const char *const code_radar =
    "int passo_ate(int tx, int ty) {\n"
    "    if (tx > my_x()) { return EAST; }\n"
    "    if (tx < my_x()) { return WEST; }\n"
    "    if (ty > my_y()) { return SOUTH; }\n"
    "    return NORTH;\n"
    "}\n"
    "\n"
    "int modulo(int n) {\n"
    "    if (n < 0) { return -n; }\n"
    "    return n;\n"
    "}\n"
    "\n"
    "// Procura no mapa uma célula com 'what'.\n"
    "// Se achar, escreve onde ela está em *px e *py\n"
    "// e devolve 1. Se não, devolve 0.\n"
    "int acha(int what, int *px, int *py) {\n"
    "    for (int y = 0; y < map_height(); y++) {\n"
    "        for (int x = 0; x < map_width(); x++) {\n"
    "            if (look(x, y) == what) {\n"
    "                // TODO: entregue x e y\n"
    "                // a quem chamou.\n"
    "                return 1;\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int x = 0;\n"
    "    int y = 0;\n"
    "    if (my_cargo() == cargo_max() ||\n"
    "        !acha(CRUMBS, &x, &y)) {\n"
    "        x = nest_x();\n"
    "        y = nest_y();\n"
    "    }\n"
    "    int d = passo_ate(x, y);\n"
    "    if (modulo(x - my_x())\n"
    "        + modulo(y - my_y()) > 1) {\n"
    "        move(d);\n"
    "    } else if (look(x, y) == CRUMBS) {\n"
    "        gather(d);\n"
    "    } else {\n"
    "        drop(d);\n"
    "    }\n"
    "}\n";

/* --- 8: a row of texts as a script ------------------------------------------------------ */

static const char *const rows_bilhete[] = {
    "########",
    "#Nr...##",
    "#####.##",
    "#..X#.##",
    "#.###.##",
    "#.....##",
    "########",
    NULL,
};
const ArenaScenario map_bilhete = {
    .id = "bilhete", .rows = rows_bilhete, .goal_kind = GOAL_REACH, .max_turns = 24,
};
const char *const code_bilhete =
    "// Cada bilhete é um texto: um char *.\n"
    "// A fila de bilhetes é um char **.\n"
    "// L leste, S sul, O oeste, N norte.\n"
    "char *bilhetes[] = {\n"
    "    \"LLL\", \"SSSS\", \"OOOO\", \"NN\", \"LL\"\n"
    "};\n"
    "\n"
    "int direcao(char letra) {\n"
    "    if (letra == 'L') { return EAST; }\n"
    "    if (letra == 'S') { return SOUTH; }\n"
    "    if (letra == 'O') { return WEST; }\n"
    "    return NORTH;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // b diz qual bilhete, e i, qual letra.\n"
    "    int b = recall(0);\n"
    "    int i = recall(1);\n"
    "\n"
    "    // TODO: e quando o bilhete acaba?\n"
    "\n"
    "    char letra = bilhetes[b][i];\n"
    "    move(direcao(letra));\n"
    "    remember(0, b);\n"
    "    remember(1, i + 1);\n"
    "}\n";
