/* The starting programs of the training grounds on deciding, and on rounds,
 * with the comments in English. */
#include "arena/field_lesson_parts.h"
#include "arena/field_lesson_parts_en.h"

#define EN_BITES \
    "// Bites the enemy beside. Returns 1 if any.\n" \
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

const char *const code_ordens_en =
    EN_SIDES
    "\n"
    EN_BESIDE
    "\n"
    EN_FREE
    "\n"
    EN_WALKS
    "\n"
    "// Each order is a place to gather.\n"
    "int lugar_x[5] = {1, 10, 1, 10, 10};\n"
    "int lugar_y[5] = {1, 1, 7, 7, 4};\n"
    "\n"
    "// shared(0) tells which order is next.\n"
    "int pega_ordem(void) {\n"
    "    int proxima = shared(0);\n"
    "    // TODO: the rat that takes one now must\n"
    "    // leave the queue ready for the next rat.\n"
    "    return proxima;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // recall(0): my order, plus 1. 0: none.\n"
    "    int minha = recall(0);\n"
    "    if (minha == 0) {\n"
    "        minha = pega_ordem() + 1;\n"
    "        remember(0, minha);\n"
    "    }\n"
    "    int d = ao_lado(NEST);\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        if (d >= 0) {\n"
    "            // Delivered: it can take another.\n"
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
    "        // No orders: get out of the nest's way.\n"
    "        anda(6, 1);\n"
    "    }\n"
    "}\n";

const char *const code_estados_en =
    EN_SIDES
    "\n"
    EN_BESIDE
    "\n"
    EN_FREE
    "\n"
    "// One step toward (x, y): tries y, then x.\n"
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
    "    // 1. Is there a reason to change state?\n"
    "    if (estado == IDA && estou(5, 5)) {\n"
    "        estado = COLHE;\n"
    "    }\n"
    "    if (estado == COLHE &&\n"
    "        my_cargo() == cargo_max()) {\n"
    "        // TODO: a wall blocks the straight way.\n"
    "        // The rat must go back to the door first.\n"
    "        estado = ENTREGA;\n"
    "    }\n"
    "    if (estado == ENTREGA && my_cargo() == 0) {\n"
    "        estado = IDA;\n"
    "    }\n"
    "    remember(0, estado);\n"
    "\n"
    "    // 2. What to do in each one.\n"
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

const char *const code_alarme_en =
    EN_SIDES
    "\n"
    EN_BITES
    "\n"
    EN_FREE
    "\n"
    EN_WALKS
    "\n"
    "// The game calls this only when an enemy\n"
    "// shows up. No need to search every turn.\n"
    "void on_enemy_detected(int x, int y) {\n"
    "    // TODO: write on the board. In 0, when:\n"
    "    // turn() + 1, because 0 means never.\n"
    "    // In 1 and 2, where: x and y.\n"
    "}\n"
    "\n"
    "// The alarm lasts for 14 turns.\n"
    "int tocando(void) {\n"
    "    return shared(0) > 0 && turn() - shared(0) < 14;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (morde()) { return; }\n"
    "    // All read the same warning, and go there.\n"
    "    if (tocando()) { anda(shared(1), shared(2)); }\n"
    "}\n";

const char *const code_planos_en =
    EN_SIDES
    "\n"
    EN_BITES
    "\n"
    EN_BESIDE
    "\n"
    EN_FREE
    "\n"
    EN_WALKS
    "\n"
    "// Plan 1: fill the nest.\n"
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
    "// Plan 2: go to the nearest enemy and bite.\n"
    "void defende(void) {\n"
    "    if (!morde()) { anda(enemy_x(), enemy_y()); }\n"
    "}\n"
    "\n"
    "enum { COLHE, DEFENDE };\n"
    "\n"
    "// The only place that chooses.\n"
    "int plano(void) {\n"
    "    // TODO: when is it worth it to stop gathering?\n"
    "    return COLHE;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    switch (plano()) {\n"
    "        case DEFENDE: defende(); break;\n"
    "        default: colhe(); break;\n"
    "    }\n"
    "}\n";

const char *const code_rodada_en =
    EN_SIDES
    "\n"
    EN_BESIDE
    "\n"
    EN_FREE
    "\n"
    EN_WALKS
    "\n"
    "void on_turn_started(void) {\n"
    "    // Every 12 turns the round changes.\n"
    "    // event() tells what came.\n"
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
    "    // the search goes silent: use what you kept.\n"
    "    // TODO: replace x and y with what you kept.\n"
    "    anda(x, y);\n"
    "}\n";
