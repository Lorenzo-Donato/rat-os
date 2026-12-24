/* The training grounds on dynamic behaviour: which function runs is a
 * value, chosen by the state or by the rat. */
#include "arena/field_lesson_parts.h"

/* --- a state machine where each state is a function --- */

static const char *const rows_reflexos[] = {
    "############",
    "#N....#....#",
    "#.....#..*.#",
    "#..r..#....#",
    "#.....#....#",
    "#.....#....#",
    "#......b...#",
    "############",
    NULL,
};
const ArenaScenario map_reflexos = {
    .id = "reflexos", .rows = rows_reflexos, .deposit_amount = 9, .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 80,
    .bug_first_turn = 12, .bug_every = 70, .bug_max = 1,
};
const char *const code_reflexos =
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
    "enum { IDA, COLHE, VOLTA, ENTREGA };\n"
    "\n"
    "int estou(int x, int y) {\n"
    "    return my_x() == x && my_y() == y;\n"
    "}\n"
    "\n"
    "// Cada reflexo joga o turno e devolve o\n"
    "// estado do próximo.\n"
    "int ida(void) {\n"
    "    anda(6, 6);\n"
    "    return estou(5, 6) ? COLHE : IDA;\n"
    "}\n"
    "\n"
    "int colhe(void) {\n"
    "    int d = ao_lado(CRUMBS);\n"
    "    if (my_cargo() == cargo_max()) { return VOLTA; }\n"
    "    if (d >= 0) { gather(d); }\n"
    "    else { anda(9, 3); }\n"
    "    return COLHE;\n"
    "}\n"
    "\n"
    "int volta(void) {\n"
    "    anda(6, 6);\n"
    "    return estou(7, 6) ? ENTREGA : VOLTA;\n"
    "}\n"
    "\n"
    "int entrega(void) {\n"
    "    int d = ao_lado(NEST);\n"
    "    if (my_cargo() == 0) { return IDA; }\n"
    "    if (d >= 0) { drop(d); }\n"
    "    else { anda(1, 1); }\n"
    "    return ENTREGA;\n"
    "}\n"
    "\n"
    "int (*const reflexos[])(void) = {\n"
    "    ida, colhe, volta, entrega};\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // Morder vale em qualquer estado.\n"
    "    if (morde()) { return; }\n"
    "    int estado = recall(0);\n"
    "    // TODO: ela devolve o próximo estado, e\n"
    "    // ninguém o guarda com remember(0, ...).\n"
    "    reflexos[estado]();\n"
    "}\n";

/* --- one program, several roles --- */

static const char *const rows_papeis[] = {
    "############",
    "#..r......*#",
    "#..........#",
    "#........*.#",
    "#N.r.......#",
    "#........*.#",
    "#..........#",
    "#..r......b#",
    "############",
    NULL,
};
const ArenaScenario map_papeis = {
    .id = "papeis", .rows = rows_papeis, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 12, .max_turns = 110,
    .bug_first_turn = 8, .bug_every = 12, .bug_max = 2,
};
const char *const code_papeis =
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
    "// Um papel é uma função que joga o turno.\n"
    "typedef void (*Papel)(void);\n"
    "\n"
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
    "        anda(8, 4);\n"
    "    }\n"
    "}\n"
    "\n"
    "void guarda(void) {\n"
    "    if (morde()) { return; }\n"
    "    if (enemy_x() >= 0) {\n"
    "        anda(enemy_x(), enemy_y());\n"
    "    } else {\n"
    "        anda(6, 4);\n"
    "    }\n"
    "}\n"
    "\n"
    "Papel papeis[] = {guarda, colhe, colhe};\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: cada rato tem um número, my_id().\n"
    "    // Aqui, todos fazem o mesmo papel.\n"
    "    papeis[0]();\n"
    "}\n";
