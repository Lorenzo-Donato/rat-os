#ifndef RATOS_FIELD_LESSON_PARTS_H
#define RATOS_FIELD_LESSON_PARTS_H

#include "arena/arena.h"

/* The algorithm training grounds: maps, starting programs and the C that
 * several of them start with. */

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

extern const ArenaScenario map_desvio;
extern const char *const code_desvio;
extern const char *const code_desvio_en;
extern const ArenaScenario map_fio;
extern const char *const code_fio;
extern const char *const code_fio_en;
extern const ArenaScenario map_busca;
extern const char *const code_busca;
extern const char *const code_busca_en;
extern const ArenaScenario map_ordens;
extern const char *const code_ordens;
extern const char *const code_ordens_en;
extern const ArenaScenario map_estados;
extern const char *const code_estados;
extern const char *const code_estados_en;
extern const ArenaScenario map_alarme;
extern const char *const code_alarme;
extern const char *const code_alarme_en;
extern const ArenaScenario map_planos;
extern const char *const code_planos;
extern const char *const code_planos_en;
extern const ArenaScenario map_reflexos;
extern const char *const code_reflexos;
extern const char *const code_reflexos_en;
extern const ArenaScenario map_papeis;
extern const char *const code_papeis;
extern const char *const code_papeis_en;
extern const ArenaScenario map_achados;
extern const char *const code_achados;
extern const char *const code_achados_en;
extern const ArenaScenario map_fort;
extern const char *const code_fort;
extern const ArenaScenario map_guard;
extern const char *const code_guard;
extern const ArenaScenario map_supply;
extern const char *const code_supply;
extern const ArenaScenario map_recover;
extern const char *const code_recover;
extern const ArenaScenario map_rodada;
extern const char *const code_rodada;
extern const char *const code_rodada_en;

#endif
