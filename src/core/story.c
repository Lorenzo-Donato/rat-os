#include "core/story.h"

#include <stdio.h>
#include <string.h>

#include "arena/rivals.h"
#include "core/files.h"
#include "core/saves.h"

#define STORY_FILE "historia.dat"

/* --- Shared helper snippets for tactical chapters ---------------------------- */

#define ST_DIRS \
    "int dx(int d) {\n" \
    "    if (d == EAST) return 1;\n" \
    "    if (d == WEST) return -1;\n" \
    "    return 0;\n" \
    "}\n" \
    "int dy(int d) {\n" \
    "    if (d == SOUTH) return 1;\n" \
    "    if (d == NORTH) return -1;\n" \
    "    return 0;\n" \
    "}\n"

/* --- Chapter 1: Awakening in Sector 7 (move, look, gather, drop) ------------- */

static const char *const cap01_rows[] = {
    "###########",
    "#Nr.....*.#",
    "###########",
    NULL,
};
static const ArenaScenario cap01_sc = {
    .id = "cap01", .rows = cap01_rows, .deposit_amount = 6,
    .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 42,
};
static const char cap01_bot[] =
    "// Capítulo 1: Despertar no Setor 7\n"
    "// Comandos: look(x, y), move(dir), gather(dir), drop(dir)\n"
    "// my_x(), my_y(), my_cargo(), cargo_max()\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        if (look(my_x() + 1, my_y()) == CRUMBS) {\n"
    "            gather(EAST);\n"
    "        } else {\n"
    "            move(EAST);\n"
    "        }\n"
    "    } else {\n"
    "        // TODO: volte para oeste até o ninho (NEST)\n"
    "        // e entregue com drop(WEST).\n"
    "        move(EAST);\n"
    "    }\n"
    "}\n";

/* --- Chapter 2: Wiring Patrol (unit_at, attack, combat priority) ------------- */

static const char *const cap02_rows[] = {
    "###########",
    "#N..r...*.#",
    "#.........#",
    "#....b....#",
    "#.........#",
    "#..b...b..#",
    "###########",
    NULL,
};
static const ArenaScenario cap02_sc = {
    .id = "cap02", .rows = cap02_rows, .deposit_amount = 6,
    .goal_kind = GOAL_DEFEAT, .goal = 3, .max_turns = 55,
    .bug_first_turn = 10, .bug_every = 8, .bug_max = 1,
};
static const char cap02_bot[] =
    "// Capítulo 2: Patrulha da Fiação\n"
    "// Comandos: unit_at(x, y), attack(dir), enemy_x(), enemy_y()\n"
    ST_DIRS
    "\n"
    "void anda_ate(int tx, int ty) {\n"
    "    if (tx > my_x() && look(my_x() + 1, my_y()) == FLOOR) { move(EAST); return; }\n"
    "    if (tx < my_x() && look(my_x() - 1, my_y()) == FLOOR) { move(WEST); return; }\n"
    "    if (ty > my_y() && look(my_x(), my_y() + 1) == FLOOR) { move(SOUTH); return; }\n"
    "    if (ty < my_y() && look(my_x(), my_y() - 1) == FLOOR) { move(NORTH); return; }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: percorra d = 0..3; se unit_at(...) == ENEMY,\n"
    "    // chame attack(d) e return.\n"
    "    if (enemy_x() >= 0) {\n"
    "        anda_ate(enemy_x(), enemy_y());\n"
    "    }\n"
    "}\n";

/* --- Chapter 3: First Colony Clash (on_colony_turn, recruit) ----------------- */

static const char cap03_bot[] =
    "// Capítulo 3: A Primeira Colônia (vs Distraída)\n"
    "// Comandos: on_colony_turn(), recruit(WORKER), population(), stored(), price()\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    // TODO: recrute WORKER quando houver população disponível\n"
    "    // e bytes suficientes: stored() >= price(WORKER).\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

/* --- Chapter 4: The Tape Maze (wall following & per-rat memory) -------------- */

static const char *const cap04_rows[] = {
    "###########",
    "#Nr..#...X#",
    "####.#.####",
    "#....#....#",
    "#.#######.#",
    "#.........#",
    "###########",
    NULL,
};
static const ArenaScenario cap04_sc = {
    .id = "cap04", .rows = cap04_rows,
    .goal_kind = GOAL_REACH, .max_turns = 36,
};
static const char cap04_bot[] =
    "// Capítulo 4: Labirinto da Fita\n"
    "// Comandos: remember(slot, val), recall(slot)\n"
    "// Andar direto para (9, 1) bate na parede. Use a mão na parede!\n"
    ST_DIRS
    "\n"
    "void on_turn_started(void) {\n"
    "    int d = recall(0);\n"
    "    // TODO: tente primeiro a direita (d + 1), depois frente (d),\n"
    "    // esquerda (d + 3) e meia-volta (d + 2).\n"
    "    int ordem[4] = {d, d + 2, d + 3, d + 1};\n"
    "    for (int i = 0; i < 4; i++) {\n"
    "        int t = ordem[i] % 4;\n"
    "        if (look(my_x() + dx(t), my_y() + dy(t)) == FLOOR) {\n"
    "            remember(0, t);\n"
    "            move(t);\n"
    "            return;\n"
    "        }\n"
    "    }\n"
    "}\n";

/* --- Chapter 5: Full BFS Implementation from Scratch ------------------------- */

static const char *const cap05_rows[] = {
    "###########",
    "#N..#.....#",
    "#.#.#.###.#",
    "#r#...#...#",
    "#.#####.#.#",
    "#.#...#.#.#",
    "#...#...#X#",
    "###########",
    NULL,
};
static const ArenaScenario cap05_sc = {
    .id = "cap05", .rows = cap05_rows,
    .goal_kind = GOAL_REACH, .max_turns = 22,
};
static const char cap05_bot[] =
    "// Capítulo 5: O Mapa em Largura (BFS completo)\n"
    "// Comandos: map_width(), map_height(), look(x, y)\n"
    "// Só o menor caminho chega em (9, 6) dentro de 22 turnos!\n"
    "int DX[4] = {0, 1, 0, -1};\n"
    "int DY[4] = {-1, 0, 1, 0};\n"
    "int fila[160];\n"
    "int primeiro[160];\n"
    "\n"
    "int id_celula(int x, int y) {\n"
    "    return y * map_width() + x;\n"
    "}\n"
    "\n"
    "int bloqueada(int x, int y) {\n"
    "    int t = look(x, y);\n"
    "    return t == WALL || t == NEST;\n"
    "}\n"
    "\n"
    "// Retorna a primeira direção do menor caminho até (tx, ty), ou -1.\n"
    "int bfs_direcao(int tx, int ty) {\n"
    "    for (int i = 0; i < 160; i++) primeiro[i] = 0;\n"
    "    int inicio = 0, fim = 0;\n"
    "    int origem = id_celula(my_x(), my_y());\n"
    "    fila[fim++] = origem;\n"
    "    while (inicio < fim) {\n"
    "        int c = fila[inicio++];\n"
    "        int x = c % map_width();\n"
    "        int y = c / map_width();\n"
    "        if (x == tx && y == ty) {\n"
    "            return primeiro[c] - 1;\n"
    "        }\n"
    "        for (int d = 0; d < 4; d++) {\n"
    "            int nx = x + DX[d];\n"
    "            int ny = y + DY[d];\n"
    "            int v = id_celula(nx, ny);\n"
    "            if (bloqueada(nx, ny) || primeiro[v] != 0 || v == origem) {\n"
    "                continue;\n"
    "            }\n"
    "            // TODO: marque primeiro[v] (d + 1 se c == origem,\n"
    "            // senão primeiro[c]) e enfileire v em fila[fim++].\n"
    "        }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int d = bfs_direcao(9, 6);\n"
    "    if (d >= 0) move(d);\n"
    "}\n";

/* --- Chapter 6: Economy & Farms (build FARM, GROVE, adopt) ------------------- */

static const char cap06_bot[] =
    "// Capítulo 6: Economia e Fazendas (vs Coletora)\n"
    "// Comandos: build(dir, FARM), work_left(x, y), GROVE, stock(WOOD), adopt()\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    // TODO: adote uma vocação cedo (ex.: adopt(FORESTERS))\n"
    "    // e recrute trabalhadores enquanto houver vaga.\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: quando count(FARM) < 2 e stock(WOOD) >= 3, construa uma FARM\n"
    "    // numa célula livre próxima ao ninho e conclua até work_left() == 0.\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

/* --- Chapter 7: Rampart & Traps (TOWER, BARRACKS, SOLDIER, traps, alarm) ----- */

static const char cap07_bot[] =
    "// Capítulo 7: Muralha e Armadilhas (vs Enxame)\n"
    "// Comandos: build(TOWER/BARRACKS), recruit(SOLDIER), set_trap(), on_enemy_detected()\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_enemy_detected(int x, int y) {\n"
    "    // TODO: publique o alerta no mural shared(0..2)!\n"
    "}\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 6) {\n"
    "        if (count(BARRACKS) > 0 && count(SOLDIER) < 3 && stored() >= price(SOLDIER)) {\n"
    "            recruit(SOLDIER);\n"
    "        } else {\n"
    "            recruit(WORKER);\n"
    "        }\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: erga uma TOWER perto do ninho e responda ao alarme com soldados.\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

/* --- Chapter 8: Squad Coordination (multi-role, LAB, CARTOGRAPHY, BFS) ------- */

static const char cap08_bot[] =
    "// Capítulo 8: Coordenação de Esquadrão (vs Aranha)\n"
    "// Comandos: my_kind(), LAB, research(CARTOGRAPHY), route(x, y), disarm(d)\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (count(LAB) > 0 && !knows(CARTOGRAPHY)) {\n"
    "        research(CARTOGRAPHY);\n"
    "    }\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: desarme armadilhas (trap_at > 0), construa LAB + FARM\n"
    "    // e separe papéis por my_kind() (WORKER, SCOUT, ENGINEER, SOLDIER).\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() - 1 - nest_x(), map_height() - 1 - nest_y());\n"
    "    }\n"
    "}\n";

/* --- Chapter 9: Storm of Rounds (event(), on_round_started, WORKSHOP) -------- */

static const char cap09_bot[] =
    "// Capítulo 9: Tempestade de Rodadas (vs Cartógrafa)\n"
    "// Comandos: on_round_started(ev), event(), breath(), WORKSHOP, craft()\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_round_started(int ev) {\n"
    "    share(30, ev);\n"
    "}\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: guarde depósitos conhecidos antes de JAMMING,\n"
    "    // controle breath() e adapte o plano ao evento da rodada.\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

/* --- Chapter 10: The Oracle's Core (Grand Finale vs Oráculo) ----------------- */

static const char cap10_bot[] =
    "// Capítulo 10: O Núcleo do Oráculo (vs Oráculo)\n"
    "// Síntese completa: economia, BFS/rotas, papéis, defesa e eventos!\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: combine tudo o que aprendeu para superar Ada-9 (Oráculo)!\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() - 1 - nest_x(), map_height() - 1 - nest_y());\n"
    "    }\n"
    "}\n";

static const char cap01_bot_en[] =
    "// Chapter 1: Awakening in Sector 7\n"
    "// Commands: look(x, y), move(dir), gather(dir), drop(dir)\n"
    "// my_x(), my_y(), my_cargo(), cargo_max()\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        if (look(my_x() + 1, my_y()) == CRUMBS) {\n"
    "            gather(EAST);\n"
    "        } else {\n"
    "            move(EAST);\n"
    "        }\n"
    "    } else {\n"
    "        // TODO: return west to the nest (NEST)\n"
    "        // and unload with drop(WEST).\n"
    "        move(EAST);\n"
    "    }\n"
    "}\n";

static const char cap02_bot_en[] =
    "// Chapter 2: Wiring Patrol\n"
    "// Commands: unit_at(x, y), attack(dir), enemy_x(), enemy_y()\n"
    ST_DIRS
    "\n"
    "void walk_toward(int tx, int ty) {\n"
    "    if (tx > my_x() && look(my_x() + 1, my_y()) == FLOOR) { move(EAST); return; }\n"
    "    if (tx < my_x() && look(my_x() - 1, my_y()) == FLOOR) { move(WEST); return; }\n"
    "    if (ty > my_y() && look(my_x(), my_y() + 1) == FLOOR) { move(SOUTH); return; }\n"
    "    if (ty < my_y() && look(my_x(), my_y() - 1) == FLOOR) { move(NORTH); return; }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: loop d = 0..3; if unit_at(...) == ENEMY,\n"
    "    // call attack(d) and return.\n"
    "    if (enemy_x() >= 0) {\n"
    "        walk_toward(enemy_x(), enemy_y());\n"
    "    }\n"
    "}\n";

static const char cap03_bot_en[] =
    "// Chapter 3: First Colony Clash (vs Scatterbrain)\n"
    "// Commands: on_colony_turn(), recruit(WORKER), population(), stored(), price()\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    // TODO: recruit WORKER when population room is available\n"
    "    // and stored() >= price(WORKER).\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

static const char cap04_bot_en[] =
    "// Chapter 4: The Tape Maze\n"
    "// Commands: remember(slot, val), recall(slot)\n"
    "// Walking straight toward (9, 1) hits a wall. Use the right-hand rule!\n"
    ST_DIRS
    "\n"
    "void on_turn_started(void) {\n"
    "    int heading = recall(0);\n"
    "    // TODO: try right (heading + 1), then straight (heading),\n"
    "    // left (heading + 3) and back (heading + 2).\n"
    "    int order[4] = {heading, heading + 2, heading + 3, heading + 1};\n"
    "    for (int i = 0; i < 4; i++) {\n"
    "        int dir = order[i] % 4;\n"
    "        if (look(my_x() + dx(dir), my_y() + dy(dir)) == FLOOR) {\n"
    "            remember(0, dir);\n"
    "            move(dir);\n"
    "            return;\n"
    "        }\n"
    "    }\n"
    "}\n";

static const char cap05_bot_en[] =
    "// Chapter 5: Breadth-First Search (Full BFS)\n"
    "// Commands: map_width(), map_height(), look(x, y)\n"
    "// Only the shortest path reaches (9, 6) within 22 turns!\n"
    "int DX[4] = {0, 1, 0, -1};\n"
    "int DY[4] = {-1, 0, 1, 0};\n"
    "int queue[160];\n"
    "int first_dir[160];\n"
    "\n"
    "int cell_id(int x, int y) {\n"
    "    return y * map_width() + x;\n"
    "}\n"
    "\n"
    "int is_blocked(int x, int y) {\n"
    "    int tile = look(x, y);\n"
    "    return tile == WALL || tile == NEST;\n"
    "}\n"
    "\n"
    "// Returns the first direction on the shortest path to (tx, ty), or -1.\n"
    "int bfs_dir(int tx, int ty) {\n"
    "    for (int i = 0; i < 160; i++) first_dir[i] = 0;\n"
    "    int head = 0, tail = 0;\n"
    "    int start = cell_id(my_x(), my_y());\n"
    "    queue[tail++] = start;\n"
    "    while (head < tail) {\n"
    "        int cur = queue[head++];\n"
    "        int x = cur % map_width();\n"
    "        int y = cur / map_width();\n"
    "        if (x == tx && y == ty) {\n"
    "            return first_dir[cur] - 1;\n"
    "        }\n"
    "        for (int d = 0; d < 4; d++) {\n"
    "            int nx = x + DX[d];\n"
    "            int ny = y + DY[d];\n"
    "            int next = cell_id(nx, ny);\n"
    "            if (is_blocked(nx, ny) || first_dir[next] != 0 || next == start) {\n"
    "                continue;\n"
    "            }\n"
    "            // TODO: set first_dir[next] (d + 1 if cur == start,\n"
    "            // else first_dir[cur]) and push next onto queue[tail++].\n"
    "        }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int dir = bfs_dir(9, 6);\n"
    "    if (dir >= 0) move(dir);\n"
    "}\n";

static const char cap06_bot_en[] =
    "// Chapter 6: Economy & Farms (vs Gatherer)\n"
    "// Commands: build(dir, FARM), work_left(x, y), GROVE, stock(WOOD), adopt()\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    // TODO: adopt a vocation early (e.g. adopt(FORESTERS))\n"
    "    // and recruit workers while population slots remain.\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: when count(FARM) < 2 and stock(WOOD) >= 3, build a FARM\n"
    "    // on a free tile near the nest until work_left() == 0.\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

static const char cap07_bot_en[] =
    "// Chapter 7: Rampart & Traps (vs Swarm)\n"
    "// Commands: build(TOWER/BARRACKS), recruit(SOLDIER), set_trap(), on_enemy_detected()\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_enemy_detected(int x, int y) {\n"
    "    // TODO: broadcast the alert on shared(0..2)!\n"
    "}\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 6) {\n"
    "        if (count(BARRACKS) > 0 && count(SOLDIER) < 3 && stored() >= price(SOLDIER)) {\n"
    "            recruit(SOLDIER);\n"
    "        } else {\n"
    "            recruit(WORKER);\n"
    "        }\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: build a TOWER near the nest and respond to alerts with soldiers.\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

static const char cap08_bot_en[] =
    "// Chapter 8: Squad Coordination (vs Spider)\n"
    "// Commands: my_kind(), LAB, research(CARTOGRAPHY), route(x, y), disarm(d)\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (count(LAB) > 0 && !knows(CARTOGRAPHY)) {\n"
    "        research(CARTOGRAPHY);\n"
    "    }\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: disarm traps (trap_at > 0), build LAB + FARM\n"
    "    // and specialize roles by my_kind() (WORKER, SCOUT, ENGINEER, SOLDIER).\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() - 1 - nest_x(), map_height() - 1 - nest_y());\n"
    "    }\n"
    "}\n";

static const char cap09_bot_en[] =
    "// Chapter 9: Storm of Rounds (vs Cartographer)\n"
    "// Commands: on_round_started(ev), event(), breath(), WORKSHOP, craft()\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_round_started(int ev) {\n"
    "    share(30, ev);\n"
    "}\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: cache known deposits before JAMMING,\n"
    "    // manage breath(), and adapt to round events.\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

static const char cap10_bot_en[] =
    "// Chapter 10: The Oracle's Core (vs Oracle)\n"
    "// Grand synthesis: economy, BFS/routing, roles, defense and events!\n"
    "#include \"lib.h\"\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max() && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    // TODO: combine everything you learned to defeat Ada-9 (Oracle)!\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() - 1 - nest_x(), map_height() - 1 - nest_y());\n"
    "    }\n"
    "}\n";

/* --- Chapter table ----------------------------------------------------------- */

#define T_BIT(t) (1u << (t))

static const StoryChapter chapters[STORY_CHAPTERS] = {
    {
        .id = "cap01", .act = 1, .speaker = "R-07",
        .title = {"1. Despertar no Setor 7", "1. Awakening in Sector 7"},
        .concept = {"move, gather, drop", "move, gather, drop"},
        .briefing = {
            "R-07: Bem-vindo à frente de batalha, operador. Antes de enfrentar colônias rivais, "
            "precisamos abastecer o ninho. Ensine seu primeiro rato a buscar migalhas e voltar.",
            "R-07: Welcome to the front line, operator. Before facing rival colonies, "
            "we must supply the nest. Teach your first rat to gather crumbs and return."
        },
        .objective = {"Guarde 6 bytes no ninho em até 42 turnos.", "Store 6 bytes in the nest within 42 turns."},
        .commands = {"look(x, y)  move(dir)  gather(dir)  drop(dir)  my_cargo()  cargo_max()",
                     "look(x, y)  move(dir)  gather(dir)  drop(dir)  my_cargo()  cargo_max()"},
        .hint = {"No else: se look(my_x() - 1, my_y()) == NEST, chame drop(WEST); senão, move(WEST).",
                 "In the else: if look(my_x() - 1, my_y()) == NEST, call drop(WEST); else move(WEST)."},
        .is_battle = false, .scenario = &cap01_sc, .seed = 7, .starter = cap01_bot, .starter_en = cap01_bot_en,
    },
    {
        .id = "cap02", .act = 1, .speaker = "R-07",
        .title = {"2. Patrulha da Fiação", "2. Wiring Patrol"},
        .concept = {"unit_at e attack", "unit_at and attack"},
        .briefing = {
            "R-07: Insetos invadiram a galeria de cabos. Um rato que só anda não sobrevive. "
            "Verifique os quatro lados com um laço e morda quem estiver ao alcance.",
            "R-07: Bugs broke into the cable gallery. A rat that only walks will not survive. "
            "Scan all four sides in a loop and bite whoever is in reach."
        },
        .objective = {"Derrote 3 insetos em até 55 turnos.", "Defeat 3 bugs within 55 turns."},
        .commands = {"unit_at(x, y)  attack(dir)  enemy_x()  enemy_y()  for (int d = 0; d < 4; d++)",
                     "unit_at(x, y)  attack(dir)  enemy_x()  enemy_y()  for (int d = 0; d < 4; d++)"},
        .hint = {"Antes de andar: for (int d = 0; d < 4; d++) if (unit_at(my_x()+dx(d), my_y()+dy(d)) == ENEMY) { attack(d); return; }",
                 "Before walking: for (int d = 0; d < 4; d++) if (unit_at(my_x()+dx(d), my_y()+dy(d)) == ENEMY) { attack(d); return; }"},
        .is_battle = false, .scenario = &cap02_sc, .seed = 7, .starter = cap02_bot, .starter_en = cap02_bot_en,
    },
    {
        .id = "cap03", .act = 1, .speaker = "R-07",
        .title = {"3. A Primeira Colônia", "3. First Colony Clash"},
        .concept = {"recrutar em batalha", "recruiting in battle"},
        .briefing = {
            "R-07: Primeiro contato com uma colônia rival — a Distraída. Ela colhe sem método, "
            "mas tem números. Use on_colony_turn() para recrutar reforços e vencer por economia.",
            "R-07: First contact with a rival colony — Scatterbrain. It gathers clumsily, "
            "but brings numbers. Use on_colony_turn() to recruit reinforcements and outgrow it."
        },
        .objective = {"Vença a colônia Distraída num mapa 12x12.", "Beat the Scatterbrain colony on a 12x12 map."},
        .commands = {"on_colony_turn()  recruit(WORKER)  population()  population_max()  stored()  price()",
                     "on_colony_turn()  recruit(WORKER)  population()  population_max()  stored()  price()"},
        .hint = {"Em on_colony_turn(): if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER);",
                 "In on_colony_turn(): if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER);"},
        .is_battle = true,
        .setup = {.size = 12, .terrain = TERRAIN_PLAIN, .pace = PACE_CALM,
                  .start = {{10, 0, false}, {0, 0, false}}},
        .rival = 0, /* Distraída */
        .seed = 10, .starter = cap03_bot, .starter_en = cap03_bot_en,
    },
    {
        .id = "cap04", .act = 2, .speaker = "Keith",
        .title = {"4. Labirinto da Fita", "4. The Tape Maze"},
        .concept = {"memória e desvio", "memory and detour"},
        .briefing = {
            "Keith: Guardei este mapa numa fita velha. Em corredores fechados, caminhar em linha reta "
            "trava o rato. Use remember() e recall() para manter uma mão na parede direita.",
            "Keith: I kept this map on an old tape. In walled corridors, walking straight traps the rat. "
            "Use remember() and recall() to keep one hand on the right-hand wall."
        },
        .objective = {"Chegue à marca >< em até 36 turnos.", "Reach the mark >< within 36 turns."},
        .commands = {"remember(slot, val)  recall(slot)  mão na parede (d+1, d, d+3, d+2)",
                     "remember(slot, val)  recall(slot)  wall-following (d+1, d, d+3, d+2)"},
        .hint = {"Troque a ordem de tentativa para int ordem[4] = {d + 1, d, d + 3, d + 2};",
                 "Change the probe order to int order[4] = {d + 1, d, d + 3, d + 2};"},
        .is_battle = false, .scenario = &cap04_sc, .seed = 7, .starter = cap04_bot, .starter_en = cap04_bot_en,
    },
    {
        .id = "cap05", .act = 2, .speaker = "Keith",
        .title = {"5. O Mapa em Largura", "5. Breadth-First Search"},
        .concept = {"BFS completo", "full BFS pathfinding"},
        .briefing = {
            "Keith: Agora o verdadeiro salto: Busca em Largura (BFS). A mão na parede dá voltas demais "
            "aqui. Implemente a fila e o vetor de primeiro passo para achar a rota ótima.",
            "Keith: Now the real leap: Breadth-First Search (BFS). Wall-following wastes too many turns "
            "here. Complete the queue and first-step table to find the shortest path."
        },
        .objective = {"Chegue a >< (9, 6) em no máximo 22 turnos usando BFS.",
                      "Reach >< (9, 6) in at most 22 turns using BFS."},
        .commands = {"fila[fim++] = v;  primeiro[v] = (c == origem) ? d + 1 : primeiro[c];",
                     "queue[tail++] = v;  first[v] = (c == origin) ? d + 1 : first[c];"},
        .hint = {"Dentro do for: primeiro[v] = (c == origem) ? d + 1 : primeiro[c]; fila[fim++] = v;",
                 "Inside the for: first[v] = (c == origin) ? d + 1 : first[c]; queue[tail++] = v;"},
        .is_battle = false, .scenario = &cap05_sc, .seed = 7, .starter = cap05_bot, .starter_en = cap05_bot_en,
    },
    {
        .id = "cap06", .act = 2, .speaker = "Vex",
        .title = {"6. Economia e Fazendas", "6. Economy and Farms"},
        .concept = {"FARM, GROVE e vocação", "FARM, GROVE, vocation"},
        .briefing = {
            "Vex: A Coletora enche o setor de fazendas e nos vence nos números. Só colher migalhas "
            "não basta: colha madeira em GROVE, erga fazendas e escolha uma vocação.",
            "Vex: The Gatherer fills the sector with farms and beats us on numbers. Just picking crumbs "
            "is not enough: harvest wood at GROVE, build farms and adopt a vocation."
        },
        .objective = {"Vença a colônia Coletora num mapa 12x12.", "Beat the Gatherer colony on a 12x12 map."},
        .commands = {"build(dir, FARM)  work_left(x, y)  GROVE  stock(WOOD)  adopt(FORESTERS)",
                     "build(dir, FARM)  work_left(x, y)  GROVE  stock(WOOD)  adopt(FORESTERS)"},
        .hint = {"Adote FORESTERS no turno 1, construa 1-2 FARM ao lado do ninho e continue recrutando.",
                 "Adopt FORESTERS on turn 1, build 1-2 FARM near the nest, and keep recruiting."},
        .is_battle = true,
        .setup = {.size = 12, .terrain = TERRAIN_PLAIN, .pace = PACE_CALM,
                  .start = {{12, T_BIT(TECH_CHEEKS), false}, {0, 0, false}}},
        .rival = 1, /* Coletora */
        .seed = 4, .starter = cap06_bot, .starter_en = cap06_bot_en,
    },
    {
        .id = "cap07", .act = 2, .speaker = "Vex",
        .title = {"7. Muralha e Armadilhas", "7. Rampart and Traps"},
        .concept = {"TOWER, alarme e defesa", "TOWER, alarm, defense"},
        .briefing = {
            "Vex: O Enxame ataca cedo direto no nosso ninho! Use on_enemy_detected() como alarme "
            "no mural shared(), erga torres de guarda e forme soldados no quartel.",
            "Vex: The Swarm rushes straight for our nest! Use on_enemy_detected() as a shared() "
            "blackboard alarm, raise guard towers and train soldiers at a barracks."
        },
        .objective = {"Resista e vença o Enxame em Ruínas 32x32.", "Hold off and defeat the Swarm in 32x32 Ruins."},
        .commands = {"build(TOWER)  build(BARRACKS)  recruit(SOLDIER)  set_trap()  on_enemy_detected()",
                     "build(TOWER)  build(BARRACKS)  recruit(SOLDIER)  set_trap()  on_enemy_detected()"},
        .hint = {"Erga TOWER e FARM cedo, grave (turn()+1, x, y) no mural ao ver inimigos e mande soldados.",
                 "Build a TOWER and FARM early, log (turn()+1, x, y) on enemy sight and rally soldiers."},
        .is_battle = true,
        .setup = {.size = 32, .terrain = TERRAIN_RUINS, .pace = PACE_CALM,
                  .start = {{12, T_BIT(TECH_TEETH), false}, {0, 0, false}}},
        .rival = 3, /* Enxame */
        .seed = 9, .starter = cap07_bot, .starter_en = cap07_bot_en,
    },
    {
        .id = "cap08", .act = 3, .speaker = "Keith",
        .title = {"8. Esquadrão Tático", "8. Tactical Squad"},
        .concept = {"papéis, LAB e rotas", "roles, LAB and routing"},
        .briefing = {
            "Keith: Nas cavernas da Aranha há teias e gargalos. Especialize seus ratos com my_kind(), "
            "construa um LAB, pesquise CARTOGRAPHY e desarme armadilhas no caminho.",
            "Keith: Spider's caves are laced with traps and choke points. Specialize your rats with my_kind(), "
            "build a LAB, research CARTOGRAPHY and disarm traps along the route."
        },
        .objective = {"Vença a colônia Aranha em Cavernas 32x32.", "Defeat the Spider colony in 32x32 Caves."},
        .commands = {"my_kind()  LAB  research(CARTOGRAPHY)  route(x, y)  trap_at()  disarm()",
                     "my_kind()  LAB  research(CARTOGRAPHY)  route(x, y)  trap_at()  disarm()"},
        .hint = {"Pesquise CARTOGRAPHY para ativar route(), desarme trap_at() > 0 e divida colheita e obras.",
                 "Research CARTOGRAPHY to unlock route(), disarm trap_at() > 0 and split gathering and building."},
        .is_battle = true,
        .setup = {.size = 32, .terrain = TERRAIN_CAVES, .pace = PACE_CALM,
                  .start = {{14, T_BIT(TECH_MAP), false}, {0, 0, false}}},
        .rival = 4, /* Aranha */
        .seed = 11, .starter = cap08_bot, .starter_en = cap08_bot_en,
    },
    {
        .id = "cap09", .act = 3, .speaker = "Ada-9",
        .title = {"9. Tempestade de Rodadas", "9. Storm of Rounds"},
        .concept = {"eventos e estratégia", "events and strategy"},
        .briefing = {
            "Ada-9: Impressa, operador — você chegou longe. Mas o sistema oscila: frio, seca e "
            "interferência mudam o mapa a cada rodada. Adapte seu plano em on_round_started().",
            "Ada-9: Impressive, operator — you made it far. Yet the machine shifts: cold, drought and "
            "jamming reshape the map every round. Adapt your plan in on_round_started()."
        },
        .objective = {"Vença a Cartógrafa sob rodadas ativas (32x32).", "Beat the Cartographer with active rounds (32x32)."},
        .commands = {"on_round_started(ev)  event()  breath()  WORKSHOP  craft()  shared()",
                     "on_round_started(ev)  event()  breath()  WORKSHOP  craft()  shared()"},
        .hint = {"Salve coordenadas de depósitos em shared() para não parar em JAMMING; erga FARM e LAB.",
                 "Cache deposit coordinates in shared() to survive JAMMING; build FARM and LAB."},
        .is_battle = true,
        .setup = {.size = 32, .terrain = TERRAIN_RUINS, .pace = PACE_NORMAL,
                  .start = {{16, T_BIT(TECH_MAP) | T_BIT(TECH_CHEEKS), false}, {0, 0, false}}},
        .rival = 6, /* Cartógrafa */
        .seed = 15, .starter = cap09_bot, .starter_en = cap09_bot_en,
    },
    {
        .id = "cap10", .act = 3, .speaker = "Ada-9",
        .title = {"10. O Núcleo do Oráculo", "10. The Oracle's Core"},
        .concept = {"síntese estratégica", "grand strategy"},
        .briefing = {
            "Ada-9: Este é o núcleo do Setor 7. Minha colônia Oráculo aprende com cada ataque e "
            "domina a oficina. Mostre tudo que construiu — economia, BFS, defesa e adaptação.",
            "Ada-9: This is Sector 7's core. My Oracle colony learns from every attack and masters "
            "the workshop. Bring everything you built — economy, BFS, defense and adaptation."
        },
        .objective = {"Vença o Oráculo no confronto final (32x32).", "Defeat the Oracle in the final showdown (32x32)."},
        .commands = {"Síntese completa: economia, rotas/BFS, pesquisa, obras, armadilhas e rodadas",
                     "Full synthesis: economy, BFS/routing, research, buildings, traps and rounds"},
        .hint = {"Combine fazendas, LAB+pesquisas, oficina com BAG/BOOTS, soldados e defesa de ninho.",
                 "Combine farms, LAB+research, workshop with BAG/BOOTS, soldiers and nest defense."},
        .is_battle = true,
        .setup = {.size = 32, .terrain = TERRAIN_PLAIN, .pace = PACE_NORMAL,
                  .start = {{24, T_BIT(TECH_MAP) | T_BIT(TECH_CHEEKS) | T_BIT(TECH_TEETH) | T_BIT(TECH_CLOCK), false}, {0, 0, false}}},
        .rival = 9, /* Oráculo */
        .seed = 7, .starter = cap10_bot, .starter_en = cap10_bot_en,
    },
};

static StoryProgress state;
static bool loaded;

int story_count(void)
{
    return STORY_CHAPTERS;
}

const StoryChapter *story_at(int i)
{
    if (i < 0 || i >= STORY_CHAPTERS) {
        return &chapters[0];
    }
    return &chapters[i];
}

typedef struct {
    StoryProgress parsed;
    bool future_version;
} StoryParseCtx;

static bool story_parse_record(void *ctx_ptr, char *text)
{
    StoryParseCtx *ctx = ctx_ptr;
    memset(&ctx->parsed, 0, sizeof ctx->parsed);
    ctx->parsed.active = -1;
    ctx->parsed.pending_epilogue = -1;
    bool saw_story = false;

    for (char *line = text; *line; ) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\r') line[len - 1] = 0;

        int ver = 0, u = 0, sel = 0, idx = 0, w = 0, bt = 0, bl = 0;
        if (line[0] == 0 || line[0] == '#' || strncmp(line, "end ", 4) == 0) {
            /* skip blank, comment or sealed trailer */
        } else if (sscanf(line, "version %d", &ver) == 1) {
            if (ver < 1 || ver > STORY_FORMAT) {
                if (ver > STORY_FORMAT) ctx->future_version = true;
                return false;
            }
        } else if (sscanf(line, "story %d %d", &u, &sel) == 2) {
            if (u < 0 || u >= STORY_CHAPTERS || sel < 0 || sel >= STORY_CHAPTERS) return false;
            ctx->parsed.unlocked = u;
            ctx->parsed.selected = sel;
            saw_story = true;
        } else if (sscanf(line, "cap %d %d %d %d", &idx, &w, &bt, &bl) == 4) {
            if (idx < 0 || idx >= STORY_CHAPTERS || w < 0 || w > 1000000 || bt < 0 || bt > 1000000) return false;
            ctx->parsed.rec[idx].wins = w;
            ctx->parsed.rec[idx].best_turns = bt;
            ctx->parsed.rec[idx].best_lead = bl;
        } else {
            return false;
        }
        if (!nl) break;
        line = nl + 1;
    }
    if (!saw_story) return false;
    ctx->parsed.cleared = 0;
    for (int i = 0; i < STORY_CHAPTERS; i++) {
        if (ctx->parsed.rec[i].wins > 0) ctx->parsed.cleared++;
    }
    return true;
}

StoryProgress *story_progress(void)
{
    if (loaded) {
        return &state;
    }
    loaded = true;
    memset(&state, 0, sizeof state);
    state.active = -1;
    state.pending_epilogue = -1;
    char path[SAVE_PATH_BYTES];
    char text[1024];
    int source = 0;
    StoryParseCtx ctx;
    memset(&ctx, 0, sizeof ctx);
    if (save_file_path(STORY_FILE, path, sizeof path)) {
        if (file_load_record_from(path, text, sizeof text, story_parse_record, &ctx, &source)) {
            if (source > 0) saves_note_recovery();
            state = ctx.parsed;
        }
        /* A newer game wrote the file: an older .bak may show the progress,
         * but nothing may be written over the newer record. */
        state.incompatible = ctx.future_version;
    }
    return &state;
}

bool story_save(void)
{
    char path[SAVE_PATH_BYTES];
    if (!loaded || state.incompatible || !save_file_path(STORY_FILE, path, sizeof path)) {
        return false;
    }
    char text[1024];
    int n = snprintf(text, sizeof text, "# RatOS story\nversion %d\nstory %d %d\n",
                     STORY_FORMAT, state.unlocked, state.selected);
    if (n < 0 || (size_t)n >= sizeof text) {
        state.write_failed = true;
        return false;
    }
    for (int i = 0; i < STORY_CHAPTERS; i++) {
        if (state.rec[i].wins > 0) {
            int add = snprintf(text + n, sizeof text - (size_t)n, "cap %d %d %d %d\n",
                               i, state.rec[i].wins, state.rec[i].best_turns, state.rec[i].best_lead);
            if (add < 0 || (size_t)add >= sizeof text - (size_t)n) {
                state.write_failed = true;
                return false;
            }
            n += add;
        }
    }
    bool ok = file_write_record(path, text);
    state.write_failed = !ok;
    return ok;
}

void story_forget(void)
{
    loaded = false;
    memset(&state, 0, sizeof state);
    state.active = -1;
    state.pending_epilogue = -1;
}

int story_active(void)
{
    return story_progress()->active;
}

void story_set_active(int chapter)
{
    StoryProgress *p = story_progress();
    p->active = (chapter >= 0 && chapter < STORY_CHAPTERS) ? chapter : -1;
}

bool story_is_unlocked(const StoryProgress *p, int chapter)
{
    if (chapter < 0 || chapter >= STORY_CHAPTERS) return false;
    return p == NULL ? chapter == 0 : chapter <= p->unlocked;
}

bool story_is_cleared(const StoryProgress *p, int chapter)
{
    if (p == NULL || chapter < 0 || chapter >= STORY_CHAPTERS) return false;
    return p->rec[chapter].wins > 0;
}

void story_record_win(StoryProgress *p, int chapter, int turns, int lead)
{
    if (p == NULL || chapter < 0 || chapter >= STORY_CHAPTERS) return;
    StoryRecord *r = &p->rec[chapter];
    if (r->wins == 0) {
        p->cleared++;
        r->best_turns = turns;
        r->best_lead = lead;
    } else {
        if (turns > 0 && (r->best_turns == 0 || turns < r->best_turns)) r->best_turns = turns;
        if (lead > r->best_lead) r->best_lead = lead;
    }
    if (r->wins < 1000000) r->wins++;
    p->pending_epilogue = chapter;
    if (chapter + 1 < STORY_CHAPTERS && p->unlocked < chapter + 1) {
        p->unlocked = chapter + 1;
        p->selected = chapter + 1;
    }
    story_save();
}

void story_starter_project(int chapter, Worktree *wt)
{
    const StoryChapter *c = story_at(chapter);
    if (c->is_battle) {
        battle_starter_project(wt); /* gives lib.h and lib.c */
    }
    const char *src = (i18n_lang() == LANG_EN && c->starter_en != NULL) ? c->starter_en : c->starter;
    wt_write(wt, "bot.c", src);
}

void story_file_name(int chapter, char *out, size_t size)
{
    const StoryChapter *c = story_at(chapter);
    snprintf(out, size, "story-%s.wt", c->id);
}
