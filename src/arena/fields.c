#include "arena/fields.h"

#include <stdio.h>
#include <string.h>

#include "arena/field_lessons.h"
#include "arena/rivals.h"
#include "arena/run_code.h"
#include "arena/scenarios.h"

/* --- 1: one call ------------------------------------------------------------- */

static const char *const passo_rows[] = {
    "#########",
    "#Nr....X#",
    "#########",
    NULL,
};
static const ArenaScenario passo = {
    .id = "passo", .rows = passo_rows, .goal_kind = GOAL_REACH, .max_turns = 12,
};
static const char *const passo_bot =
    "// O jogo chama esta função uma vez por turno,\n"
    "// para cada rato.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // Uma ação por turno: aqui, um passo.\n"
    "    // Para que lado fica a marca?\n"
    "    move(WEST);\n"
    "}\n";

/* --- 2: if / else ------------------------------------------------------------ */

static const char *const curva_rows[] = {
    "#######",
    "#Nr...#",
    "#####.#",
    "#####.#",
    "#####X#",
    "#######",
    NULL,
};
static const ArenaScenario curva = {
    .id = "curva", .rows = curva_rows, .goal_kind = GOAL_REACH, .max_turns = 16,
};
static const char *const curva_bot =
    "// (0,0) fica no alto à esquerda. x cresce para\n"
    "// a direita e y para baixo. look(x,y) consulta.\n"
    "// move pede um passo. Uma ação por turno.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (look(my_x() + 1, my_y()) == FLOOR) {\n"
    "        move(EAST);\n"
    "    }\n"
    "    // TODO: e senão? O corredor vira para o sul.\n"
    "}\n";

/* --- 3: if inside if --------------------------------------------------------- */

static const char *const entrega_rows[] = {
    "#########",
    "#Nr...*.#",
    "#########",
    NULL,
};
static const ArenaScenario entrega = {
    .id = "entrega", .rows = entrega_rows, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 40,
};
static const char *const entrega_bot =
    "// gather pega 1 byte das migalhas ao lado.\n"
    "// drop entrega tudo no ninho ao lado.\n"
    "// A bochecha do rato leva cargo_max() bytes.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        if (look(my_x() + 1, my_y()) == CRUMBS) {\n"
    "            gather(EAST);\n"
    "        } else {\n"
    "            move(EAST);\n"
    "        }\n"
    "    } else {\n"
    "        // TODO: bochecha cheia.\n"
    "        // O ninho fica a oeste. Ao lado dele,\n"
    "        // drop(WEST); longe dele, ande.\n"
    "    }\n"
    "}\n";

/* --- 4: a loop over the directions --------------------------------------------- */

static const char *const dentes_rows[] = {
    "###########",
    "#N...b....#",
    "#.........#",
    "#.........#",
    "#b...r..B.#",
    "#.........#",
    "#.........#",
    "#....b....#",
    "###########",
    NULL,
};
static const ArenaScenario dentes = {
    .id = "dentes", .rows = dentes_rows, .goal_kind = GOAL_DEFEAT, .goal = 3, .max_turns = 60,
    .bug_first_turn = 8, .bug_every = 4, .bug_max = 1, /* one at a time */
};
static const char *const dentes_bot =
    "// Quanto x e y mudam em cada direção.\n"
    "// Estas funções estão prontas: no próximo ato\n"
    "// você escreve as suas.\n"
    "// NORTH é 0, EAST é 1, SOUTH é 2, WEST é 3.\n"
    "\n"
    "int dx(int d) {\n"
    "    if (d == EAST) { return 1; }\n"
    "    if (d == WEST) { return -1; }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "int dy(int d) {\n"
    "    if (d == SOUTH) { return 1; }\n"
    "    if (d == NORTH) { return -1; }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: este rato só olha para o leste.\n"
    "    // Repita para as quatro direções:\n"
    "    // for (int d = 0; d < 4; d++)\n"
    "    int d = EAST;\n"
    "    if (unit_at(my_x() + dx(d),\n"
    "                my_y() + dy(d)) == ENEMY) {\n"
    "        attack(d);\n"
    "        return;\n"
    "    }\n"
    "}\n";

/* --- 5: a function that decides -------------------------------------------------- */

static const char *const caminho_rows[] = {
    "##########",
    "#Nr......#",
    "#........#",
    "#........#",
    "#........#",
    "#.....*..#",
    "##########",
    NULL,
};
static const ArenaScenario caminho = {
    .id = "caminho", .rows = caminho_rows, .deposit_amount = 6, .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 60,
};
static const char *const caminho_bot =
    "// A direção do próximo passo de quem está aqui\n"
    "// e quer ir a (tx, ty).\n"
    "int passo_ate(int tx, int ty) {\n"
    "    if (tx > my_x()) { return EAST; }\n"
    "\n"
    "    // TODO: faltam as outras três direções.\n"
    "    // Oeste é o x menor. No mapa, y cresce\n"
    "    // para baixo, para o sul.\n"
    "    return NORTH;\n"
    "}\n"
    "\n"
    "int modulo(int n) {\n"
    "    if (n < 0) { return -n; }\n"
    "    return n;\n"
    "}\n"
    "\n"
    "// Soma a distância em x e em y.\n"
    "// 1 quer dizer ao lado.\n"
    "int distancia(int tx, int ty) {\n"
    "    return modulo(tx - my_x())\n"
    "         + modulo(ty - my_y());\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        // As migalhas ficam em (6, 5).\n"
    "        int d = passo_ate(6, 5);\n"
    "        if (distancia(6, 5) == 1) {\n"
    "            gather(d);\n"
    "        } else {\n"
    "            move(d);\n"
    "        }\n"
    "    } else {\n"
    "        int d = passo_ate(nest_x(), nest_y());\n"
    "        if (distancia(nest_x(), nest_y()) == 1) {\n"
    "            drop(d);\n"
    "        } else {\n"
    "            move(d);\n"
    "        }\n"
    "    }\n"
    "}\n";

/* --- 6: an array as a plan --------------------------------------------------------- */

static const char *const rota_rows[] = {
    "#######",
    "#Nr..##",
    "####.##",
    "##...##",
    "##.####",
    "##...X#",
    "#######",
    NULL,
};
static const ArenaScenario rota = {
    .id = "rota", .rows = rota_rows, .goal_kind = GOAL_REACH, .max_turns = 20,
};
static const char *const rota_bot =
    "// As variáveis somem no fim do turno.\n"
    "// O que o rato precisa lembrar vai em\n"
    "// remember(i, valor) e volta com recall(i).\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: a rota acaba no meio do labirinto.\n"
    "    // São 11 passos.\n"
    "    int rota[4] = {EAST, EAST, SOUTH, SOUTH};\n"
    "\n"
    "    // recall(0) começa em 0.\n"
    "    int i = recall(0);\n"
    "    move(rota[i]);\n"
    "    remember(0, i + 1);\n"
    "}\n";

/* --- 7: an answer through pointers ---------------------------------------------------- */

static const char *const radar_rows[] = {
    "############",
    "#N.r.......#",
    "#....*.....#",
    "#.....*....#",
    "#.*........#",
    "#..........#",
    "############",
    NULL,
};
static const ArenaScenario radar = {
    .id = "radar", .rows = radar_rows, .deposit_amount = 3, .goal_kind = GOAL_STORE, .goal = 9, .max_turns = 90,
};
static const char *const radar_bot =
    "int passo_ate(int tx, int ty) {\n"
    "    if (tx > my_x()) { return EAST; }\n"
    "    if (tx < my_x()) { return WEST; }\n"
    "    if (ty > my_y()) { return SOUTH; }\n"
    "    return NORTH;\n"
    "}\n"
    "\n"
    "int modulo(int n) {\n"
    "    if (n < 0) { return -n; }\n"
    "    return n;\n"
    "}\n"
    "\n"
    "// Procura no mapa uma célula com 'what'.\n"
    "// Se achar, escreve onde ela está em *px e *py\n"
    "// e devolve 1. Se não, devolve 0.\n"
    "int acha(int what, int *px, int *py) {\n"
    "    for (int y = 0; y < map_height(); y++) {\n"
    "        for (int x = 0; x < map_width(); x++) {\n"
    "            if (look(x, y) == what) {\n"
    "                // TODO: entregue x e y\n"
    "                // a quem chamou.\n"
    "                return 1;\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int x = 0;\n"
    "    int y = 0;\n"
    "    if (my_cargo() == cargo_max() ||\n"
    "        !acha(CRUMBS, &x, &y)) {\n"
    "        x = nest_x();\n"
    "        y = nest_y();\n"
    "    }\n"
    "    int d = passo_ate(x, y);\n"
    "    if (modulo(x - my_x())\n"
    "        + modulo(y - my_y()) > 1) {\n"
    "        move(d);\n"
    "    } else if (look(x, y) == CRUMBS) {\n"
    "        gather(d);\n"
    "    } else {\n"
    "        drop(d);\n"
    "    }\n"
    "}\n";

static const char *const passo_bot_en =
    "// The game calls this function once per turn,\n"
    "// for each rat.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // One action per turn: here, one step.\n"
    "    // Which side is the mark on?\n"
    "    move(WEST);\n"
    "}\n";

static const char *const curva_bot_en =
    "// (0,0) is the top-left corner. x grows to the\n"
    "// right and y grows downward. look(x,y) checks a tile.\n"
    "// move takes one step. One action per turn.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (look(my_x() + 1, my_y()) == FLOOR) {\n"
    "        move(EAST);\n"
    "    }\n"
    "    // TODO: and otherwise? The corridor turns south.\n"
    "}\n";

static const char *const entrega_bot_en =
    "// gather picks up 1 byte from adjacent crumbs.\n"
    "// drop delivers everything to an adjacent nest.\n"
    "// A rat's cheeks carry cargo_max() bytes.\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        if (look(my_x() + 1, my_y()) == CRUMBS) {\n"
    "            gather(EAST);\n"
    "        } else {\n"
    "            move(EAST);\n"
    "        }\n"
    "    } else {\n"
    "        // TODO: cheeks are full.\n"
    "        // The nest is to the west. Beside it,\n"
    "        // drop(WEST); farther away, walk west.\n"
    "    }\n"
    "}\n";

static const char *const dentes_bot_en =
    "// How x and y change in each direction.\n"
    "// These helpers are ready: in the next act\n"
    "// you will write your own.\n"
    "// NORTH is 0, EAST is 1, SOUTH is 2, WEST is 3.\n"
    "\n"
    "int dx(int d) {\n"
    "    if (d == EAST) { return 1; }\n"
    "    if (d == WEST) { return -1; }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "int dy(int d) {\n"
    "    if (d == SOUTH) { return 1; }\n"
    "    if (d == NORTH) { return -1; }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: this rat only looks east.\n"
    "    // Repeat for all four directions:\n"
    "    // for (int d = 0; d < 4; d++)\n"
    "    int d = EAST;\n"
    "    if (unit_at(my_x() + dx(d),\n"
    "                my_y() + dy(d)) == ENEMY) {\n"
    "        attack(d);\n"
    "        return;\n"
    "    }\n"
    "}\n";

static const char *const caminho_bot_en =
    "// Direction of the next step from here\n"
    "// toward (tx, ty).\n"
    "int step_to(int tx, int ty) {\n"
    "    if (tx > my_x()) { return EAST; }\n"
    "\n"
    "    // TODO: the other three directions are missing.\n"
    "    // West is smaller x. On the map, y grows\n"
    "    // downward, toward south.\n"
    "    return NORTH;\n"
    "}\n"
    "\n"
    "int abs_val(int n) {\n"
    "    if (n < 0) { return -n; }\n"
    "    return n;\n"
    "}\n"
    "\n"
    "// Adds the distance in x and in y.\n"
    "// 1 means right next to the target.\n"
    "int distance(int tx, int ty) {\n"
    "    return abs_val(tx - my_x())\n"
    "         + abs_val(ty - my_y());\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        // The crumbs are at (6, 5).\n"
    "        int d = step_to(6, 5);\n"
    "        if (distance(6, 5) == 1) {\n"
    "            gather(d);\n"
    "        } else {\n"
    "            move(d);\n"
    "        }\n"
    "    } else {\n"
    "        int d = step_to(nest_x(), nest_y());\n"
    "        if (distance(nest_x(), nest_y()) == 1) {\n"
    "            drop(d);\n"
    "        } else {\n"
    "            move(d);\n"
    "        }\n"
    "    }\n"
    "}\n";

static const char *const rota_bot_en =
    "// Local variables vanish at the end of the turn.\n"
    "// Anything the rat must remember goes into\n"
    "// remember(i, value) and returns via recall(i).\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    // TODO: the route ends mid-maze.\n"
    "    // There are 11 steps in total.\n"
    "    int route[4] = {EAST, EAST, SOUTH, SOUTH};\n"
    "\n"
    "    // recall(0) starts at 0.\n"
    "    int i = recall(0);\n"
    "    move(route[i]);\n"
    "    remember(0, i + 1);\n"
    "}\n";

static const char *const radar_bot_en =
    "int step_to(int tx, int ty) {\n"
    "    if (tx > my_x()) { return EAST; }\n"
    "    if (tx < my_x()) { return WEST; }\n"
    "    if (ty > my_y()) { return SOUTH; }\n"
    "    return NORTH;\n"
    "}\n"
    "\n"
    "int abs_val(int n) {\n"
    "    if (n < 0) { return -n; }\n"
    "    return n;\n"
    "}\n"
    "\n"
    "// Searches the map for a tile with 'what'.\n"
    "// If found, writes its coordinates to *px and *py\n"
    "// and returns 1. Otherwise returns 0.\n"
    "int find_tile(int what, int *px, int *py) {\n"
    "    for (int y = 0; y < map_height(); y++) {\n"
    "        for (int x = 0; x < map_width(); x++) {\n"
    "            if (look(x, y) == what) {\n"
    "                // TODO: write x and y back\n"
    "                // to the caller.\n"
    "                return 1;\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int x = 0;\n"
    "    int y = 0;\n"
    "    if (my_cargo() == cargo_max() ||\n"
    "        !find_tile(CRUMBS, &x, &y)) {\n"
    "        x = nest_x();\n"
    "        y = nest_y();\n"
    "    }\n"
    "    int d = step_to(x, y);\n"
    "    if (abs_val(x - my_x())\n"
    "        + abs_val(y - my_y()) > 1) {\n"
    "        move(d);\n"
    "    } else if (look(x, y) == CRUMBS) {\n"
    "        gather(d);\n"
    "    } else {\n"
    "        drop(d);\n"
    "    }\n"
    "}\n";

/* --- the table ------------------------------------------------------------------------ */

static const ArenaScenario colonia = {.id = "colonia"};

static const ArenaField fields[] = {
    {{"O primeiro passo", "The first step"},
     {"Leve o rato até a marca ><. O programa manda ele andar, mas para o lado errado.",
      "Take the rat to the mark ><. The program makes it walk, but the wrong way."},
     {"As direções são NORTH, EAST, SOUTH e WEST: norte em cima, leste à direita. Troque WEST por EAST.",
      "The directions are NORTH, EAST, SOUTH and WEST: north is up, east is right. Change WEST to EAST."},
     &passo, &passo_bot, true, &passo_bot_en},
    {{"A curva", "The bend"},
     {"O corredor vira. Se a célula à direita é chão, siga; senão, desça. Leve o rato até ><.",
      "The corridor bends. If the cell to the right is floor, go on; if not, go down. Take the rat to ><."},
     {"Depois da chave que fecha o if: else { move(SOUTH); }", "After the brace that closes the if: else { move(SOUTH); }"},
     &curva, &curva_bot, true, &curva_bot_en},
    {{"Bochecha cheia", "Full cheeks"},
     {"Guarde 6 bytes no ninho. O rato já sabe encher a bochecha. Ensine a volta e a entrega.",
      "Store 6 bytes in the nest. The rat already fills its cheeks. Teach it the way back and the delivery."},
     {"É o espelho da ida: if (look(my_x() - 1, my_y()) == NEST) { drop(WEST); } else { move(WEST); }",
      "It mirrors the way there: if (look(my_x() - 1, my_y()) == NEST) { drop(WEST); } else { move(WEST); }"},
     &entrega, &entrega_bot, true, &entrega_bot_en},
    {{"Dentes para todo lado", "Teeth on every side"},
     {"Derrube 3 insetos. Eles chegam por lados diferentes, e cada mordida sua tira 1 de vida.",
      "Beat 3 bugs. They come from different sides, and each bite of yours takes 1 health."},
     {"Troque int d = EAST; por for (int d = 0; d < 4; d++). Deixe o if logo abaixo. O return após attack(d) evita duas ações.",
      "Replace int d = EAST; with for (int d = 0; d < 4; d++). Keep the if right below it. The return after attack(d) prevents two actions."},
     &dentes, &dentes_bot, true, &dentes_bot_en},
    {{"A função que anda", "The walking function"},
     {"Guarde 6 bytes. Complete passo_ate: uma função só serve para ir às migalhas e para voltar ao ninho.",
      "Store 6 bytes. Finish step_to: one function takes the rat to the crumbs and back to the nest."},
     {"if (tx < my_x()) { return WEST; } if (ty > my_y()) { return SOUTH; } e o que sobra é NORTH.",
      "if (tx < my_x()) { return WEST; } if (ty > my_y()) { return SOUTH; } and what is left is NORTH."},
     &caminho, &caminho_bot, true, &caminho_bot_en},
    {{"A rota no vetor", "The route in an array"},
     {"Saia do labirinto seguindo um plano: cada turno lê a próxima direção do vetor. Faltam passos.",
      "Leave the maze by following a plan: each turn reads the next direction of the array. Steps are missing."},
     {"int rota[11] = {EAST, EAST, SOUTH, SOUTH, WEST, WEST, SOUTH, SOUTH, EAST, EAST, EAST};",
      "int route[11] = {EAST, EAST, SOUTH, SOUTH, WEST, WEST, SOUTH, SOUTH, EAST, EAST, EAST};"},
     &rota, &rota_bot, true, &rota_bot_en},
    {{"O radar", "The radar"},
     {"Guarde 9 bytes de 3 depósitos. A função acha encontra as migalhas, mas não conta onde.",
      "Store 9 bytes from 3 deposits. The function find_tile finds the crumbs, but does not tell where."},
     {"px guarda um endereço; *px é a variável de quem chamou: *px = x; *py = y;",
      "px holds an address; *px is the caller's variable: *px = x; *py = y;"},
     &radar, &radar_bot, true, &radar_bot_en},
    {{"Setor 7", "Sector 7"},
     {"A prova final: 3 ratos, paredes, insetos e névoa. Guarde 15 bytes em 160 turnos.",
      "The final exam: 3 rats, walls, bugs and fog. Store 15 bytes in 160 turns."},
     {"O TODO rende 12. Os outros depósitos ficam atrás de paredes: o rato precisa lembrar de um desvio.",
      "The TODO yields 12. The other deposits are behind walls: the rat has to remember a detour."},
     &scenario_migalhas, &arena_starter_bot, false, &arena_starter_bot_en},
};
#define OWN_FIELDS ((int)(sizeof fields / sizeof fields[0]))

/* not on the trail: the maps come from battles.h, the files from rivals.h
 * and run_code.h */
static const ArenaScenario run_scenario = {.id = "run"};
static const ArenaField run = {{"Run de colônias", "Colony run"}, {"", ""}, {"", ""}, &run_scenario, NULL, false, NULL};
static const ArenaField battle = {{"Batalha de colônias", "Colony battle"}, {"", ""}, {"", ""}, &colonia, NULL, false, NULL};

int field_battle(void)
{
    return OWN_FIELDS + FIELD_LESSONS;
}

int field_run(void)
{
    return field_battle() + 1;
}

int field_total(void)
{
    return field_run() + 1;
}

int field_count(void)
{
    return field_battle();
}

const ArenaField *field_at(int i)
{
    if (i < OWN_FIELDS) {
        return &fields[i];
    }
    return i < field_battle() ? &field_lessons[i - OWN_FIELDS] : i == field_battle() ? &battle : &run;
}

int field_find(const char *id)
{
    for (int i = 0; i < field_total(); i++) {
        if (strcmp(field_at(i)->scenario->id, id) == 0) {
            return i;
        }
    }
    return -1;
}

void field_starter_project(int field, Worktree *wt)
{
    if (field == field_battle()) {
        battle_starter_project(wt);
        return;
    }
    if (field == field_run()) {
        run_starter_project(wt);
        return;
    }
    const ArenaField *f = field_at(field);
    const char *src = (i18n_lang() == LANG_EN && f->starter_en != NULL) ? *f->starter_en : *f->starter;
    wt_write(wt, "bot.c", src);
}

void field_file_name(int field, char *out, size_t size)
{
    if (field_at(field)->lesson || field >= field_battle()) {
        snprintf(out, size, "arena-%s.wt", field_at(field)->scenario->id);
    } else {
        snprintf(out, size, "arena.wt");
    }
}

void field_history_name(int field, char *out, size_t size)
{
    char name[64];
    field_file_name(field, name, sizeof name);
    snprintf(out, size, "%.*s.hist", (int)strlen(name) - 3, name);
}
