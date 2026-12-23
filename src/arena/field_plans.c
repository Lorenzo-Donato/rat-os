/* Training grounds on deciding: orders, states, alarms and plans. */
#include "arena/field_lesson_parts.h"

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

/* --- orders as data --- */

static const char *const rows_ordens[] = {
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
const ArenaScenario map_ordens = {
    .id = "ordens", .rows = rows_ordens, .deposit_amount = 3, .goal_kind = GOAL_STORE, .goal = 15, .max_turns = 60,
};
const char *const code_ordens =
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

static const char *const rows_estados[] = {
    "###########",
    "#N...#....#",
    "#.r..#..*.#",
    "#....#....#",
    "#....#....#",
    "#.........#",
    "###########",
    NULL,
};
const ArenaScenario map_estados = {
    .id = "estados", .rows = rows_estados, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 62,
};
const char *const code_estados =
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

static const char *const rows_alarme[] = {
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
const ArenaScenario map_alarme = {
    .id = "alarme", .rows = rows_alarme, .goal_kind = GOAL_DEFEAT, .goal = 3, .max_turns = 70,
    .bug_first_turn = 4, .bug_every = 12, .bug_max = 1,
};
const char *const code_alarme =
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

static const char *const rows_planos[] = {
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
const ArenaScenario map_planos = {
    .id = "planos", .rows = rows_planos, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 12, .max_turns = 95,
    .bug_first_turn = 20, .bug_every = 15, .bug_max = 2,
};
const char *const code_planos =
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
