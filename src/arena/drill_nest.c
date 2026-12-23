/* Exercises about the colony's nest, what things cost and what is kept
 * from one turn to the next. */
#include "arena/drill_parts.h"

/* --- nest, stock and prices -------------------------------------------------------- */

static void supply_goal(DrillWorld *w)
{
    w->arena.goal_kind = GOAL_STORE;
    w->arena.goal = drill_between(w, 20, 40);
    drill_home(w)->stored = drill_between(w, 0, 19);
    drill_rat(w, UNIT_WORKER);
}

static void random_stock(DrillWorld *w)
{
    Colony *c = drill_home(w);
    c->stored = drill_between(w, 0, 30);
    for (int m = 0; m < GOODS; m++) {
        c->goods[m] = drill_between(w, 0, 9);
    }
    c->goods[w->number % GOODS] = 0;
    drill_rat(w, UNIT_WORKER);
}

/* Farms already standing make the next one dearer. */
static void some_farms(DrillWorld *w)
{
    Colony *c = drill_home(w);
    for (int i = 0; i < w->number % 3; i++) {
        drill_work(w, w->side, BUILD_FARM, 1 + 2 * i, 7);
    }
    c->stored = drill_between(w, 0, 40);
    c->goods[MAT_WOOD - 1] = drill_between(w, 0, 6);
    drill_rat(w, UNIT_WORKER);
}

static void maybe_affordable(DrillWorld *w)
{
    Colony *c = drill_home(w);
    drill_rich(w);
    if (w->number % 2 == 0) { /* bytes enough, stone short */
        c->goods[MAT_STONE - 1] = drill_between(w, 0, 4);
    }
    drill_rat(w, UNIT_WORKER);
}

static void hurt_nest(DrillWorld *w)
{
    drill_rich(w);
    drill_home(w)->nest_hp = w->number % 2 == 0 ? drill_between(w, 5, 24) : drill_between(w, 25, NEST_HP);
    drill_rat_by_nest(w, UNIT_WORKER);
}

static void debts(DrillWorld *w)
{
    drill_rich(w);
    drill_home(w)->debt = w->number % 2 == 0 ? 0 : drill_between(w, 1, 60);
    drill_rat_by_nest(w, UNIT_WORKER);
}

/* --- memory ----------------------------------------------------------------------------- */

static void old_counts(DrillWorld *w)
{
    for (int i = 0; i < 2; i++) {
        drill_rat(w, UNIT_WORKER)->memory[0] = drill_between(w, 0, 50);
    }
}

static void notebooks(DrillWorld *w)
{
    Unit *u = drill_rat(w, UNIT_WORKER);
    if (w->number % 2 == 0) {
        u->item = ITEM_NOTES;
        u->quality = w->number / 2 % QUALITIES;
    }
}

static void loads_to_add(DrillWorld *w)
{
    for (int i = 0; i < 3; i++) {
        drill_rat(w, UNIT_WORKER)->cargo = drill_between(w, 0, 3);
    }
    drill_home(w)->shared[0] = drill_between(w, 0, 20);
}

static void archives(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    if (w->number % 3 != 0) {
        drill_work(w, w->side, BUILD_ARCHIVE, 4, 1);
        if (w->number % 2 == 0) {
            archive_grab(&w->arena, w->side, drill_between(w, 4, 40));
        }
    }
}

static void block_to_free(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, BUILD_ARCHIVE, 4, 1);
    archive_grab(&w->arena, w->side, drill_between(w, 4, 40));
    const int second = archive_grab(&w->arena, w->side, 8);
    drill_home(w)->shared[0] = w->number % 3 == 0 ? -1 : second;
}

/* --- the list ------------------------------------------------------------------------------ */

static const Drill drills[] = {
    {.id = "stored", .group = DRILL_NEST, .words = "stored goal", .make = supply_goal, .board = 1,
     .task = {"Este é um campo de abastecimento: o ninho precisa juntar goal() bytes. Escreva na posição 0 do mural quantos "
              "ainda faltam.",
              "This is a supply field: the nest has to gather goal() bytes. Write on place 0 of the board how many are still "
              "missing."},
     .hint = {"stored() diz quantos bytes o ninho já tem.", "stored() says how many bytes the nest already has."},
     .answer = TURN("    share(0, goal() - stored());\n")},
    {.id = "stock", .group = DRILL_NEST, .words = "stock", .make = random_stock, .board = 1,
     .facts = "stock(WOOD)|stock(STONE)|stock(SCRAP)",
     .task = {"De WOOD, STONE e SCRAP, qual falta mais? Escreva na posição 0 do mural o material com menos estoque. No empate, "
              "vale o primeiro nessa ordem.",
              "Of WOOD, STONE and SCRAP, which one is shortest? Write on place 0 of the board the material with the least "
              "stock. In a tie, the first in that order."},
     .hint = {"WOOD, STONE e SCRAP são números seguidos: um laço de WOOD até SCRAP passa pelos três.",
              "WOOD, STONE and SCRAP are numbers in a row: a loop from WOOD to SCRAP goes through all three."},
     .answer = TURN("    int least = WOOD;\n    for (int m = WOOD; m <= SCRAP; m++) {\n        if (stock(m) < stock(least)) {\n"
                    "            least = m;\n        }\n    }\n    share(0, least);\n")},
    {.id = "price", .group = DRILL_NEST, .words = "price", .make = some_farms, .board = 1, .facts = "stored()|price(WORKER)|price(FARM)",
     .task = {"Guarde o dinheiro da próxima fazenda (FARM) e veja o que sobra: escreva na posição 0 do mural quantos bytes "
              "ficam no ninho depois de pagá-la, ou 0 se os bytes não chegam.",
              "Set aside the money for the next FARM and see what remains: write on place 0 of the board how many bytes stay "
              "in the nest after paying for it, or 0 if there are not enough bytes."},
     .hint = {"price(FARM) sobe a cada fazenda pronta. Só os bytes contam aqui.",
              "price(FARM) goes up with each finished farm. Only bytes count here."},
     .answer = TURN("    int left = stored() - price(FARM);\n    if (left < 0) {\n        left = 0;\n    }\n    share(0, left);\n")},
    {.id = "cost", .group = DRILL_NEST, .words = "cost", .make = some_farms, .board = 1, .facts = "cost(FARM, WOOD)|stock(WOOD)",
     .task = {"Quanta madeira falta buscar para a próxima FARM? Escreva na posição 0 do mural, ou 0 se já há o bastante.",
              "How much wood is still needed for the next FARM? Write it on place 0 of the board, or 0 if there is enough."},
     .hint = {"cost(FARM, WOOD) é o preço em madeira. price() só responde os bytes.",
              "cost(FARM, WOOD) is the price in wood. price() only answers the bytes."},
     .answer = TURN("    int missing = cost(FARM, WOOD) - stock(WOOD);\n    if (missing < 0) {\n        missing = 0;\n    }\n"
                    "    share(0, missing);\n")},
    {.id = "affordable", .group = DRILL_NEST, .words = "affordable build", .make = maybe_affordable,
     .facts = "affordable(TOWER)|cost(TOWER, STONE)|stock(STONE)",
     .task = {"Se o ninho tem todos os materiais de uma torre (TOWER), comece uma em EAST. Se falta algum, ande para WEST.",
              "If the nest has every material for a TOWER, start one to the EAST. If any is missing, walk WEST."},
     .hint = {"affordable(TOWER) confere bytes, madeira, pedra e sucata de uma vez.",
              "affordable(TOWER) checks bytes, wood, stone and scrap at once."},
     .answer = TURN("    if (affordable(TOWER)) {\n        build(EAST, TOWER);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "nest_hp", .group = DRILL_NEST, .words = "nest_hp repair", .make = hurt_nest,
     .task = {"O ninho fica em WEST e começa com 40 de vida. Se a vida dele está abaixo de 25, repare-o. Senão, ande para EAST.",
              "The nest is to the WEST and starts with 40 health. If its health is below 25, repair it. Otherwise, walk EAST."},
     .hint = {"repair(dir) serve para obras e para o ninho.", "repair(dir) works for buildings and for the nest."},
     .answer = TURN("    if (nest_hp() < 25) {\n        repair(WEST);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "debt", .group = DRILL_NEST, .words = "debt", .make = debts,
     .task = {"Reparar o ninho também paga 10% da dívida de memória. Ele está em WEST: se há dívida, pague. Sem dívida, ande "
              "para EAST.",
              "Repairing the nest also pays 10% of the memory debt. It is to the WEST: if there is debt, pay it. With no "
              "debt, walk EAST."},
     .hint = {"debt() é 0 quando ninguém deve nada.", "debt() is 0 when nothing is owed."},
     .answer = TURN("    if (debt() > 0) {\n        repair(WEST);\n    } else {\n        move(EAST);\n    }\n")},

    {.id = "remember", .group = DRILL_MEMORY, .words = "remember recall", .make = old_counts, .memory = 1, .facts = "recall(0)",
     .task = {"Conte turnos: some 1 ao número que cada rato guarda na gaveta 0.",
              "Count turns: add 1 to the number each rat keeps in slot 0."},
     .hint = {"Leia com recall(0) e grave de volta com remember(0, valor).",
              "Read it with recall(0) and write it back with remember(0, value)."},
     .answer = TURN("    remember(0, recall(0) + 1);\n")},
    {.id = "memory_slots", .group = DRILL_MEMORY, .words = "memory_slots", .make = notebooks, .memory = ARENA_MEMORY_MAX,
     .task = {"Um caderno (NOTES) dá mais gavetas ao rato. Escreva 7 na última gaveta que ele tem, e em nenhuma outra.",
              "A notebook (NOTES) gives a rat more slots. Write 7 in the last slot it has, and in no other."},
     .hint = {"As gavetas vão de 0 a memory_slots() - 1.", "Slots go from 0 to memory_slots() - 1."},
     .answer = TURN("    remember(memory_slots() - 1, 7);\n")},
    {.id = "shared", .group = DRILL_MEMORY, .words = "shared share", .make = loads_to_add, .board = 1, .facts = "shared(0)|my_cargo()",
     .task = {"O mural é de todos. Cada rato soma a carga dele ao número que está na posição 0.",
              "The board belongs to everyone. Each rat adds its cargo to the number on place 0."},
     .hint = {"Os ratos rodam um depois do outro, e cada um lê o que o anterior escreveu.",
              "The rats run one after the other, and each reads what the one before wrote."},
     .answer = TURN("    share(0, shared(0) + my_cargo());\n")},
    {.id = "grab", .group = DRILL_MEMORY, .words = "grab", .make = archives, .board = 1,
     .task = {"grab() é o malloc do mural: uma vez por turno, em on_colony_turn, peça 8 inteiros ao arquivo e escreva na posição 0 "
              "do mural onde eles começam. Se ele não deu nada, a posição 0 fica com -1.",
              "grab() is the board's malloc: once a turn, in on_colony_turn, ask the archive for 8 integers and write on place 0 "
              "of the board where they begin. If it gave nothing, place 0 is left with -1."},
     .hint = {"Sem um ARCHIVE pronto, grab() já responde -1.", "Without a finished ARCHIVE, grab() already answers -1."},
     .answer = COLONY("    share(0, grab(8));\n")},
    {.id = "release", .group = DRILL_MEMORY, .words = "release", .make = block_to_free, .board = 1, .facts = "shared(0)",
     .task = {"A posição 0 do mural diz onde começa um pedaço do arquivo, ou -1 se não há. Em on_colony_turn, devolva esse pedaço "
              "e escreva -1 na posição 0.",
              "Place 0 of the board says where a piece of the archive begins, or -1 if there is none. In on_colony_turn, give "
              "that piece back and write -1 on place 0."},
     .hint = {"release(-1) para o programa com erro: confira antes.",
              "release(-1) stops the program with an error: check first."},
     .answer = COLONY("    if (shared(0) >= 0) {\n        release(shared(0));\n        share(0, -1);\n    }\n")},
};

DrillSet drill_set_nest(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
