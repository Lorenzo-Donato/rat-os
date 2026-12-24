/* Exercises about the rounds that change the map: what the event did to
 * it, and what a program written before should ask again. The cold and the
 * swarm that is still to come are in drill_rounds.c. */
#include "arena/drill_parts.h"

static void round_of(DrillWorld *w, RoundKind now)
{
    Arena *a = &w->arena;
    a->round_every = 20;
    a->round = drill_between(w, 1, 3);
    a->turn = a->round * a->round_every + drill_between(w, 1, 18);
    a->now = now;
    a->next = ROUND_CALM;
}

/* A rat and the wall that may have come down, or up, at its EAST. */
static void wall_ahead(DrillWorld *w, bool wall)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    if (wall) {
        w->arena.tile[u->y][u->x + 1] = TILE_WALL;
    }
}

static void caved_in(DrillWorld *w)
{
    round_of(w, ROUND_CAVE_IN);
    wall_ahead(w, w->number % 2 == 0);
}

static void opened(DrillWorld *w)
{
    round_of(w, ROUND_OPENING);
    wall_ahead(w, w->number % 3 == 0);
    w->arena.units[w->arena.unit_count - 1].memory[0] = 1;
}

static void feast(DrillWorld *w)
{
    round_of(w, w->number % 4 == 3 ? ROUND_CALM : ROUND_FEAST);
    const Unit *u = drill_rat(w, UNIT_WORKER);
    if (w->number % 4 != 1) {
        drill_deposit(w, TILE_CRUMBS, u->x + (w->number % 2 == 0 ? 1 : -1), u->y, 4);
    }
}

static void drought(DrillWorld *w)
{
    round_of(w, w->number % 2 == 0 ? ROUND_DROUGHT : ROUND_CALM);
    drill_work(w, w->side, BUILD_FARM, 4, 1);
    const Unit *u = drill_rat(w, UNIT_WORKER);
    drill_deposit(w, TILE_CRUMBS, u->x + 1, u->y, 6);
}

/* What the rat noted when it could still think. */
static void blackout(DrillWorld *w)
{
    round_of(w, w->number % 3 == 0 ? ROUND_CALM : ROUND_BLACKOUT);
    Unit *u = drill_rat(w, UNIT_WORKER);
    u->memory[0] = drill_random(w, DIR_COUNT);
}

/* One deposit beside the rat, that nearest_x() does not tell. */
static void jamming(DrillWorld *w)
{
    round_of(w, ROUND_JAMMING);
    const Unit *u = drill_rat(w, UNIT_WORKER);
    if (w->number % 5 != 4) {
        const int d = drill_random(w, DIR_COUNT);
        drill_deposit(w, TILE_CRUMBS, u->x + dir_dx(d), u->y + dir_dy(d), 5);
    }
}

static void swarm(DrillWorld *w)
{
    round_of(w, w->number % 4 == 3 ? ROUND_CALM : ROUND_SWARM);
    const Unit *u = drill_rat(w, UNIT_SOLDIER);
    if (w->number % 4 != 1) {
        drill_bug(w, BUG_ANT, u->x + 1, u->y);
    }
}

static void sale(DrillWorld *w)
{
    static const Kind kinds[] = {BUILD_TOWER, BUILD_FARM, BUILD_INN};
    round_of(w, ROUND_SALE);
    w->arena.on_sale = kinds[w->number % 3];
    drill_rich(w);
    drill_rat(w, UNIT_WORKER);
}

static const Drill drills[] = {
    {.id = "ev_cave_in", .group = DRILL_ROUNDS, .words = "look move", .make = caved_in,
     .task = {"Desabamento (CAVE_IN): o caminho decorado ia para EAST, e agora pode haver parede ali. Se a casa a EAST é WALL, desvie por SOUTH. Senão, siga.",
              "A cave-in (CAVE_IN): the way you knew went EAST, and now there may be a wall there. If the cell to the EAST is WALL, go round by the SOUTH. Otherwise, go on."},
     .hint = {"look(my_x() + 1, my_y()) olha o mapa de agora, não o de antes.", "look(my_x() + 1, my_y()) looks at the map as it is now, not as it was."},
     .answer = TURN("    if (look(my_x() + 1, my_y()) == WALL) {\n        move(SOUTH);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "ev_opening", .group = DRILL_ROUNDS, .words = "look remember", .make = opened, .memory = 1,
     .task = {"Passagens (OPENING): o rato guardou 1 na memória 0, que quer dizer parede a EAST. Olhe de novo. Se ela abriu, guarde 0 e ande para EAST. Senão, ande para NORTH.",
              "Openings (OPENING): the rat kept 1 in memory 0, which means a wall to the EAST. Look again. If it opened, keep 0 and walk EAST. Otherwise, walk NORTH."},
     .hint = {"O que foi guardado envelhece: compare look() com WALL e corrija com remember(0, 0).",
              "What was kept grows old: compare look() with WALL and put it right with remember(0, 0)."},
     .answer = TURN("    if (look(my_x() + 1, my_y()) == WALL) {\n        move(NORTH);\n    } else {\n        remember(0, 0);\n        move(EAST);\n    }\n")},
    {.id = "ev_feast", .group = DRILL_ROUNDS, .words = "event nearest_x nearest_y", .make = feast, .board = 2,
     .facts = "event()|nearest_x(CRUMBS)|nearest_y(CRUMBS)",
     .task = {"Fartura (FEAST): caem migalhas novas. Se a rodada é de fartura e o rato vê migalhas, avise a colônia: a coluna na posição 0 do mural e a linha na 1. Senão, ande para SOUTH.",
              "A feast (FEAST): new crumbs fall. If the round is a feast and the rat sees crumbs, tell the colony: the column on place 0 of the board and the row on place 1. Otherwise, walk SOUTH."},
     .hint = {"nearest_x(CRUMBS) é -1 quando não há nenhuma à vista. Junte as duas condições com &&.",
              "nearest_x(CRUMBS) is -1 when there are none in sight. Join the two conditions with &&."},
     .answer = TURN("    int x = nearest_x(CRUMBS);\n    if (event() == FEAST && x >= 0) {\n        share(0, x);\n        share(1, nearest_y(CRUMBS));\n    } else {\n        move(SOUTH);\n    }\n")},
    {.id = "ev_drought", .group = DRILL_ROUNDS, .words = "event", .make = drought,
     .task = {"Seca (DROUGHT): as fazendas param de render, e só as migalhas trazem bytes. Na seca, colha a EAST. Fora dela, a fazenda cuida disso: ande para WEST.",
              "A drought (DROUGHT): the farms stop yielding, and only crumbs bring bytes. In a drought, gather to the EAST. Outside it, the farm sees to that: walk WEST."},
     .hint = {"Compare event() com DROUGHT.", "Compare event() with DROUGHT."},
     .answer = TURN("    if (event() == DROUGHT) {\n        gather(EAST);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "ev_blackout", .group = DRILL_ROUNDS, .words = "event recall", .make = blackout,
     .task = {"Apagão (BLACKOUT): sobram poucos passos para pensar. Nele, siga a direção que o rato deixou na memória 0. Nas outras rodadas dá para procurar: fique parado.",
              "A blackout (BLACKOUT): few steps are left to think with. In it, follow the direction the rat left in memory 0. In other rounds there is time to search: stay put."},
     .hint = {"recall(0) já é uma direção, e move() aceita um número: move(recall(0)).", "recall(0) is already a direction, and move() takes a number: move(recall(0))."},
     .facts = "event()|recall(0)",
     .answer = TURN("    if (event() == BLACKOUT) {\n        move(recall(0));\n    } else {\n        stay();\n    }\n")},
    {.id = "ev_jamming", .group = DRILL_ROUNDS, .words = "look gather", .make = jamming,
     .task = {"Interferência (JAMMING): nearest_x() só responde -1. Use os próprios olhos: olhe as quatro casas em volta e colha na que tem CRUMBS. Sem nenhuma, ande para EAST.",
              "Jamming (JAMMING): nearest_x() only answers -1. Use your own eyes: look at the four cells around and gather from the one with CRUMBS. With none, walk EAST."},
     .hint = {"Um teste para cada lado: look(my_x(), my_y() - 1) é NORTH, my_x() + 1 é EAST, my_y() + 1 é SOUTH.",
              "A test for each side: look(my_x(), my_y() - 1) is NORTH, my_x() + 1 is EAST, my_y() + 1 is SOUTH."},
     .facts = "nearest_x(CRUMBS)",
     .answer = TURN("    int x = my_x();\n    int y = my_y();\n    if (look(x, y - 1) == CRUMBS) {\n        gather(NORTH);\n    } else if (look(x + 1, y) == CRUMBS) {\n"
                    "        gather(EAST);\n    } else if (look(x, y + 1) == CRUMBS) {\n        gather(SOUTH);\n    } else if (look(x - 1, y) == CRUMBS) {\n"
                    "        gather(WEST);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "ev_swarm", .group = DRILL_ROUNDS, .words = "event unit_at", .make = swarm,
     .task = {"Praga (SWARM): há insetos soltos no mapa. Na praga, ataque o que estiver a EAST; sem ninguém ali, fique de guarda. Nas outras rodadas, ande para WEST.",
              "A swarm (SWARM): there are bugs loose on the map. In a swarm, attack whatever is to the EAST; with nobody there, stand guard. In other rounds, walk WEST."},
     .hint = {"São duas perguntas, uma dentro da outra: event() e depois unit_at(my_x() + 1, my_y()) == ENEMY.",
              "Two questions, one inside the other: event() and then unit_at(my_x() + 1, my_y()) == ENEMY."},
     .answer = TURN("    if (event() != SWARM) {\n        move(WEST);\n    } else if (unit_at(my_x() + 1, my_y()) == ENEMY) {\n        attack(EAST);\n    } else {\n        stay();\n    }\n")},
    {.id = "ev_sale", .group = DRILL_ROUNDS, .words = "price build", .make = sale,
     .task = {"Feira (SALE): uma obra sai pela metade, e o programa descobre qual pelo preço. A torre custa 10 bytes. Se agora ela está mais barata, construa uma a EAST. Senão, espere parado.",
              "A sale (SALE): one work goes at half price, and a program finds out which by the price. A tower costs 10 bytes. If it is cheaper now, build one to the EAST. Otherwise, wait in place."},
     .hint = {"price(TOWER) já vem com o desconto.", "price(TOWER) already has the discount."},
     .facts = "price(TOWER)|price(FARM)",
     .answer = TURN("    if (price(TOWER) < 10) {\n        build(EAST, TOWER);\n    } else {\n        stay();\n    }\n")},
};

DrillSet drill_set_events(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
