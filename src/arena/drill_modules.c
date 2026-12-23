/* Exercises about the functions a module brings to a run: each is called
 * for every rat before on_turn_started, and a rat that acts there stops. */
#include "arena/drill_parts.h"

static void take(DrillWorld *w, Module m)
{
    w->arena.run = true;
    drill_home(w)->run.modules = MODULE_BIT(m);
}

static void corner_of_rats(DrillWorld *w)
{
    take(w, MOD_SPELLS);
    const int x = drill_between(w, 4, 7);
    const int y = drill_between(w, 2, 5);
    drill_unit(w, w->side, UNIT_WORKER, x, y);
    drill_unit(w, w->side, UNIT_WORKER, x + 1, y);
    drill_unit(w, w->side, UNIT_WORKER, x, y + (w->number % 3 == 0 ? 2 : 1));
    drill_home(w)->charge = w->number % 3 == 1 ? drill_random(w, 3) : drill_between(w, 3, 9);
}

static void monument_or_not(DrillWorld *w)
{
    take(w, MOD_MONUMENT);
    drill_rich(w);
    if (w->number % 3 == 0) {
        drill_home(w)->goods[MAT_STONE - 1] = drill_random(w, 14);
    } else if (w->number % 3 == 1) {
        drill_work(w, w->side, BUILD_MONUMENT, 4, 1);
    }
    drill_rat(w, UNIT_WORKER);
}

static void threatened(DrillWorld *w)
{
    take(w, MOD_WALLS);
    drill_rich(w);
    const Unit *u = drill_rat(w, UNIT_WORKER);
    const int x = u->x;
    const int y = u->y;
    if (w->number % 2 == 0) {
        drill_bug(w, BUG_ANT, x + 1, y + 1);
    }
}

static void fighters(DrillWorld *w)
{
    take(w, MOD_BARRACKS);
    static const Kind kinds[] = {UNIT_SOLDIER, UNIT_WORKER, UNIT_SOLDIER};
    const Unit *u = drill_rat(w, kinds[w->number % 3]);
    const int x = u->x;
    const int y = u->y;
    if (w->number % 4 != 2) {
        drill_bug(w, BUG_ANT, x, y - 1);
    }
}

static void bag_in_store(DrillWorld *w)
{
    take(w, MOD_WORKSHOP);
    Unit *u = drill_rat_by_nest(w, UNIT_WORKER);
    u->item = w->number % 3 == 0 ? ITEM_LAMP : ITEM_NONE;
    drill_home(w)->items[ITEM_BAG][1] = w->number % 3 != 1;
}

static void beside_an_inn(DrillWorld *w)
{
    take(w, MOD_INNS);
    Unit *u = drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, BUILD_INN, u->x + 1, u->y);
    u->breath = w->number % 2 == 0 ? drill_random(w, 12) : drill_between(w, 12, 40);
}

static void something_to_learn(DrillWorld *w)
{
    take(w, MOD_LIBRARY);
    drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, BUILD_LAB, 5, 1);
    Colony *c = drill_home(w);
    const int price = arena_research_cost(&w->arena, w->side, TECH_TEETH);
    c->stored = w->number % 3 == 0 ? drill_random(w, price) : price + drill_random(w, 5);
    c->tech[TECH_TEETH] = w->number % 3 == 1;
}

static void first_engineer(DrillWorld *w)
{
    take(w, MOD_SCHOOL);
    drill_home(w)->stored = 20;
    drill_rat_by_nest(w, UNIT_WORKER);
    if (w->number % 2 == 0) {
        drill_unit(w, w->side, UNIT_ENGINEER, 7, 4);
    }
}

static void wall_in_the_way(DrillWorld *w)
{
    take(w, MOD_TUNNELS);
    const Unit *u = drill_rat(w, UNIT_WORKER);
    if (w->number % 2 == 0) {
        w->arena.tile[u->y][u->x + 1] = TILE_WALL;
    }
}

static void loaded_far_from_home(DrillWorld *w)
{
    take(w, MOD_ATLAS);
    drill_home(w)->tech[TECH_MAP] = true;
    for (int y = 1; y < 7; y++) {
        w->arena.tile[y][4] = TILE_WALL;
    }
    drill_unit(w, w->side, UNIT_WORKER, drill_between(w, 5, 7), drill_between(w, 2, 6))->cargo = w->number % 2 == 0 ? 3 : 0;
}

#define WALK_WEST TURN("    move(WEST);\n")
#define WALK_EAST TURN("    move(EAST);\n")

static const Drill drills[] = {
    {.id = "on_spells", .group = DRILL_MODULES, .words = "on_spells", .make = corner_of_rats,
     .facts = "formed(SHIELD)|charge()|spell_price(SHIELD)",
     .task = {"Módulo Feitiços: em on_spells, lance SHIELD se os ratos estão no desenho dele e a carga paga.",
              "Spells module: in on_spells, cast SHIELD if the rats stand in its pattern and the charge pays for it."},
     .hint = {"formed(SHIELD), charge() e spell_price(SHIELD) dizem se dá.", "formed(SHIELD), charge() and spell_price(SHIELD) say whether it can be done."},
     .given = TURN("    stay();\n"),
     .answer = "void on_spells(void)\n{\n    if (formed(SHIELD) && charge() >= spell_price(SHIELD)) {\n        cast(SHIELD);\n    }\n}\n"},
    {.id = "on_monument", .group = DRILL_MODULES, .words = "on_monument", .make = monument_or_not,
     .facts = "count(MONUMENT)|affordable(MONUMENT)",
     .task = {"Módulo Monumento: em on_monument, comece um MONUMENT em EAST se a colônia não tem nenhum e pode pagar por todos os materiais. O rato "
              "que não age segue para on_turn_started.",
              "Monument module: in on_monument, start a MONUMENT to the EAST if the colony has none and can pay for every material. A rat that does "
              "not act goes on to on_turn_started."},
     .hint = {"Só pode haver um: confira count(MONUMENT) antes.", "There can be only one: check count(MONUMENT) first."},
     .given = WALK_WEST,
     .answer = "void on_monument(void)\n{\n    if (count(MONUMENT) == 0 && affordable(MONUMENT)) {\n        build(EAST, MONUMENT);\n    }\n}\n"},
    {.id = "on_walls", .group = DRILL_MODULES, .words = "on_walls", .make = threatened, .facts = "enemy_x()",
     .task = {"Módulo Torres: em on_walls, com um inimigo à vista, levante uma cerca (FENCE) em EAST.",
              "Towers module: in on_walls, with an enemy in sight, put up a FENCE to the EAST."},
     .hint = {"enemy_x() é -1 sem inimigo à vista.", "enemy_x() is -1 with no enemy in sight."},
     .given = WALK_WEST,
     .answer = "void on_walls(void)\n{\n    if (enemy_x() >= 0) {\n        build(EAST, FENCE);\n    }\n}\n"},
    {.id = "on_barracks", .group = DRILL_MODULES, .words = "on_barracks", .make = fighters, .facts = "my_kind()|aim()",
     .task = {"Módulo Quartel: em on_barracks, um SOLDIER que tem alvo ataca. Os outros, e o soldado sem alvo, seguem para on_turn_started.",
              "Barracks module: in on_barracks, a SOLDIER with a target attacks. The others, and a soldier without one, go on to on_turn_started."},
     .hint = {"aim() dá a direção do alvo, ou -1.", "aim() gives the target's direction, or -1."},
     .given = WALK_WEST,
     .answer = "void on_barracks(void)\n{\n    if (my_kind() == SOLDIER && aim() >= 0) {\n        attack(aim());\n    }\n}\n"},
    {.id = "on_workshop", .group = DRILL_MODULES, .words = "on_workshop", .make = bag_in_store, .facts = "my_item()|items(BAG)",
     .task = {"Módulo Oficina: em on_workshop, o rato sem peça veste uma BAG do ninho, que fica em WEST, se há alguma.",
              "Workshop module: in on_workshop, a rat with no piece puts on a BAG from the nest, which is to the WEST, if there is one."},
     .hint = {"Confira my_item() e items(BAG) antes de equip().", "Check my_item() and items(BAG) before equip()."},
     .given = WALK_EAST,
     .answer = "void on_workshop(void)\n{\n    if (my_item() == 0 && items(BAG) > 0) {\n        equip(WEST, BAG);\n    }\n}\n"},
    {.id = "on_inns", .group = DRILL_MODULES, .words = "on_inns", .make = beside_an_inn, .facts = "breath()",
     .task = {"Módulo Estalagens: há uma INN em EAST, e descansar ao lado dela rende o triplo. Em on_inns, com menos de 12 de fôlego, fique parado.",
              "Inns module: there is an INN to the EAST, and resting beside it gives three times as much. In on_inns, with less than 12 breath, stay put."},
     .hint = {"stay() é uma ação: o rato que a pede não chega a on_turn_started.", "stay() is an action: a rat that asks for it does not get to on_turn_started."},
     .given = WALK_WEST,
     .answer = "void on_inns(void)\n{\n    if (breath() < 12) {\n        stay();\n    }\n}\n"},
    {.id = "on_library", .group = DRILL_MODULES, .words = "on_library", .make = something_to_learn,
     .facts = "knows(SHARP_TEETH)|research_price(SHARP_TEETH)|stored()",
     .task = {"Módulo Biblioteca: em on_library, pesquise SHARP_TEETH se a colônia ainda não sabe e tem bytes para pagar.",
              "Library module: in on_library, research SHARP_TEETH if the colony does not know it yet and has the bytes to pay."},
     .hint = {"Uma ordem da colônia não é a ação do rato: ele ainda anda em on_turn_started.",
              "An order of the colony is not the rat's action: it still walks in on_turn_started."},
     .given = WALK_WEST,
     .answer = "void on_library(void)\n{\n    if (!knows(SHARP_TEETH) && stored() >= research_price(SHARP_TEETH)) {\n        research(SHARP_TEETH);\n    }\n}\n"},
    {.id = "on_school", .group = DRILL_MODULES, .words = "on_school", .make = first_engineer, .facts = "count(ENGINEER)|my_kind()",
     .task = {"Módulo Ofícios: em on_school, o WORKER ao lado do ninho (em WEST) vira ENGINEER se a colônia ainda não tem nenhum.",
              "Trades module: in on_school, the WORKER beside the nest (to the WEST) becomes an ENGINEER if the colony has none yet."},
     .hint = {"count(ENGINEER) conta ratos também.", "count(ENGINEER) counts rats too."},
     .given = WALK_EAST,
     .answer = "void on_school(void)\n{\n    if (my_kind() == WORKER && count(ENGINEER) == 0) {\n        train(WEST, ENGINEER);\n    }\n}\n"},
    {.id = "on_tunnels", .group = DRILL_MODULES, .words = "on_tunnels", .make = wall_in_the_way, .facts = "look(my_x() + 1, my_y())",
     .task = {"Módulo Túneis: em on_tunnels, se há parede em EAST, cave. on_turn_started já anda para lá quando o caminho está livre.",
              "Tunnels module: in on_tunnels, if there is a wall to the EAST, dig. on_turn_started already walks there when the way is free."},
     .hint = {"look(my_x() + 1, my_y()) == WALL.", "look(my_x() + 1, my_y()) == WALL."},
     .given = WALK_EAST,
     .answer = "void on_tunnels(void)\n{\n    if (look(my_x() + 1, my_y()) == WALL) {\n        dig(EAST);\n    }\n}\n"},
    {.id = "on_atlas", .group = DRILL_MODULES, .words = "on_atlas", .make = loaded_far_from_home,
     .facts = "my_cargo()|route(nest_x(), nest_y())",
     .task = {"Módulo Atlas: em on_atlas, o rato com carga dá um passo no caminho do ninho, que route() conhece. Sem carga, ele segue para on_turn_started.",
              "Atlas module: in on_atlas, a rat with cargo takes a step on the way to the nest, which route() knows. With no cargo, it goes on to on_turn_started."},
     .hint = {"route(nest_x(), nest_y()) responde a direção.", "route(nest_x(), nest_y()) answers the direction."},
     .given = WALK_EAST,
     .answer = "void on_atlas(void)\n{\n    if (my_cargo() > 0) {\n        move(route(nest_x(), nest_y()));\n    }\n}\n"},
};

DrillSet drill_set_modules(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
