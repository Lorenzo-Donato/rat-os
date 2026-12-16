#include "arena/scenarios.h"

#include <stddef.h>

/* Sector 7, crumb store. Three deposits lie in the open near the nest,
 * where a straight walk reaches them; the other three sit behind walls
 * that a straight walk does not get around, and the goal needs them. */
static const char *const migalhas_rows[] = {
    "############",
    "#N.r.......#",
    "#r.....*...#",
    "#.r.*......#",
    "#..........#",
    "#....###...#",
    "#..*.#.....#",
    "#....#..*..#",
    "#.####..##.#",
    "#......#...#",
    "#.*....#.*b#",
    "############",
    NULL,
};

const ArenaScenario scenario_migalhas = {
    "migalhas",
    migalhas_rows,
    4,     /* bytes per deposit: 6 deposits, 24 bytes */
    15,    /* to store */
    160,   /* turns */
    45,    /* the first bug */
    30,    /* then one every 30 turns */
    2,     /* at most this many at once */
};

const char *const arena_starter_bot =
    "/* bot.c: o programa da colônia.\n"
    " *\n"
    " * O jogo chama on_turn_started() uma vez por turno para cada rato.\n"
    " * Cada rato faz UMA ação por turno: move, gather, drop ou attack.\n"
    " * F4 abre a documentação da API. */\n"
    "\n"
    "int dx(int dir) {\n"
    "    if (dir == EAST) return 1;\n"
    "    if (dir == WEST) return -1;\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "int dy(int dir) {\n"
    "    if (dir == SOUTH) return 1;\n"
    "    if (dir == NORTH) return -1;\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "int distance(int x1, int y1, int x2, int y2) {\n"
    "    int ddx = x2 - x1;\n"
    "    int ddy = y2 - y1;\n"
    "    if (ddx < 0) ddx = -ddx;\n"
    "    if (ddy < 0) ddy = -ddy;\n"
    "    return ddx + ddy;\n"
    "}\n"
    "\n"
    "/* A direção de um vizinho onde look() mostra 'what', ou -1. */\n"
    "int neighbor(int what) {\n"
    "    for (int d = 0; d < 4; d = d + 1) {\n"
    "        if (look(my_x() + dx(d), my_y() + dy(d)) == what) {\n"
    "            return d;\n"
    "        }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "\n"
    "/* Dá para pisar em (x, y) agora? Chão, e ninguém em cima. */\n"
    "int free_cell(int x, int y) {\n"
    "    return look(x, y) == FLOOR && unit_at(x, y) == NOBODY;\n"
    "}\n"
    "\n"
    "/* Um passo até (tx, ty): primeiro no eixo x, depois no y. */\n"
    "int step_toward(int tx, int ty) {\n"
    "    if (tx > my_x() && free_cell(my_x() + 1, my_y())) return EAST;\n"
    "    if (tx < my_x() && free_cell(my_x() - 1, my_y())) return WEST;\n"
    "    if (ty > my_y() && free_cell(my_x(), my_y() + 1)) return SOUTH;\n"
    "    if (ty < my_y() && free_cell(my_x(), my_y() - 1)) return NORTH;\n"
    "    return -1;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    /* 1. Migalhas do lado? Pegue. */\n"
    "    int d = neighbor(CRUMBS);\n"
    "    if (d >= 0) {\n"
    "        gather(d);\n"
    "        return;\n"
    "    }\n"
    "\n"
    "    /* TODO: com a carga cheia (my_cargo() == cargo_max()) o rato\n"
    "     * insiste em pegar mais e a ação é recusada. Faça ele voltar\n"
    "     * ao ninho (nest_x(), nest_y()) e usar drop() ao lado dele. */\n"
    "\n"
    "    /* 2. Vá até as migalhas conhecidas mais próximas. */\n"
    "    int best = 1000;\n"
    "    int bx = 0;\n"
    "    int by = 0;\n"
    "    for (int y = 0; y < map_height(); y = y + 1) {\n"
    "        for (int x = 0; x < map_width(); x = x + 1) {\n"
    "            if (look(x, y) == CRUMBS) {\n"
    "                int dist = distance(my_x(), my_y(), x, y);\n"
    "                if (dist < best) {\n"
    "                    best = dist;\n"
    "                    bx = x;\n"
    "                    by = y;\n"
    "                }\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    if (best < 1000) {\n"
    "        int s = step_toward(bx, by);\n"
    "        if (s >= 0) {\n"
    "            move(s);\n"
    "            return;\n"
    "        }\n"
    "    }\n"
    "\n"
    "    /* 3. Nada à vista: explore, cada rato começando por um lado. */\n"
    "    for (int k = 0; k < 4; k = k + 1) {\n"
    "        int dir = (my_id() + k) % 4;\n"
    "        if (free_cell(my_x() + dx(dir), my_y() + dy(dir))) {\n"
    "            move(dir);\n"
    "            return;\n"
    "        }\n"
    "    }\n"
    "}\n";

void arena_starter_project(Worktree *wt)
{
    wt_write(wt, "bot.c", arena_starter_bot);
}
