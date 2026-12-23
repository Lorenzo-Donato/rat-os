/* Training grounds on works, breath, rounds and shipments. */
#include "arena/field_lesson_parts.h"

static const char *const rows_fort[] = {"######", "#NrX.#", "######", NULL};
const ArenaScenario map_fort = {
    .id = "forte", .rows = rows_fort, .goal_kind = GOAL_FORTIFY, .goal = 4, .max_turns = 12,
};
const char *const code_fort =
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

static const char *const rows_guard[] = {"########", "#Nr^MX.#", "########", NULL};
const ArenaScenario map_guard = {
    .id = "vigia", .rows = rows_guard, .goal_kind = GOAL_GUARD, .goal = 2, .max_turns = 6,
};
const char *const code_guard =
    "void on_turn_started(void) {\n"
    "    int x = my_x() + 1;\n"
    "    if (trap_at(x, 1) > 0) {\n"
    "        // TODO: desarmar / disarm\n"
    "    } else if (my_x() < 4) move(EAST);\n"
    "    else if (!trap_at(x, 1)) {\n"
    "        // TODO: pôr cola / set glue\n"
    "    }\n"
    "}\n";

static const char *const rows_supply[] = {"#######", "#.Nr*.#", "#######", NULL};
const ArenaScenario map_supply = {
    .id = "remessa", .rows = rows_supply, .goal_kind = GOAL_SUPPLY, .goal = 4,
    .deposit_amount = 3, .max_turns = 12,
};
const char *const code_supply =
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

const ArenaScenario map_recover = {
    .id = "folego", .rows = rows_supply, .goal_kind = GOAL_RECOVER, .goal = 4,
    .deposit_amount = 4, .max_turns = 6,
};
const char *const code_recover =
    "void on_turn_started(void) {\n"
    "    // TODO: sem fôlego / out of breath\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        drop(WEST);\n"
    "    } else {\n"
    "        gather(EAST);\n"
    "    }\n"
    "}\n";

/* --- the round turns --- */

static const char *const rows_rodada[] = {
    "###########",
    "#.........#",
    "#.........#",
    "#.........#",
    "#.*..r..N.#",
    "###########",
    NULL,
};
const ArenaScenario map_rodada = {
    .id = "rodadas", .rows = rows_rodada, .goal_kind = GOAL_STORE, .goal = 6,
    .deposit_amount = 6, .max_turns = 24, .rounds = true, .first_event = ROUND_JAMMING,
};
const char *const code_rodada =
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
