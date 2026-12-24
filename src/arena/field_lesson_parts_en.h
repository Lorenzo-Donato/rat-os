#ifndef RATOS_FIELD_LESSON_PARTS_EN_H
#define RATOS_FIELD_LESSON_PARTS_EN_H

/* What several of the algorithm training grounds begin with, with the
 * comments in English. The code is the same as in field_lesson_parts.h:
 * a test compares each starting program with its Portuguese one. */

#define EN_SIDES \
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
    "// What is on the cell beside, in direction d.\n" \
    "int vejo(int d) {\n" \
    "    return look(my_x() + dx(d), my_y() + dy(d));\n" \
    "}\n"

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

#define EN_BESIDE \
    "// The direction where 'isto' is beside, or -1.\n" \
    "int ao_lado(int isto) {\n" \
    "    for (int d = 0; d < 4; d++) {\n" \
    "        if (vejo(d) == isto) { return d; }\n" \
    "    }\n" \
    "    return -1;\n" \
    "}\n"

#define EN_FREE \
    "// Can the rat step there now?\n" \
    "int livre(int d) {\n" \
    "    return vejo(d) == FLOOR\n" \
    "        && unit_at(my_x() + dx(d), my_y() + dy(d))\n" \
    "           == NOBODY;\n" \
    "}\n"

#define EN_WALKS \
    "// One step toward (x, y): tries y, then x.\n" \
    "void anda(int x, int y) {\n" \
    "    int v = y < my_y() ? NORTH : SOUTH;\n" \
    "    int h = x < my_x() ? WEST : EAST;\n" \
    "    if (y != my_y() && livre(v)) {\n" \
    "        move(v);\n" \
    "    } else if (x != my_x() && livre(h)) {\n" \
    "        move(h);\n" \
    "    } else {\n" \
    "        // Someone ahead: one step to the side.\n" \
    "        int d = (turn() + my_id()) % 4;\n" \
    "        if (livre(d)) { move(d); }\n" \
    "    }\n" \
    "}\n"

#endif
