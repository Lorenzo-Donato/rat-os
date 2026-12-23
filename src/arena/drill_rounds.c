/* Exercises about what changes with time: rounds, spells, monuments. */
#include "arena/drill_parts.h"

/* --- rounds ------------------------------------------------------------------------- */

static void in_rounds(DrillWorld *w, RoundKind now, RoundKind next)
{
    Arena *a = &w->arena;
    a->round_every = 20;
    a->round = drill_between(w, 1, 3);
    a->turn = a->round * a->round_every + drill_between(w, 1, 18);
    a->now = now;
    a->next = next;
}

static void cold_or_not(DrillWorld *w)
{
    static const RoundKind kinds[] = {ROUND_COLD, ROUND_CALM, ROUND_FEAST, ROUND_COLD, ROUND_DROUGHT};
    in_rounds(w, kinds[w->number % 5], ROUND_CALM);
    const Unit *u = drill_rat(w, UNIT_WORKER);
    drill_deposit(w, TILE_CRUMBS, u->x + 1, u->y, 6);
}

static void radar(DrillWorld *w)
{
    static const RoundKind kinds[] = {ROUND_SWARM, ROUND_DROUGHT, ROUND_SWARM, ROUND_SALE, ROUND_SWARM};
    in_rounds(w, ROUND_CALM, kinds[w->number % 5]);
    drill_rat(w, UNIT_WORKER);
    if (w->number % 5 != 4) {
        drill_work(w, w->side, BUILD_RADAR, 5, 1);
    }
}

static void end_of_round(DrillWorld *w)
{
    in_rounds(w, ROUND_CALM, ROUND_COLD);
    w->arena.turn = 20 * w->arena.round + (w->number % 2 == 0 ? drill_between(w, 15, 19) : drill_between(w, 1, 14));
    drill_rat(w, UNIT_WORKER);
}

/* --- spells ------------------------------------------------------------------------------ */

static void flow_pattern(DrillWorld *w)
{
    const int x = drill_between(w, 4, 6);
    const int y = drill_between(w, 2, 6);
    for (int i = 0; i < 3; i++) { /* the last one out of line, sometimes */
        drill_unit(w, w->side, UNIT_WORKER, x + i, i == 2 && w->number % 3 == 0 ? y + 1 : y);
    }
    Colony *c = drill_home(w);
    c->casts[SPELL_FLOW] = drill_random(w, 3);
    const int price = spell_price(&w->arena, w->side, SPELL_FLOW);
    c->charge = w->number % 3 == 1 ? drill_random(w, price) : price + drill_random(w, 5);
}

static void own_spell(DrillWorld *w)
{
    static const Spell spells[] = {SPELL_RUSH, SPELL_NONE, SPELL_RUSH, SPELL_FLOW, SPELL_SHIELD};
    Colony *c = drill_home(w);
    c->spell = spells[w->number % 5];
    c->spell_left = c->spell != SPELL_NONE ? drill_between(w, 2, 8) : 0;
    const Unit *u = drill_rat(w, UNIT_WORKER);
    drill_deposit(w, TILE_CRUMBS, u->x + 1, u->y, 6);
}

static void their_spell(DrillWorld *w)
{
    static const Spell spells[] = {SPELL_SHIELD, SPELL_NONE, SPELL_FLOW};
    Colony *c = &w->arena.colony[side_other(w->side)];
    c->spell = spells[w->number % 3];
    c->spell_left = c->spell != SPELL_NONE ? drill_between(w, 2, 8) : 0;
    const Unit *u = drill_rat(w, UNIT_SOLDIER);
    drill_unit(w, side_other(w->side), UNIT_WORKER, u->x + 1, u->y);
}

/* --- monuments ----------------------------------------------------------------------------- */

static void raise_monument(DrillWorld *w, Side side, int x, int y)
{
    drill_work(w, side, BUILD_MONUMENT, x, y);
    w->arena.colony[side].monument = w->arena.turn - drill_between(w, 0, 25);
}

static void two_monuments(DrillWorld *w)
{
    w->arena.turn = drill_between(w, 40, 90);
    drill_rat(w, UNIT_WORKER);
    if (w->number % 4 != 0) {
        raise_monument(w, w->side, 4, 1);
    }
    if (w->number % 4 != 1) {
        raise_monument(w, side_other(w->side), 9, 7);
    }
    if (w->number % 8 == 5) { /* neither */
        w->arena.building_count = 0;
        w->arena.tile[1][4] = w->arena.tile[7][9] = TILE_FLOOR;
        w->arena.colony[0].monument = w->arena.colony[1].monument = 0;
    }
}

static void their_monument(DrillWorld *w)
{
    w->arena.turn = drill_between(w, 40, 90);
    drill_rat(w, UNIT_WORKER);
    if (w->number % 3 != 0) {
        raise_monument(w, side_other(w->side), drill_between(w, 5, 9), w->number % 2 == 0 ? 7 : 1);
    }
}

/* --- the list ---------------------------------------------------------------------------------- */

static const Drill drills[] = {
    {.id = "event", .group = DRILL_ROUNDS, .words = "event", .make = cold_or_not,
     .task = {"No frio (COLD), poupe o rato: fique parado. Em qualquer outra rodada, colha as migalhas em EAST.",
              "In the COLD, spare the rat: stay put. In any other round, gather the crumbs to the EAST."},
     .hint = {"event() diz o evento da rodada atual.", "event() says the current round's event."},
     .answer = TURN("    if (event() == COLD) {\n        stay();\n    } else {\n        gather(EAST);\n    }\n")},
    {.id = "next_event", .group = DRILL_ROUNDS, .words = "next_event", .make = radar,
     .task = {"Um radar pronto conta o que vem na próxima rodada. Se vem um enxame (SWARM), volte para WEST. Senão, ou sem radar, ande para "
              "EAST.",
              "A finished radar tells what the next round brings. If it is a SWARM, go back WEST. Otherwise, or with no radar, walk EAST."},
     .hint = {"Sem radar, next_event() responde -1.", "Without a radar, next_event() answers -1."},
     .answer = TURN("    if (next_event() == SWARM) {\n        move(WEST);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "round_left", .group = DRILL_ROUNDS, .words = "round_left", .make = end_of_round,
     .task = {"Quando faltam 5 turnos ou menos para a rodada virar, volte para WEST. Antes disso, ande para EAST.",
              "When there are 5 turns or fewer until the round turns, go back WEST. Before that, walk EAST."},
     .hint = {"round_left() já é a conta pronta.", "round_left() is already the count you need."},
     .answer = TURN("    if (round_left() <= 5) {\n        move(WEST);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "cast", .group = DRILL_ROUNDS, .words = "cast formed charge spell_price", .make = flow_pattern,
     .facts = "formed(FLOW)|spell_price(FLOW)",
     .task = {"Em on_colony_turn, lance FLOW quando os ratos estão no desenho dele e a carga paga o preço. Os ratos não se mexem.",
              "In on_colony_turn, cast FLOW when the rats stand in its pattern and the charge pays the price. The rats do not move."},
     .hint = {"formed(FLOW) confere o desenho. O preço sobe a cada uso: pergunte com spell_price(FLOW).",
              "formed(FLOW) checks the pattern. The price goes up with each use: ask spell_price(FLOW)."},
     .answer = COLONY("    if (formed(FLOW) && charge() >= spell_price(FLOW)) {\n        cast(FLOW);\n    }\n")},
    {.id = "spell", .group = DRILL_ROUNDS, .words = "spell", .make = own_spell,
     .task = {"Com RUSH em vigor na sua colônia, colher é recusado: fique parado. Sem ele, colha em EAST.",
              "With RUSH in force in your colony, gathering is refused: stay put. Without it, gather to the EAST."},
     .hint = {"spell() responde o feitiço em vigor, ou 0.", "spell() answers the spell in force, or 0."},
     .answer = TURN("    if (spell() == RUSH) {\n        stay();\n    } else {\n        gather(EAST);\n    }\n")},
    {.id = "rival_spell", .group = DRILL_ROUNDS, .words = "rival_spell", .make = their_spell,
     .task = {"Há um rival em EAST. Se a colônia dele está sob SHIELD, o golpe rende menos: recue para WEST. Senão, ataque.",
              "There is a rival to the EAST. If its colony is under SHIELD, the blow does less: back off to the WEST. Otherwise, attack."},
     .hint = {"rival_spell() responde o feitiço do rival, ou 0.", "rival_spell() answers the rival's spell, or 0."},
     .answer = TURN("    if (rival_spell() == SHIELD) {\n        move(WEST);\n    } else {\n        attack(EAST);\n    }\n")},
    {.id = "monument_left", .group = DRILL_ROUNDS, .words = "monument_left rival_monument", .make = two_monuments, .board = 1,
     .task = {"Quem vence primeiro pelo monumento? Escreva na posição 0 do mural: 1 se é a sua colônia, 2 se é a rival, 0 se ninguém tem um "
              "pronto. No empate, escreva 1.",
              "Who wins first by the monument? Write on place 0 of the board: 1 for your colony, 2 for the rival, 0 if nobody has one "
              "finished. In a tie, write 1."},
     .hint = {"As duas funções respondem -1 sem monumento: trate esse caso antes de comparar.",
              "Both functions answer -1 without a monument: handle that before comparing."},
     .answer = TURN("    int ours = monument_left();\n    int theirs = rival_monument();\n    if (ours < 0 && theirs < 0) {\n"
                    "        share(0, 0);\n    } else if (theirs < 0 || (ours >= 0 && ours <= theirs)) {\n        share(0, 1);\n"
                    "    } else {\n        share(0, 2);\n    }\n")},
    {.id = "monument_x", .group = DRILL_ROUNDS, .words = "monument_x monument_y", .make = their_monument, .board = 2,
     .task = {"O monumento rival aparece para todos. Escreva no mural o quanto o rato tem de andar até ele: colunas na posição 0 e linhas na 1, "
              "negativas para WEST e NORTH. Sem monumento, escreva 0 nas duas.",
              "Everyone sees the rival's monument. Write on the board how far the rat is from it: columns on place 0 and rows on place 1, "
              "negative for WEST and NORTH. With no monument, write 0 on both."},
     .hint = {"A diferença é monument_x() - my_x(). Sem monumento, monument_x() é -1.",
              "The difference is monument_x() - my_x(). Without a monument, monument_x() is -1."},
     .facts = "my_x()|my_y()",
     .answer = TURN("    if (monument_x() < 0) {\n        share(0, 0);\n        share(1, 0);\n        return;\n    }\n"
                    "    share(0, monument_x() - my_x());\n    share(1, monument_y() - my_y());\n")},
};

DrillSet drill_set_rounds(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
