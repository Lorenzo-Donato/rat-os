#include "arena/field_lessons.h"

#include <stddef.h>

/* Lessons for the battles: how to walk without a map, how to weigh a
 * choice, how to share the work, and four design patterns. Each starts
 * from the problem the pattern solves, with one piece missing. */

/* What several of them begin with, word for word. */

#define SIDES \
    "int dx(int d) {\n" \
    "    if (d == EAST) { return 1; }\n" \
    "    if (d == WEST) { return -1; }\n" \
    "    return 0;\n" \
    "}\n" \
    "\n" \
    "int dy(int d) {\n" \
    "    if (d == SOUTH) { return 1; }\n" \
    "    if (d == NORTH) { return -1; }\n" \
    "    return 0;\n" \
    "}\n" \
    "\n" \
    "// O que há na célula ao lado, na direção d.\n" \
    "int vejo(int d) {\n" \
    "    return look(my_x() + dx(d), my_y() + dy(d));\n" \
    "}\n"

#define BITES \
    "// Morde o inimigo ao lado. Devolve 1 se havia um.\n" \
    "int morde(void) {\n" \
    "    for (int d = 0; d < 4; d++) {\n" \
    "        if (unit_at(my_x() + dx(d), my_y() + dy(d))\n" \
    "            == ENEMY) {\n" \
    "            attack(d);\n" \
    "            return 1;\n" \
    "        }\n" \
    "    }\n" \
    "    return 0;\n" \
    "}\n"

#define BESIDE \
    "// A direção em que 'isto' está ao lado, ou -1.\n" \
    "int ao_lado(int isto) {\n" \
    "    for (int d = 0; d < 4; d++) {\n" \
    "        if (vejo(d) == isto) { return d; }\n" \
    "    }\n" \
    "    return -1;\n" \
    "}\n"

#define FREE \
    "// Dá para pisar ali agora?\n" \
    "int livre(int d) {\n" \
    "    return vejo(d) == FLOOR\n" \
    "        && unit_at(my_x() + dx(d), my_y() + dy(d))\n" \
    "           == NOBODY;\n" \
    "}\n"

#define WALKS \
    "// Um passo rumo a (x, y): tenta y, depois x.\n" \
    "void anda(int x, int y) {\n" \
    "    int v = y < my_y() ? NORTH : SOUTH;\n" \
    "    int h = x < my_x() ? WEST : EAST;\n" \
    "    if (y != my_y() && livre(v)) {\n" \
    "        move(v);\n" \
    "    } else if (x != my_x() && livre(h)) {\n" \
    "        move(h);\n" \
    "    } else {\n" \
    "        // Alguém na frente: um passo para o lado.\n" \
    "        int d = (turn() + my_id()) % 4;\n" \
    "        if (livre(d)) { move(d); }\n" \
    "    }\n" \
    "}\n"

/* --- one hand on the wall --- */

static const char *const desvio_rows[] = {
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
static const ArenaScenario desvio = {
    .id = "desvio", .rows = desvio_rows, .goal_kind = GOAL_REACH, .max_turns = 30,
};
static const char *const desvio_bot =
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

static const char *const fio_rows[] = {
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
static const ArenaScenario fio = {
    .id = "fio", .rows = fio_rows, .deposit_amount = 3, .goal_kind = GOAL_STORE, .goal = 3, .max_turns = 70,
};
static const char *const fio_bot =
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

static const char *const busca_rows[] = {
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
static const ArenaScenario busca = {
    .id = "busca", .rows = busca_rows, .goal_kind = GOAL_REACH, .max_turns = 14,
};
static const char *const busca_bot =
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

/* --- orders as data --- */

static const char *const ordens_rows[] = {
    "############",
    "#*........*#",
    "#..........#",
    "#...r......#",
    "#...N.r...*#",
    "#...r......#",
    "#..........#",
    "#*........*#",
    "############",
    NULL,
};
static const ArenaScenario ordens = {
    .id = "ordens", .rows = ordens_rows, .deposit_amount = 3, .goal_kind = GOAL_STORE, .goal = 15, .max_turns = 60,
};
static const char *const ordens_bot =
    SIDES
    "\n"
    BESIDE
    "\n"
    FREE
    "\n"
    WALKS
    "\n"
    "// Cada ordem é um lugar onde colher.\n"
    "int lugar_x[5] = {1, 10, 1, 10, 10};\n"
    "int lugar_y[5] = {1, 1, 7, 7, 4};\n"
    "\n"
    "// shared(0) diz qual é a próxima ordem.\n"
    "int pega_ordem(void) {\n"
    "    int proxima = shared(0);\n"
    "    // TODO: o rato que pegar agora precisa deixar\n"
    "    // a fila pronta para o rato seguinte.\n"
    "    return proxima;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // recall(0): a minha ordem, mais 1. 0: nenhuma.\n"
    "    int minha = recall(0);\n"
    "    if (minha == 0) {\n"
    "        minha = pega_ordem() + 1;\n"
    "        remember(0, minha);\n"
    "    }\n"
    "    int d = ao_lado(NEST);\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        if (d >= 0) {\n"
    "            // Entregou: pode pegar outra.\n"
    "            drop(d);\n"
    "            remember(0, 0);\n"
    "        } else {\n"
    "            anda(nest_x(), nest_y());\n"
    "        }\n"
    "        return;\n"
    "    }\n"
    "    d = ao_lado(CRUMBS);\n"
    "    if (d >= 0) {\n"
    "        gather(d);\n"
    "    } else if (minha <= 5) {\n"
    "        int i = minha - 1;\n"
    "        anda(lugar_x[i], lugar_y[i]);\n"
    "    } else {\n"
    "        // Sem ordens: sai da frente do ninho.\n"
    "        anda(6, 1);\n"
    "    }\n"
    "}\n";

/* --- a state machine --- */

static const char *const estados_rows[] = {
    "###########",
    "#N...#....#",
    "#.r..#..*.#",
    "#....#....#",
    "#....#....#",
    "#.........#",
    "###########",
    NULL,
};
static const ArenaScenario estados = {
    .id = "estados", .rows = estados_rows, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 62,
};
static const char *const estados_bot =
    SIDES
    "\n"
    BESIDE
    "\n"
    FREE
    "\n"
    "// Um passo rumo a (x, y): tenta y, depois x.\n"
    "void anda(int x, int y) {\n"
    "    int v = y < my_y() ? NORTH : SOUTH;\n"
    "    int h = x < my_x() ? WEST : EAST;\n"
    "    if (y != my_y() && livre(v)) {\n"
    "        move(v);\n"
    "    } else if (x != my_x() && livre(h)) {\n"
    "        move(h);\n"
    "    }\n"
    "}\n"
    "\n"
    "enum { IDA, COLHE, VOLTA, ENTREGA };\n"
    "\n"
    "int estou(int x, int y) {\n"
    "    return my_x() == x && my_y() == y;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int estado = recall(0);\n"
    "\n"
    "    // 1. Há motivo para mudar de estado?\n"
    "    if (estado == IDA && estou(5, 5)) {\n"
    "        estado = COLHE;\n"
    "    }\n"
    "    if (estado == COLHE &&\n"
    "        my_cargo() == cargo_max()) {\n"
    "        // TODO: direto para o ninho há uma parede.\n"
    "        // Antes, é preciso voltar até a porta.\n"
    "        estado = ENTREGA;\n"
    "    }\n"
    "    if (estado == ENTREGA && my_cargo() == 0) {\n"
    "        estado = IDA;\n"
    "    }\n"
    "    remember(0, estado);\n"
    "\n"
    "    // 2. O que fazer em cada um.\n"
    "    int d;\n"
    "    switch (estado) {\n"
    "        case IDA:\n"
    "            anda(5, 5);\n"
    "            break;\n"
    "        case COLHE:\n"
    "            d = ao_lado(CRUMBS);\n"
    "            if (d >= 0) { gather(d); }\n"
    "            else { anda(8, 2); }\n"
    "            break;\n"
    "        case ENTREGA:\n"
    "            d = ao_lado(NEST);\n"
    "            if (d >= 0) { drop(d); }\n"
    "            else { anda(1, 1); }\n"
    "            break;\n"
    "    }\n"
    "}\n";

/* --- being told --- */

static const char *const alarme_rows[] = {
    "############",
    "#r........r#",
    "#..........#",
    "#....N.....#",
    "#..........#",
    "#........###",
    "#.....b..#r#",
    "#........###",
    "############",
    NULL,
};
static const ArenaScenario alarme = {
    .id = "alarme", .rows = alarme_rows, .goal_kind = GOAL_DEFEAT, .goal = 3, .max_turns = 70,
    .bug_first_turn = 4, .bug_every = 12, .bug_max = 1,
};
static const char *const alarme_bot =
    SIDES
    "\n"
    BITES
    "\n"
    FREE
    "\n"
    WALKS
    "\n"
    "// O jogo chama esta função só quando um inimigo\n"
    "// aparece. Não é preciso procurar todo turno.\n"
    "void on_enemy_detected(int x, int y) {\n"
    "    // TODO: escreva no mural. Em 0, quando foi:\n"
    "    // turn() + 1, porque 0 quer dizer nunca.\n"
    "    // Em 1 e 2, onde foi: x e y.\n"
    "}\n"
    "\n"
    "// O alarme vale por 14 turnos.\n"
    "int tocando(void) {\n"
    "    return shared(0) > 0 && turn() - shared(0) < 14;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (morde()) { return; }\n"
    "    // Todos leem o mesmo aviso, e vão até lá.\n"
    "    if (tocando()) { anda(shared(1), shared(2)); }\n"
    "}\n";

/* --- plans that trade places --- */

static const char *const planos_rows[] = {
    "############",
    "#N.r....*..#",
    "#..........#",
    "#r.......*.#",
    "#..........#",
    "#....*.....#",
    "#..........#",
    "#.........b#",
    "############",
    NULL,
};
static const ArenaScenario planos = {
    .id = "planos", .rows = planos_rows, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 12, .max_turns = 95,
    .bug_first_turn = 20, .bug_every = 15, .bug_max = 2,
};
static const char *const planos_bot =
    SIDES
    "\n"
    BITES
    "\n"
    BESIDE
    "\n"
    FREE
    "\n"
    WALKS
    "\n"
    "// Plano 1: encher o ninho.\n"
    "void colhe(void) {\n"
    "    int d = ao_lado(NEST);\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        if (d >= 0) { drop(d); }\n"
    "        else { anda(nest_x(), nest_y()); }\n"
    "        return;\n"
    "    }\n"
    "    d = ao_lado(CRUMBS);\n"
    "    if (d >= 0) {\n"
    "        gather(d);\n"
    "    } else if (nearest_x(CRUMBS) >= 0) {\n"
    "        anda(nearest_x(CRUMBS), nearest_y(CRUMBS));\n"
    "    } else {\n"
    "        anda(8, 3);\n"
    "    }\n"
    "}\n"
    "\n"
    "// Plano 2: ir até o inimigo mais perto e morder.\n"
    "void defende(void) {\n"
    "    if (!morde()) { anda(enemy_x(), enemy_y()); }\n"
    "}\n"
    "\n"
    "enum { COLHE, DEFENDE };\n"
    "\n"
    "// O único lugar que escolhe.\n"
    "int plano(void) {\n"
    "    // TODO: quando vale a pena parar de colher?\n"
    "    return COLHE;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    switch (plano()) {\n"
    "        case DEFENDE: defende(); break;\n"
    "        default: colhe(); break;\n"
    "    }\n"
    "}\n";

/* --- what is worth the walk --- */

static const char *const achados_rows[] = {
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
static const ArenaScenario achados = {
    .id = "achados", .rows = achados_rows, .deposit_amount = 7, .goal_kind = GOAL_STORE, .goal = 14, .max_turns = 85,
};
static const char *const achados_bot =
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

static const char *const fort_rows[] = {"######", "#NrX.#", "######", NULL};
static const ArenaScenario fort = {
    .id = "forte", .rows = fort_rows, .goal_kind = GOAL_FORTIFY, .goal = 4, .max_turns = 12,
};
static const char *const fort_bot =
    "void on_turn_started(void) {\n"
    "    int k = building_at(3, 1);\n"
    "    if (k == -TOWER) attack(EAST);\n"
    "    else if (!k || work_left(3, 1)) {\n"
    "        build(EAST, TOWER);\n"
    "    } else if (integrity(3, 1) < 100) {\n"
    "        // TODO: reparar / repair\n"
    "    } else {\n"
    "        // TODO: reforçar / reinforce\n"
    "    }\n"
    "}\n";

static const char *const guard_rows[] = {"########", "#Nr^MX.#", "########", NULL};
static const ArenaScenario guard = {
    .id = "vigia", .rows = guard_rows, .goal_kind = GOAL_GUARD, .goal = 2, .max_turns = 6,
};
static const char *const guard_bot =
    "void on_turn_started(void) {\n"
    "    int x = my_x() + 1;\n"
    "    if (trap_at(x, 1) > 0) {\n"
    "        // TODO: desarmar / disarm\n"
    "    } else if (my_x() < 4) move(EAST);\n"
    "    else if (!trap_at(x, 1)) {\n"
    "        // TODO: pôr cola / set glue\n"
    "    }\n"
    "}\n";

static const char *const supply_rows[] = {"#######", "#.Nr*.#", "#######", NULL};
static const ArenaScenario supply = {
    .id = "remessa", .rows = supply_rows, .goal_kind = GOAL_SUPPLY, .goal = 4,
    .deposit_amount = 3, .max_turns = 12,
};
static const char *const supply_bot =
    "void on_colony_turn(void) {\n"
    "    if (round_left() == 1) {\n"
    "        // TODO: recrutar / recruit\n"
    "    }\n"
    "}\n\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() == 3) {\n"
    "        // TODO: entregar / deliver\n"
    "    } else if (look(4, 1) == CRUMBS) {\n"
    "        gather(EAST);\n"
    "    }\n"
    "}\n";

static const ArenaScenario recover = {
    .id = "folego", .rows = supply_rows, .goal_kind = GOAL_RECOVER, .goal = 4,
    .deposit_amount = 4, .max_turns = 6,
};
static const char *const recover_bot =
    "void on_turn_started(void) {\n"
    "    // TODO: sem fôlego / out of breath\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        drop(WEST);\n"
    "    } else {\n"
    "        gather(EAST);\n"
    "    }\n"
    "}\n";

/* --- the round turns --- */

static const char *const round_rows[] = {
    "###########",
    "#.........#",
    "#.........#",
    "#.........#",
    "#.*..r..N.#",
    "###########",
    NULL,
};
static const ArenaScenario round_map = {
    .id = "rodadas", .rows = round_rows, .goal_kind = GOAL_STORE, .goal = 6,
    .deposit_amount = 6, .max_turns = 24, .rounds = true, .first_event = ROUND_JAMMING,
};
static const char *const round_bot =
    SIDES
    "\n"
    BESIDE
    "\n"
    FREE
    "\n"
    WALKS
    "\n"
    "void on_turn_started(void) {\n"
    "    // A cada 12 turnos a rodada vira.\n"
    "    // event() diz o que veio.\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = ao_lado(NEST);\n"
    "        if (d >= 0) { drop(d); }\n"
    "        else {\n"
    "            // TODO: nest_x(), nest_y().\n"
    "            anda(nearest_x(NEST), nearest_y(NEST));\n"
    "        }\n"
    "        return;\n"
    "    }\n"
    "    int d = ao_lado(CRUMBS);\n"
    "    if (d >= 0) {\n"
    "        gather(d);\n"
    "        return;\n"
    "    }\n"
    "    int x = nearest_x(CRUMBS);\n"
    "    int y = nearest_y(CRUMBS);\n"
    "    if (x >= 0) {\n"
    "        remember(0, x);\n"
    "        remember(1, y);\n"
    "    }\n"
    "    // a busca cala: use o guardado.\n"
    "    // TODO: troque x e y pelo guardado.\n"
    "    anda(x, y);\n"
    "}\n";

/* --- the table --- */

const ArenaField field_lessons[FIELD_LESSONS] = {
    {{"A mão na parede", "A hand on the wall"},
     {"Leve o rato até ><. Ele anda reto enquanto pode, e aqui isso vira um círculo. Neste mapa, siga a parede da direita para sair do círculo. Em outros mapas, uma parede isolada pode prender o rato.",
      "Take the rat to ><. It goes straight while it can, and here that becomes a circle. On this map, follow the right wall to escape the loop. On other maps an isolated wall can trap the rat."},
     {"Quem segue a parede da direita tenta a direita antes de seguir em frente: int tenta[4] = {d + 1, d, d + 3, d + 2};",
      "Whoever follows the wall on the right tries right before going ahead: int tenta[4] = {d + 1, d, d + 3, d + 2};"},
     &desvio, &desvio_bot, true, NULL},
    {{"O fio do caminho", "The thread back"},
     {"Guarde 3 bytes. O rato acha as migalhas com a mão na parede e anota cada passo numa pilha. Falta usá-la para voltar.",
      "Store 3 bytes. The rat finds the crumbs with a hand on the wall and writes each step on a stack. What is missing is using it to come back."},
     {"O topo é shared(0), e o passo dele, shared(topo). Tire-o com share(0, topo - 1) e devolva o contrário: (passo + 2) % 4.",
      "The top is shared(0), and its step, shared(topo). Take it off with share(0, topo - 1) and return the opposite: (passo + 2) % 4."},
     &fio, &fio_bot, true, NULL},
    {{"O caminho mais curto", "The shortest path"},
     {"Chegue a >< em 14 turnos: só o caminho mais curto serve. A busca olha primeiro tudo o que está a 1 passo, depois a 2, a 3... Falta a fila andar.",
      "Reach >< in 14 turns: only the shortest path will do. The search looks first at all that is 1 step away, then 2, then 3... The queue is not moving yet."},
     {"Cada célula nova entra no fim da fila, para ter a vez dela depois das que já estão lá: fila[fim] = v; fim++;",
      "Each new cell enters at the end of the queue, to have its turn after those already there: fila[fim] = v; fim++;"},
     &busca, &busca_bot, true, NULL},
    {{"O que vale o desvio", "Worth the detour"},
     {"Guarde 14 bytes em 85 turnos. Há três peças no chão, e o rato veste uma por vez. Ele mesmo pega a de nota maior: falta a função que dá a nota.",
      "Store 14 bytes in 85 turns. There are three items on the ground, and the rat wears one at a time. It takes the one with the highest note by itself: what is missing is the function that gives the note."},
     {"Uma nota para cada peça, conforme o que o rato faz: if (item == BAG) { return 3; } if (item == LAMP) { return 2; } return 0;  É uma função de avaliação.",
      "A note for each item, by what this rat does: if (item == BAG) { return 3; } if (item == LAMP) { return 2; } return 0;  This is an evaluation function."},
     &achados, &achados_bot, true, NULL},
    {{"Uma ordem para cada um", "One order for each"},
     {"Guarde 15 bytes em 60 turnos. São 5 depósitos e 3 ratos, e todos correm para o mesmo. As ordens já estão escritas; falta cada rato tirar a sua.",
      "Store 15 bytes in 60 turns. There are 5 deposits and 3 rats, and all run to the same one. The orders are written; each rat must take its own."},
     {"Quem pega a ordem avança a fila para o próximo: share(0, proxima + 1);  Este é o padrão Command: a ordem vira um dado que pode esperar.",
      "Whoever takes the order moves the queue on for the next: share(0, proxima + 1);  This is the Command pattern: the order becomes data that can wait."},
     &ordens, &ordens_bot, true, NULL},
    {{"Um estado por vez", "One state at a time"},
     {"Guarde 6 bytes. A porta fica em (5, 5), e na mesma célula o rato às vezes vai e às vezes volta: só o estado diz qual. Falta um estado para a volta.",
      "Store 6 bytes. The door is at (5, 5), and on the same cell the rat is sometimes going and sometimes coming back: only the state tells. One state is missing, for the way back."},
     {"Com a bochecha cheia, vá para VOLTA: if (estado == VOLTA && estou(5, 5)) { estado = ENTREGA; } e, no switch, case VOLTA: anda(5, 5); break;",
      "With full cheeks, go to VOLTA: if (estado == VOLTA && estou(5, 5)) { estado = ENTREGA; } and, in the switch, case VOLTA: anda(5, 5); break;"},
     &estados, &estados_bot, true, NULL},
    {{"O alarme", "The alarm"},
     {"Derrube 3 insetos. Só a sentinela os vê chegar, e ela está atrás da parede. O jogo chama on_enemy_detected quando alguém vê um inseto. Avise os outros onde ele está.",
      "Beat 3 bugs. Only the sentinel sees them arrive, and it is behind a wall. The game calls on_enemy_detected when somebody sees a bug. Tell the others where it is."},
     {"share(0, turn() + 1); share(1, x); share(2, y);  Este é o padrão Observer: quem quer saber é avisado, e não precisa perguntar todo turno.",
      "share(0, turn() + 1); share(1, x); share(2, y);  This is the Observer pattern: whoever wants to know is told, and need not ask every turn."},
     &alarme, &alarme_bot, true, NULL},
    {{"Um plano para cada hora", "A plan for each moment"},
     {"Guarde 12 bytes. Os insetos chegam no turno 20, e uma colônia que só colhe não sobrevive. Os dois planos estão prontos; falta escolher a hora de cada um.",
      "Store 12 bytes. The bugs come on turn 20, and a colony that only gathers does not survive. Both plans are ready; what is missing is choosing the moment for each."},
     {"enemy_x() é -1 se ninguém vê um inimigo: if (enemy_x() >= 0) { return DEFENDE; }  Este é o padrão Strategy: nas batalhas, troque o plano pelo event().",
      "enemy_x() is -1 if nobody sees an enemy: if (enemy_x() >= 0) { return DEFENDE; }  This is the Strategy pattern: in battles, change plans by event()."},
     &planos, &planos_bot, true, NULL},
    {{"Retome a torre", "Retake the tower"},
     {"Destrua a torre, reconstrua, repare e reforce. Cada etapa vale um ponto.",
      "Destroy, rebuild, repair and brace the tower. Each step earns one point."},
     {"A obra pronta ainda tem dano. Use repair(EAST); abaixo de 100% e reinforce(EAST); a 100%.",
      "The finished tower is damaged. Use repair(EAST); below 100% and reinforce(EAST); at 100%."},
     &fort, &fort_bot, true, NULL},
    {{"Vigia com mochila", "Guard with a bag"},
     {"Desarme a cola, vista a mochila em (4,1) e proteja (5,1) com cola própria.",
      "Disarm the glue, wear the bag at (4,1) and guard (5,1) with your own glue."},
     {"trap_at positivo indica perigo. Use disarm(EAST); e, após pegar a mochila, set_trap(EAST, GLUE);",
      "Positive trap_at means danger. Use disarm(EAST); then, after taking the bag, set_trap(EAST, GLUE);"},
     &guard, &guard_bot, true, NULL},
    {{"Um fôlego a mais", "A second wind"},
     {"Entregue 4 bytes em 6 turnos. Comece com 1 de fôlego. Colher custa 1. Entregar no ninho recupera 10, mesmo sem encher a carga.",
      "Deliver 4 bytes in 6 turns. You start with 1 breath. Gathering costs 1. Dropping at the nest restores 10 even with a partial load."},
     {"No segundo turno, entregue o primeiro byte. Antes do if, use if (breath() == 0 && my_cargo()) { drop(WEST); return; }",
      "Deliver the first byte on turn two. Before the if, use if (breath() == 0 && my_cargo()) { drop(WEST); return; }"},
     &recover, &recover_bot, true, NULL},
    {{"Última remessa", "Last shipment"},
     {"Entregue 3 bytes e recrute mais um rato até o fim da primeira rodada. Você já tem 3 bytes.",
      "Deliver 3 bytes and recruit a rat by the end of round one. You already have 3 bytes."},
     {"drop(WEST); entrega a carga. Com 6 bytes, recruit(WORKER); cabe no último turno da rodada.",
      "drop(WEST); delivers the load. With 6 bytes, recruit(WORKER); fits on the last turn of the round."},
     &supply, &supply_bot, true, NULL},
    {{"A rodada vira", "The round turns"},
     {"Leve 6 bytes ao ninho em 24 turnos. A cada 12 turnos a rodada vira e o evento muda as regras: na interferência, as buscas respondem -1. O ninho e o depósito já foram vistos.",
      "Take 6 bytes to the nest in 24 turns. Every 12 turns the round turns and the event changes the rules: in a jamming, the searches answer -1. The nest and the deposit were already seen."},
     {"Guarde o que a busca achou quando ela responde e use o guardado quando ela calar. Para o ninho, nest_x() e nest_y() nunca calam.",
      "Keep what the search found when it answers and use it when it goes quiet. For the nest, nest_x() and nest_y() never go quiet."},
     &round_map, &round_bot, true, NULL},
};
