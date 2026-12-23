/* Exercises about works, trades and what the whole colony orders. */
#include "arena/drill_parts.h"

/* --- works ------------------------------------------------------------------------- */

static void eastern_work(DrillWorld *w)
{
    static const Kind kinds[] = {BUILD_FARM, BUILD_TOWER, BUILD_FENCE, BUILD_STORE};
    const Unit *u = drill_rat(w, UNIT_WORKER);
    if (w->number % 5 != 4) {
        const Side side = w->number % 2 == 0 ? side_other(w->side) : w->side;
        drill_work(w, side, kinds[drill_random(w, 4)], u->x + 1, u->y);
    }
}

static void unfinished_farm(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    Building *b = drill_work(w, w->side, BUILD_FARM, u->x + 1, u->y);
    b->work = w->number % 2 == 0 ? drill_between(w, 1, 9) : 0;
}

static void farms_to_count(DrillWorld *w)
{
    drill_rich(w);
    for (int i = 0; i < w->number % 4; i++) {
        Building *b = drill_work(w, w->side, BUILD_FARM, 3 + 2 * i, 1);
        b->work = w->number == 6 && i == 1 ? 5 : 0; /* one still going up */
    }
    drill_rat(w, UNIT_WORKER);
}

static void damaged_work(DrillWorld *w)
{
    drill_rich(w);
    const Unit *u = drill_rat(w, UNIT_WORKER);
    Building *b = drill_work(w, w->side, BUILD_TOWER, u->x + 1, u->y);
    b->hp = w->number % 2 == 0 ? drill_between(w, 1, 15) : b->hp;
}

static void work_to_brace(DrillWorld *w)
{
    drill_rich(w);
    const Unit *u = drill_rat(w, UNIT_ENGINEER);
    Building *b = drill_work(w, w->side, BUILD_TOWER, u->x + 1, u->y);
    b->hp = w->number % 3 == 0 ? drill_between(w, 1, 15) : w->number % 3 == 1 ? b->hp : b->hp + 2;
}

static void fence_or_not(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, w->number % 2 == 0 ? BUILD_FENCE : BUILD_FARM, u->x + 1, u->y);
}

static void wall_or_floor(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_MINER);
    if (w->number % 2 == 0) {
        w->arena.tile[u->y][u->x + 1] = TILE_WALL;
    }
}

/* A line of pipes from the nest, sometimes with a piece missing. */
static void pipes(DrillWorld *w)
{
    const Colony *c = drill_home(w);
    const int length = drill_between(w, 2, 4);
    for (int i = 1; i <= length; i++) {
        if (w->number % 2 == 0 || i != length - 1) {
            drill_work(w, w->side, BUILD_PIPE, c->nest_x + i, c->nest_y);
        }
    }
    drill_unit(w, w->side, UNIT_WORKER, c->nest_x + length + 1, c->nest_y)->cargo = 2;
}

/* --- orders --------------------------------------------------------------------------------- */

static void room_for_more(DrillWorld *w)
{
    drill_rich(w);
    drill_rat(w, UNIT_WORKER);
    const Arena *a = &w->arena;
    const int most = arena_population_max(a, w->side) - (w->number % 2);
    static const int8_t at[][2] = {{4, 1}, {6, 1}, {8, 1}, {4, 7}, {6, 7}, {8, 7}, {1, 1}, {1, 7}, {3, 1}, {3, 7}, {5, 1}, {5, 7}};
    for (int i = 0; arena_population(a, w->side) < most && i < 12; i++) {
        drill_unit(w, w->side, UNIT_SCOUT, at[i][0], at[i][1]);
    }
}

static void school(DrillWorld *w)
{
    Colony *c = drill_home(w);
    const int price = arena_train_price(UNIT_ENGINEER);
    c->stored = w->number % 2 == 0 ? price + drill_between(w, 0, 9) : drill_random(w, price);
    drill_rat_by_nest(w, UNIT_WORKER);
}

static void laboratory(DrillWorld *w)
{
    Colony *c = drill_home(w);
    drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, BUILD_LAB, 5, 1);
    const int price = arena_research_cost(&w->arena, w->side, TECH_CHEEKS);
    c->stored = w->number % 3 == 0 ? drill_random(w, price) : price + drill_random(w, 9);
    c->tech[TECH_CHEEKS] = w->number % 3 == 1;
}

static void maze(DrillWorld *w)
{
    Arena *a = &w->arena;
    const int x = drill_between(w, 4, 5);
    const int gap = w->number % 2 == 0 ? 1 : 7;
    for (int y = 1; y < a->h - 1; y++) {
        if (y != gap) {
            a->tile[y][x] = TILE_WALL;
        }
    }
    drill_unit(w, w->side, UNIT_WORKER, x + drill_between(w, 1, 3), drill_between(w, 2, 6));
    drill_home(w)->tech[TECH_MAP] = w->number % 5 != 4;
}

static void young_colony(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    w->arena.turn = w->number % 3 == 0 ? drill_between(w, 15, 40) : drill_random(w, 15);
    drill_home(w)->vocation = w->number % 3 == 1 ? VOCATION_RAIDERS : VOCATION_NONE;
}

/* --- the list ---------------------------------------------------------------------------------- */

static const Drill drills[] = {
    {.id = "building_at", .group = DRILL_WORKS, .words = "building_at", .make = eastern_work, .board = 2,
     .facts = "building_at(my_x() + 1, my_y())",
     .task = {"Que obra está em EAST do rato? Escreva o tipo dela, sem sinal, na posição 0 do mural (0 se não há obra) e, na "
              "posição 1, escreva 1 se ela é do rival ou 0 se não é.",
              "What work is to the EAST of the rat? Write its kind, without a sign, on place 0 of the board (0 if there is no "
              "work) and, on place 1, write 1 if it is the rival's or 0 if it is not."},
     .hint = {"building_at() responde um número negativo quando a obra é do rival.",
              "building_at() answers a negative number when the work is the rival's."},
     .answer = TURN("    int kind = building_at(my_x() + 1, my_y());\n    share(0, kind < 0 ? -kind : kind);\n    share(1, kind < 0);\n")},
    {.id = "work_left", .group = DRILL_WORKS, .words = "work_left build", .make = unfinished_farm,
     .facts = "work_left(my_x() + 1, my_y())",
     .task = {"Há uma FARM em EAST. Se ainda falta trabalho nela, continue a obra com build(). Pronta, ande para WEST.",
              "There is a FARM to the EAST. If it still needs work, go on with build(). Once finished, walk WEST."},
     .hint = {"work_left() é 0 quando a obra está pronta. build() numa obra pronta sobe o nível, e isso custa.",
              "work_left() is 0 when the work is finished. build() on a finished work raises its level, and that costs."},
     .answer = TURN("    if (work_left(my_x() + 1, my_y()) > 0) {\n        build(EAST, FARM);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "count", .group = DRILL_WORKS, .words = "count", .make = farms_to_count, .facts = "count(FARM)",
     .task = {"A colônia quer 2 fazendas prontas. Enquanto houver menos que isso, comece uma FARM em EAST. Depois, ande para WEST.",
              "The colony wants 2 finished farms. While there are fewer, start a FARM to the EAST. After that, walk WEST."},
     .hint = {"count(FARM) conta só as prontas.", "count(FARM) only counts finished ones."},
     .answer = TURN("    if (count(FARM) < 2) {\n        build(EAST, FARM);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "integrity", .group = DRILL_WORKS, .words = "integrity repair", .make = damaged_work,
     .facts = "integrity(my_x() + 1, my_y())",
     .task = {"A torre em EAST levou golpes? Se a integridade dela está abaixo de 100, repare. Senão, ande para WEST.",
              "Did the tower to the EAST take blows? If its integrity is below 100, repair it. Otherwise, walk WEST."},
     .hint = {"integrity(x, y) responde em porcentagem da vida cheia.", "integrity(x, y) answers in percent of full health."},
     .answer = TURN("    if (integrity(my_x() + 1, my_y()) < 100) {\n        repair(EAST);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "reinforce", .group = DRILL_WORKS, .words = "reinforce", .make = work_to_brace,
     .facts = "integrity(my_x() + 1, my_y())",
     .task = {"O engenheiro cuida da torre em EAST: abaixo de 100 de integridade, repare; em 100 exatos, reforce com reinforce(); "
              "acima de 100 ela já está reforçada, então ande para WEST.",
              "The engineer looks after the tower to the EAST: below 100 integrity, repair it; at exactly 100, brace it with "
              "reinforce(); above 100 it is already braced, so walk WEST."},
     .hint = {"Guarde integrity() numa variável e trate os três casos.", "Keep integrity() in a variable and handle the three cases."},
     .answer = TURN("    int whole = integrity(my_x() + 1, my_y());\n    if (whole < 100) {\n        repair(EAST);\n"
                    "    } else if (whole == 100) {\n        reinforce(EAST);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "salvage", .group = DRILL_WORKS, .words = "salvage", .make = fence_or_not, .facts = "building_at(my_x() + 1, my_y())",
     .task = {"Se a obra em EAST é uma cerca (FENCE), desmonte-a para recuperar material. Qualquer outra fica: ande para WEST.",
              "If the work to the EAST is a FENCE, take it apart to get material back. Any other stays: walk WEST."},
     .hint = {"Descubra o tipo com building_at() antes de chamar salvage().", "Find its kind with building_at() before calling salvage()."},
     .answer = TURN("    if (building_at(my_x() + 1, my_y()) == FENCE) {\n        salvage(EAST);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "dig", .group = DRILL_WORKS, .words = "dig", .make = wall_or_floor, .facts = "look(my_x() + 1, my_y())",
     .task = {"O minerador quer ir para EAST. Se há parede ali, cave. Se não há, ande.",
              "The miner wants to go EAST. If there is a wall there, dig it. If there is none, walk."},
     .hint = {"look() diz se a célula é WALL.", "look() says whether the cell is WALL."},
     .answer = TURN("    if (look(my_x() + 1, my_y()) == WALL) {\n        dig(EAST);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "piped", .group = DRILL_WORKS, .words = "piped", .make = pipes, .facts = "piped(my_x() - 1, my_y())",
     .task = {"Há um cano em WEST do rato carregado. Se ele chega ao ninho, entregue nele. Se a linha está cortada, ande para EAST.",
              "There is a pipe to the WEST of the loaded rat. If it reaches the nest, deliver into it. If the line is cut, walk EAST."},
     .hint = {"piped(x, y) segue os canos até o ninho ou um armazém.", "piped(x, y) follows the pipes to the nest or a store."},
     .answer = TURN("    if (piped(my_x() - 1, my_y())) {\n        drop(WEST);\n    } else {\n        move(EAST);\n    }\n")},

    {.id = "recruit", .group = DRILL_COLONY, .words = "on_colony_turn recruit population population_max", .make = room_for_more,
     .task = {"on_colony_turn roda uma vez por turno, para a colônia inteira. Nela, recrute um WORKER se ainda há lugar: menos ratos "
              "do que a colônia sustenta.",
              "on_colony_turn runs once a turn, for the whole colony. In it, recruit a WORKER if there is still room: fewer rats "
              "than the colony can feed."},
     .hint = {"Compare population() com population_max().", "Compare population() with population_max()."},
     .answer = COLONY("    if (population() < population_max()) {\n        recruit(WORKER);\n    }\n")},
    {.id = "train", .group = DRILL_COLONY, .words = "train train_price", .make = school, .facts = "train_price(ENGINEER)|stored()",
     .task = {"O operário está ao lado do ninho, que fica em WEST. Se os bytes pagam o ofício, ele vira ENGINEER. Se não pagam, anda "
              "para EAST.",
              "The worker is beside the nest, which is to the WEST. If the bytes pay for the trade, it becomes an ENGINEER. If they "
              "do not, it walks EAST."},
     .hint = {"train(WEST, ENGINEER) ensina o ofício; train_price(ENGINEER) diz o preço.",
              "train(WEST, ENGINEER) teaches the trade; train_price(ENGINEER) tells the price."},
     .answer = TURN("    if (stored() >= train_price(ENGINEER)) {\n        train(WEST, ENGINEER);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "research", .group = DRILL_COLONY, .words = "research knows research_price", .make = laboratory,
     .facts = "knows(BIG_CHEEKS)|research_price(BIG_CHEEKS)|stored()",
     .task = {"O laboratório está pronto. Em on_colony_turn, pesquise BIG_CHEEKS se a colônia ainda não sabe e tem bytes para pagar.",
              "The lab is ready. In on_colony_turn, research BIG_CHEEKS if the colony does not know it yet and has the bytes to pay."},
     .hint = {"knows(tech) evita pagar de novo, e research_price(tech) diz quanto custa agora.",
              "knows(tech) avoids asking again, and research_price(tech) says what it costs now."},
     .answer = COLONY("    if (!knows(BIG_CHEEKS) && stored() >= research_price(BIG_CHEEKS)) {\n        research(BIG_CHEEKS);\n    }\n")},
    {.id = "route", .group = DRILL_COLONY, .words = "route", .make = maze, .facts = "knows(CARTOGRAPHY)|route(nest_x(), nest_y())",
     .task = {"Há um muro entre o rato e o ninho. Com CARTOGRAPHY, route() conhece o desvio: ande para onde ela mandar. Se ela "
              "responder -1, fique parado.",
              "There is a wall between the rat and the nest. With CARTOGRAPHY, route() knows the way around: walk where it says. "
              "If it answers -1, stay put."},
     .hint = {"route(nest_x(), nest_y()) já é uma direção, pronta para move().",
              "route(nest_x(), nest_y()) is already a direction, ready for move()."},
     .answer = TURN("    int dir = route(nest_x(), nest_y());\n    if (dir >= 0) {\n        move(dir);\n    } else {\n        stay();\n    }\n")},
    {.id = "adopt", .group = DRILL_COLONY, .words = "adopt vocation", .make = young_colony, .facts = "turn()",
     .task = {"A vocação se escolhe uma vez só, até o turno 15. Em on_colony_turn, adote MASONS se ainda dá tempo e a colônia não tem "
              "vocação.",
              "A vocation is chosen only once, until turn 15. In on_colony_turn, adopt MASONS if there is still time and the colony has "
              "no vocation."},
     .hint = {"vocation() é 0 antes da escolha. O turno 15 ainda vale.", "vocation() is 0 before the choice. Turn 15 still counts."},
     .answer = COLONY("    if (vocation() == 0 && turn() <= 15) {\n        adopt(MASONS);\n    }\n")},
};

DrillSet drill_set_works(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
