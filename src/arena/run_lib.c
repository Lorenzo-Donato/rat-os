#include "arena/run_code.h"

#include <string.h>

#include "core/code_text.h"

/* What every run begins with. Small on purpose: what is missing is what
 * the player writes. */

static const char lib_h[] =
    TWO("// O que os arquivos usam. Cada .c que chama estas\n"
        "// funções inclui este cabeçalho.\n",
        "// What the files share. Every .c that calls these\n"
        "// functions includes this header.\n")
    "int dx(int dir);\n"
    "int dy(int dir);\n"
    "int distance(int x, int y);\n"
    "int beside(int x, int y);\n"
    "int find_beside(int what);\n"
    "int enemy_beside(void);\n"
    "int can_step(int dir);\n"
    "void walk_to(int x, int y);\n"
    "int claim(int i);\n"
    "int on_mark(int i);\n"
    "int put_up(int kind, int many);\n"
    "int saving(void);\n";

static const char lib_c[] =
    "#include \"lib.h\"\n"
    "\n"
    TWO("// Quanto x e y mudam em cada direção.\n",
        "// How much x and y change in each direction.\n")
    "int dx(int dir) {\n"
    "    return (dir == EAST) - (dir == WEST);\n"
    "}\n"
    "\n"
    "int dy(int dir) {\n"
    "    return (dir == SOUTH) - (dir == NORTH);\n"
    "}\n"
    "\n"
    TWO("// Quantos passos, sem contar as paredes.\n",
        "// How many steps, walls not counted.\n")
    "int distance(int x, int y) {\n"
    "    int a = x - my_x();\n"
    "    int b = y - my_y();\n"
    "    if (a < 0) { a = -a; }\n"
    "    if (b < 0) { b = -b; }\n"
    "    return a + b;\n"
    "}\n"
    "\n"
    TWO("// A direção de (x, y), se fica ao lado, ou -1.\n",
        "// The direction of (x, y) if it is beside, or -1.\n")
    "int beside(int x, int y) {\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        if (my_x() + dx(d) == x\n"
    "            && my_y() + dy(d) == y) { return d; }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "\n"
    TWO("// A direção de um vizinho com 'what', ou -1.\n",
        "// The direction of a neighbour with 'what', or -1.\n")
    "int find_beside(int what) {\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        if (look(my_x() + dx(d),\n"
    "                 my_y() + dy(d)) == what) {\n"
    "            return d;\n"
    "        }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "\n"
    "int enemy_beside(void) {\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        if (unit_at(my_x() + dx(d),\n"
    "                    my_y() + dy(d)) == ENEMY) {\n"
    "            return d;\n"
    "        }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "\n"
    "int can_step(int dir) {\n"
    "    int x = my_x() + dx(dir);\n"
    "    int y = my_y() + dy(dir);\n"
    "    return look(x, y) == FLOOR\n"
    "        && unit_at(x, y) == NOBODY;\n"
    "}\n"
    "\n"
    TWO("// Um passo na direção de (x, y). toward(x, y) acha o\n"
        "// caminho de perto. Com um dos nossos no meio, insiste:\n"
        "// quem vem de frente troca de lugar. Longe, ou parado,\n"
        "// só olha os quatro vizinhos. A memória 7 guarda a\n"
        "// última direção, mais 1, para não voltar atrás.\n",
        "// One step towards (x, y). toward(x, y) finds the way\n"
        "// when it is near. With one of ours in between, it\n"
        "// insists: two face to face swap places. Far away, or\n"
        "// stuck, it only looks at the four neighbours. Memory 7\n"
        "// keeps the last direction, plus 1, so as not to go back.\n")
    "void walk_to(int x, int y) {\n"
    "    int d = toward(x, y);\n"
    "    if (d >= 0 && (can_step(d)\n"
    "                   || (turn() + my_id()) % 3 != 0)) {\n"
    "        remember(7, d + 1);\n"
    "        move(d);\n"
    "        return;\n"
    "    }\n"
    "    int back = -1;\n"
    "    if (recall(7) > 0) {\n"
    "        back = (recall(7) - 1 + 2) % 4;\n"
    "    }\n"
    "    int best = -1;\n"
    "    int best_dist = 100000;\n"
    "    for (int k = 0; k < 4; k++) {\n"
    "        d = (k + my_id()) % 4;\n"
    "        int dist = distance(x - dx(d), y - dy(d));\n"
    "        if (d != back && can_step(d)\n"
    "            && dist < best_dist) {\n"
    "            best = d;\n"
    "            best_dist = dist;\n"
    "        }\n"
    "    }\n"
    "    if (best < 0 && back >= 0 && can_step(back)) {\n"
    "        best = back;\n"
    "    }\n"
    TWO("    // De vez em quando, outro lado: sem isso um\n"
        "    // canto vira armadilha.\n",
        "    // Now and then, another side: without this a\n"
        "    // corner becomes a trap.\n")
    "    if ((turn() + my_id() * 5) % 17 == 0) {\n"
    "        d = (turn() / 17 + my_id()) % 4;\n"
    "        if (can_step(d)) { best = d; }\n"
    "    }\n"
    "    remember(7, best + 1);\n"
    "    if (best >= 0) { move(best); }\n"
    "}\n"
    "\n"
    TWO("// Reserva a vaga i para este rato: 1 se é dele.\n"
        "// O mural guarda quem e quando; três turnos sem\n"
        "// renovar e a vaga passa adiante.\n",
        "// Books place i for this rat: 1 if it is his.\n"
        "// The board keeps who and when; three turns without\n"
        "// renewing and the place goes to another.\n")
    "int claim(int i) {\n"
    "    int v = shared(240 + i);\n"
    "    int age = turn() - v / 1000;\n"
    "    if (v % 1000 == my_id() || age > 2) {\n"
    "        share(240 + i, turn() * 1000 + my_id());\n"
    "        return 1;\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    TWO("// Este rato está em cima da marca i?\n",
        "// Is this rat standing on mark i?\n")
    "int on_mark(int i) {\n"
    "    return my_x() == mark_x(i)\n"
    "        && my_y() == mark_y(i);\n"
    "}\n";

static const char works_c[] =
    TWO("// O que a colônia constrói, e quem constrói.\n",
        "// What the colony builds, and who builds it.\n")
    "#include \"lib.h\"\n"
    "\n"
    TWO("// Dá para construir em (x, y) sem fechar a passagem?\n"
        "// Dá a volta pelos oito vizinhos: se o chão aparece em\n"
        "// mais de um pedaço, a obra separaria um do outro.\n",
        "// Can (x, y) be built on without closing the way?\n"
        "// Goes around the eight neighbours: if the floor comes\n"
        "// in more than one piece, the work would part them.\n")
    "int free_site(int x, int y) {\n"
    "    int rx[9] = {0, 1, 1, 1, 0, -1, -1, -1, 0};\n"
    "    int ry[9] = {-1, -1, 0, 1, 1, 1, 0, -1, -1};\n"
    "    for (int i = 0; i < marks(); i++) {\n"
    "        if (mark_x(i) == x && mark_y(i) == y) { return 0; }\n"
    "    }\n"
    "    int pieces = 0;\n"
    "    for (int k = 0; k < 8; k++) {\n"
    "        pieces += look(x + rx[k], y + ry[k]) == FLOOR\n"
    "               && look(x + rx[k + 1],\n"
    "                       y + ry[k + 1]) != FLOOR;\n"
    "    }\n"
    "    return pieces <= 1;\n"
    "}\n"
    "\n"
    TWO("// Ergue uma obra perto do ninho, até haver 'many'.\n"
        "// Um rato por vez: 1 se este rato se ocupou dela.\n"
        "// No mural, 250 e 251 dizem onde ela está.\n",
        "// Puts up a work near the nest, until there are 'many'.\n"
        "// One rat at a time: 1 if this rat saw to it.\n"
        "// On the board, 250 and 251 tell where it is.\n")
    "int put_up(int kind, int many) {\n"
    "    int x = shared(250);\n"
    "    int y = shared(251);\n"
    "    int going = building_at(x, y) == kind\n"
    "             && work_left(x, y) > 0;\n"
    "    if (!going && count(kind) >= many) { return 0; }\n"
    "    if (!going && !affordable(kind)) { return 0; }\n"
    "    share(249, turn());\n"
    "    if (my_cargo() > 0 || !claim(8)) { return 0; }\n"
    "    if (going) {\n"
    "        int d = beside(x, y);\n"
    "        if (d >= 0) { build(d, kind); }\n"
    "        if (d < 0) { walk_to(x, y); }\n"
    "        return 1;\n"
    "    }\n"
    "    int far = distance(nest_x(), nest_y());\n"
    "    for (int k = 0; k < 4 && far < 6; k++) {\n"
    "        int d = (k + turn()) % 4;\n"
    "        x = my_x() + dx(d);\n"
    "        y = my_y() + dy(d);\n"
    "        int a = x - nest_x();\n"
    "        int b = y - nest_y();\n"
    "        if (a * a + b * b > 2 && can_step(d)\n"
    "            && free_site(x, y)) {\n"
    "            share(250, x);\n"
    "            share(251, y);\n"
    "            build(d, kind);\n"
    "            return 1;\n"
    "        }\n"
    "    }\n"
    "    walk_to(nest_x(), nest_y());\n"
    "    return 1;\n"
    "}\n"
    "\n"
    TWO("// Alguém está juntando para uma obra.\n",
        "// Somebody is saving for a work.\n")
    "int saving(void) {\n"
    "    return turn() - shared(249) < 3;\n"
    "}\n";

static const char bot_c[] =
    TWO("// A sua colônia. A partida para a cada rodada, e\n"
        "// você escreve o que falta: a tarefa nova do mapa,\n"
        "// o módulo novo da linguagem. F4 lista as palavras.\n",
        "// Your colony. The match stops at every round, and\n"
        "// you write what is missing: the new task of the map,\n"
        "// the new module of the language. F4 lists the words.\n")
    "#include \"lib.h\"\n"
    "\n"
    "void deliver(void) {\n"
    "    int d = beside(nest_x(), nest_y());\n"
    "    if (d >= 0) {\n"
    "        drop(d);\n"
    "    } else {\n"
    "        walk_to(nest_x(), nest_y());\n"
    "    }\n"
    "}\n"
    "\n"
    TWO("// CRUMBS dão bytes, GROVE madeira, HEAP sucata.\n",
        "// CRUMBS give bytes, GROVE wood, HEAP scrap.\n")
    "void collect(int what) {\n"
    "    int d = find_beside(what);\n"
    "    int x = nearest_x(what);\n"
    "    if (d >= 0) {\n"
    "        gather(d);\n"
    "    } else if (x >= 0) {\n"
    "        walk_to(x, nearest_y(what));\n"
    "    } else {\n"
    TWO("        // Nada conhecido: rumo ao outro lado.\n",
        "        // Nothing known: off to the other side.\n")
    "        walk_to(map_width() - 1 - nest_x(),\n"
    "                map_height() - 1 - nest_y());\n"
    "    }\n"
    "}\n"
    "\n"
    TWO("// Uma vez por turno, para a colônia inteira.\n",
        "// Once a turn, for the whole colony.\n")
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max()\n"
    "        && !saving()\n"
    "        && stored() >= price(WORKER) + 6) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    TWO("// Uma vez por turno, para cada rato que ainda não\n"
        "// agiu na tarefa nem em um módulo.\n",
        "// Once a turn, for each rat that has not acted yet\n"
        "// in the task nor in a module.\n")
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) {\n"
    "        attack(foe);\n"
    "        return;\n"
    "    }\n"
    TWO("    // TODO: uma fazenda rende bytes e sustenta\n"
        "    // mais ratos. Custa bytes e madeira:\n",
        "    // TODO: a farm gives bytes and feeds\n"
        "    // more rats. It costs bytes and wood:\n")
    "    // if (put_up(FARM, 2)) { return; }\n"
    TWO("    // TODO: há peças no chão, e finds() diz quantas a\n"
        "    // colônia já viu. Qual vale o desvio? F4 explica.\n",
        "    // TODO: there are items on the ground; finds() tells\n"
        "    // how many were seen. Which is worth it? See F4.\n")
    TWO("    // TODO: e o rato que tem só um pouco de madeira?\n"
        "    // Siga o caminho dele até o gather.\n",
        "    // TODO: what of the rat with only a little wood?\n"
        "    // Follow its way down to the gather.\n")
    "    if (my_cargo() == cargo_max()) {\n"
    "        deliver();\n"
    "    } else {\n"
    "        collect(CRUMBS);\n"
    "    }\n"
    "}\n";

static const struct {
    const char *path;
    const char *text;
} starters[] = {{"bot.c", bot_c}, {"lib.h", lib_h}, {"lib.c", lib_c}, {"obras.c", works_c}};
enum { STARTERS = sizeof starters / sizeof starters[0] };

const char *run_starter_file(const char *path)
{
    static char made[STARTERS][4096];
    for (int i = 0; i < STARTERS; i++) {
        if (strcmp(path, starters[i].path) == 0) {
            CodeText t = code_text(made[i], sizeof made[i]);
            code_put(&t, starters[i].text);
            return made[i];
        }
    }
    return NULL;
}

void run_starter_project(Worktree *wt)
{
    for (int i = 0; i < STARTERS; i++) {
        wt_write(wt, starters[i].path, run_starter_file(starters[i].path));
    }
}
