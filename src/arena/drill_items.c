/* Exercises about the workshop, what rats wear and what lies hidden. */
#include "arena/drill_parts.h"

/* --- workshop and items --------------------------------------------------------------- */

static void bench(DrillWorld *w)
{
    drill_rich(w);
    drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, BUILD_WORKSHOP, 5, 1);
    Colony *c = drill_home(w);
    if (w->number % 3 == 0) {
        c->job = (Job){.item = ITEM_LAMP, .work = 5, .level = 1, .seed = w->luck};
    } else if (w->number % 3 == 1) {
        c->items[ITEM_BAG][w->number % QUALITIES] = drill_between(w, 1, 2);
    }
}

static void dressing(DrillWorld *w)
{
    Unit *u = drill_rat_by_nest(w, UNIT_SOLDIER);
    Colony *c = drill_home(w);
    c->items[ITEM_BLADE][1] = w->number % 3 != 0;
    if (w->number % 3 == 1) {
        u->item = ITEM_ARMOR;
    }
}

static void better_bag(DrillWorld *w)
{
    Unit *u = drill_rat_by_nest(w, UNIT_WORKER);
    u->item = ITEM_BAG;
    u->quality = drill_random(w, QUALITIES);
    const int waiting = w->number % 2 == 0 ? u->quality + 1 : drill_random(w, u->quality + 1);
    if (w->number % 5 != 4 && waiting < QUALITIES) {
        drill_home(w)->items[ITEM_BAG][waiting] = 1;
    }
}

static void something_worn(DrillWorld *w)
{
    static const Item items[] = {ITEM_BAG, ITEM_LAMP, ITEM_FLASK, ITEM_NONE, ITEM_FAN};
    Unit *u = drill_rat(w, UNIT_WORKER);
    u->item = items[w->number % 5];
    u->quality = u->item != ITEM_NONE ? drill_random(w, QUALITIES) : 0;
}

static void bare_ally(DrillWorld *w)
{
    const Unit *first = drill_rat(w, UNIT_WORKER);
    const int x = first->x;
    const int y = first->y;
    Unit *ally = drill_unit(w, w->side, UNIT_SCOUT, x + 1, y);
    ally->item = w->number % 2 == 0 ? ITEM_NONE : ITEM_BOOTS;
    w->arena.units[arena_unit_at(&w->arena, x, y)].item = ITEM_LAMP;
}

static void parts_of_beetles(DrillWorld *w)
{
    drill_rich(w);
    drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, BUILD_WORKSHOP, 5, 1);
    int *parts = w->arena.field.side[w->side].components;
    parts[BUG_BEETLE] = w->number % 2 == 0 ? drill_between(w, 1, 3) : 0;
    parts[BUG_ANT] = drill_between(w, 0, 2);
}

static void lamp_to_study(DrillWorld *w)
{
    drill_rich(w);
    drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, BUILD_WORKSHOP, 5, 1);
    drill_home(w)->items[ITEM_LAMP][1] = w->number % 3 != 0;
    w->arena.field.side[w->side].studied = w->number % 3 == 1 ? 1 << ITEM_LAMP : 1 << ITEM_BAG;
}

/* Items lying about, away from the rat. */
static void scattered(DrillWorld *w, int most)
{
    static const Item items[] = {ITEM_BLADE, ITEM_BOOTS, ITEM_LAMP, ITEM_BAG};
    drill_rat(w, UNIT_WORKER);
    const Arena *a = &w->arena;
    for (int i = 0; i < most;) {
        const int x = drill_between(w, 3, 9);
        const int y = drill_between(w, 1, 7);
        if (a->tile[y][x] == TILE_FLOOR && arena_unit_at(a, x, y) < 0 && arena_find_at(a, x, y) < 0) {
            drill_item(w, items[(i + w->number) % 4], drill_random(w, QUALITIES), x, y);
            i++;
        }
    }
}

static void some_finds(DrillWorld *w)
{
    scattered(w, w->number % 5);
}

static void many_finds(DrillWorld *w)
{
    scattered(w, 3 + w->number % 4);
}

/* --- traps ------------------------------------------------------------------------------- */

static void known_traps(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    const Arena *a = &w->arena;
    const int most = w->number % 6;
    for (int i = 0; i < most;) {
        const int x = i % 2 == 0 ? u->x : drill_between(w, 3, 9);
        const int y = i % 3 == 0 ? u->y : drill_between(w, 1, 7);
        const bool free = a->tile[y][x] == TILE_FLOOR && arena_unit_at(a, x, y) < 0 && arena_trap_at(a, x, y) < 0;
        if (free) {
            drill_trap(w, (TrapKind)drill_between(w, TRAP_SPIKE, TRAP_ROT), x, y, drill_random(w, 2) == 0);
        }
        i += free || (x == u->x && y == u->y);
    }
}

static void trap_ahead(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_ENGINEER);
    if (w->number % 3 != 0) {
        drill_trap(w, (TrapKind)drill_between(w, TRAP_SPIKE, TRAP_ROT), u->x + 1, u->y, w->number % 3 == 1);
    }
}

static void place_for_a_trap(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    w->arena.turn = drill_between(w, 10, 30);
    drill_home(w)->goods[MAT_SCRAP - 1] = w->number % 3 == 0 ? drill_random(w, trap_cost(TRAP_STEAM)) : drill_between(w, 2, 8);
    w->arena.field.side[w->side].last_trap = w->number % 3 == 1 ? w->arena.turn - drill_random(w, 3) : 0;
}

static void ringing_ears(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER)->jammed = w->number % 2 == 0 ? drill_between(w, 1, 9) : 0;
}

/* --- the list ------------------------------------------------------------------------------- */

static const Drill drills[] = {
    {.id = "craft", .group = DRILL_ITEMS, .words = "craft crafting items", .make = bench,
     .facts = "items(BAG)",
     .task = {"A oficina está pronta e há material. Em on_colony_turn, faça uma mochila (BAG) se a bancada está livre e não há "
              "nenhuma esperando no ninho.",
              "The workshop is ready and there is material. In on_colony_turn, craft a BAG if the bench is free and none is waiting "
              "in the nest."},
     .hint = {"crafting() é 0 com a bancada livre.", "crafting() is 0 with a free bench."},
     .answer = COLONY("    if (crafting() == 0 && items(BAG) == 0) {\n        craft(BAG);\n    }\n")},
    {.id = "equip", .group = DRILL_ITEMS, .words = "equip my_item", .make = dressing, .facts = "items(BLADE)",
     .task = {"O soldado está ao lado do ninho, que fica em WEST. Se ele não veste nada e há uma lâmina (BLADE) no ninho, vista-a. "
              "Senão, ande para EAST.",
              "The soldier is beside the nest, which is to the WEST. If it wears nothing and there is a BLADE in the nest, put it on. "
              "Otherwise, walk EAST."},
     .hint = {"my_item() é 0 quando o rato não veste nada.", "my_item() is 0 when the rat wears nothing."},
     .answer = TURN("    if (my_item() == 0 && items(BLADE) > 0) {\n        equip(WEST, BLADE);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "grade", .group = DRILL_ITEMS, .words = "grade my_grade", .make = better_bag, .facts = "grade(BAG)|items(BAG)",
     .task = {"O rato já veste uma BAG. Se o ninho, em WEST, guarda uma de grau maior, troque. Se não, ande para EAST.",
              "The rat already wears a BAG. If the nest, to the WEST, keeps one of a higher grade, change. If not, walk EAST."},
     .hint = {"grade(BAG) é o melhor grau no ninho, ou -1 se não há nenhuma.", "grade(BAG) is the best grade in the nest, or -1 if there is none."},
     .answer = TURN("    if (grade(BAG) > my_grade()) {\n        equip(WEST, BAG);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "gives", .group = DRILL_ITEMS, .words = "gives", .make = something_worn, .board = 1, .facts = "my_item()|my_grade()",
     .task = {"Quanto a peça que o rato veste dá a ele, no grau em que está? Escreva na posição 0 do mural, ou 0 se ele não veste nada.",
              "How much does the piece this rat wears give it, at its grade? Write it on place 0 of the board, or 0 if it wears nothing."},
     .hint = {"gives(peça, grau) responde o efeito. A peça e o grau do rato são my_item() e my_grade().",
              "gives(item, grade) answers the effect. The rat's own are my_item() and my_grade()."},
     .answer = TURN("    if (my_item() == 0) {\n        share(0, 0);\n    } else {\n        share(0, gives(my_item(), my_grade()));\n    }\n")},
    {.id = "hand", .group = DRILL_ITEMS, .words = "hand ally_item", .make = bare_ally, .facts = "ally_item(my_x() + 1, my_y())",
     .task = {"O operário tem uma lâmpada e um batedor (SCOUT) ao lado, em EAST. Se o batedor não veste nada, passe a lâmpada. Se já "
              "veste, o operário fica parado. O batedor não faz nada.",
              "The worker has a lamp and a SCOUT beside it, to the EAST. If the scout wears nothing, hand it the lamp. If it already "
              "wears something, the worker stays put. The scout does nothing."},
     .hint = {"Os dois ratos rodam este programa: confira my_kind() antes de agir.",
              "Both rats run this program: check my_kind() before acting."},
     .answer = TURN("    if (my_kind() == WORKER && ally_item(my_x() + 1, my_y()) == 0) {\n        hand(EAST);\n    }\n")},
    {.id = "hybrid", .group = DRILL_ITEMS, .words = "hybrid components", .make = parts_of_beetles,
     .facts = "components(BEETLE)|components(ANT)",
     .task = {"Insetos vencidos deixam componentes. Em on_colony_turn, se há algum de besouro (BEETLE), faça o híbrido dele na oficina.",
              "Beaten insects leave components. In on_colony_turn, if there is any from a BEETLE, make its hybrid in the workshop."},
     .hint = {"components(espécie) conta; hybrid(espécie) gasta um.", "components(species) counts; hybrid(species) spends one."},
     .answer = COLONY("    if (components(BEETLE) > 0) {\n        hybrid(BEETLE);\n    }\n")},
    {.id = "recycle", .group = DRILL_ITEMS, .words = "recycle studied", .make = lamp_to_study, .facts = "studied(LAMP)|items(LAMP)",
     .task = {"Desmontar uma peça fina ensina a fazê-la mais barato. Em on_colony_turn, recicle uma LAMP se há alguma no ninho e a colônia "
              "ainda não estudou esse item.",
              "Taking a fine piece apart teaches how to make it cheaper. In on_colony_turn, recycle a LAMP if there is one in the nest and "
              "the colony has not studied that item yet."},
     .hint = {"studied(LAMP) é 1 depois de aprender.", "studied(LAMP) is 1 once learned."},
     .answer = COLONY("    if (items(LAMP) > 0 && !studied(LAMP)) {\n        recycle(LAMP);\n    }\n")},
    {.id = "finds", .group = DRILL_ITEMS, .words = "finds find_x find_y", .make = some_finds, .board = 1, .facts = "my_x()|my_y()",
     .task = {"Há objetos no chão. Escreva na posição 0 do mural a quantos passos do rato está o mais próximo dele, ou -1 se a colônia não "
              "conhece nenhum.",
              "There are items on the floor. Write on place 0 of the board how many steps from the rat the nearest to it is, or -1 if the "
              "colony knows of none."},
     .hint = {"Os índices vão de 0 a finds() - 1, em ordem de distância do ninho, não do rato. Percorra todos.",
              "Indexes go from 0 to finds() - 1, ordered by distance to the nest, not to the rat. Go through them all."},
     .answer = "int distance(int a, int b)\n{\n    return a > b ? a - b : b - a;\n}\n\n"
               TURN("    int best = -1;\n    for (int i = 0; i < finds(); i++) {\n"
                    "        int steps = distance(find_x(i), my_x()) + distance(find_y(i), my_y());\n"
                    "        if (best < 0 || steps < best) {\n            best = steps;\n        }\n    }\n    share(0, best);\n")},
    {.id = "find_item", .group = DRILL_ITEMS, .words = "find_item find_grade", .make = many_finds, .board = 1,
     .facts = "finds()|find_item(0)|find_grade(0)",
     .task = {"Entre os objetos no chão, qual é a melhor lâmina (BLADE)? Escreva na posição 0 do mural o maior grau entre elas, ou -1 se não "
              "há lâmina.",
              "Among the items on the floor, which is the best BLADE? Write on place 0 of the board the highest grade among them, or -1 if "
              "there is no blade."},
     .hint = {"O grau vai de 0 a 3: comece o melhor em -1.", "Grades go from 0 to 3: start the best at -1."},
     .answer = TURN("    int best = -1;\n    for (int i = 0; i < finds(); i++) {\n"
                    "        if (find_item(i) == BLADE && find_grade(i) > best) {\n            best = find_grade(i);\n        }\n    }\n"
                    "    share(0, best);\n")},

    {.id = "traps", .group = DRILL_TRAPS, .words = "traps trap_x trap_y", .make = known_traps, .board = 1, .facts = "my_x()|my_y()",
     .task = {"Quantas armadilhas conhecidas estão na mesma linha ou na mesma coluna do rato? Escreva na posição 0 do mural.",
              "How many known traps are on the same row or the same column as the rat? Write it on place 0 of the board."},
     .hint = {"Percorra de 0 a traps() - 1 e compare trap_x(i) e trap_y(i) com o rato.",
              "Go from 0 to traps() - 1 and compare trap_x(i) and trap_y(i) with the rat."},
     .answer = TURN("    int near = 0;\n    for (int i = 0; i < traps(); i++) {\n"
                    "        if (trap_x(i) == my_x() || trap_y(i) == my_y()) {\n            near++;\n        }\n    }\n    share(0, near);\n")},
    {.id = "trap_kind", .group = DRILL_TRAPS, .words = "trap_kind", .make = known_traps, .board = 2, .facts = "traps()",
     .task = {"Conte as armadilhas conhecidas: na posição 0 do mural, as que são da sua colônia; na 1, as que não são.",
              "Count the known traps: on place 0 of the board, the ones of your colony; on 1, the ones that are not."},
     .hint = {"trap_kind(i) é negativo quando a armadilha é sua.", "trap_kind(i) is negative when the trap is yours."},
     .answer = TURN("    int ours = 0;\n    int others = 0;\n    for (int i = 0; i < traps(); i++) {\n        if (trap_kind(i) < 0) {\n"
                    "            ours++;\n        } else {\n            others++;\n        }\n    }\n    share(0, ours);\n    share(1, others);\n")},
    {.id = "trap_at", .group = DRILL_TRAPS, .words = "trap_at disarm", .make = trap_ahead, .facts = "trap_at(my_x() + 1, my_y())",
     .task = {"O engenheiro quer ir para EAST. Se há ali uma armadilha que não é sua, desarme-a. As suas não pegam seus ratos: com elas, ou "
              "sem nada, ande.",
              "The engineer wants to go EAST. If there is a trap there that is not yours, disarm it. Yours never catch your rats: with them, "
              "or with nothing, walk."},
     .hint = {"trap_at() é positivo para as dos outros, negativo para as suas e 0 sem armadilha.",
              "trap_at() is positive for others' traps, negative for yours and 0 without one."},
     .answer = TURN("    if (trap_at(my_x() + 1, my_y()) > 0) {\n        disarm(EAST);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "set_trap", .group = DRILL_TRAPS, .words = "set_trap trap_cost trap_wait", .make = place_for_a_trap,
     .facts = "trap_cost(STEAM)|stock(SCRAP)",
     .task = {"Arme um jato de vapor (STEAM) em EAST, se já dá para armar de novo e a sucata paga. Senão, ande para WEST.",
              "Set a STEAM trap to the EAST, if it is possible to set one again and the scrap pays for it. Otherwise, walk WEST."},
     .hint = {"trap_wait() diz quantos turnos faltam: 0 é agora. O preço é em SCRAP.",
              "trap_wait() says how many turns are left: 0 is now. The price is in SCRAP."},
     .answer = TURN("    if (trap_wait() == 0 && stock(SCRAP) >= trap_cost(STEAM)) {\n        set_trap(EAST, STEAM);\n    } else {\n"
                    "        move(WEST);\n    }\n")},
    {.id = "jammed", .group = DRILL_TRAPS, .words = "jammed", .make = ringing_ears,
     .task = {"Uma armadilha de barulho deixa o rato sem nearest_x(), nearest_y() e route(). Enquanto o efeito durar, fique parado. Sem efeito, ande para EAST.",
              "A noise trap leaves a rat without nearest_x(), nearest_y() and route(). While it lasts, stay put. Without it, walk EAST."},
     .hint = {"jammed() diz quantos turnos ainda faltam.", "jammed() says how many turns are left."},
     .answer = TURN("    if (jammed() > 0) {\n        stay();\n    } else {\n        move(EAST);\n    }\n")},
};

DrillSet drill_set_items(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
