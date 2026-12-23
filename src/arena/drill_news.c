/* Exercises about the functions the game calls when something happened. */
#include "arena/drill_parts.h"

/* A colony's news, about a place. */
static ArenaEvent news(const DrillWorld *w, EventKind kind, int x, int y, int other, int value)
{
    return (ArenaEvent){.kind = kind, .unit = -1, .other = other, .x = x, .y = y, .value = value, .side = w->side};
}

/* --- what a rat hears ------------------------------------------------------------------ */

static void enemy_shows_up(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    const int x = u->x + 1;
    const int y = u->y + (w->number % 2 == 0 ? 1 : -1);
    if (w->number % 3 != 0) {
        const Unit *bug = drill_bug(w, BUG_ANT, x, y);
        drill_told(w, news(w, EV_ENEMY_SEEN, x, y, bug->id, 0));
    }
}

static void deposit_ran_out(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    if (w->number % 2 == 0) {
        drill_told(w, news(w, EV_DEPLETED, u->x + 1, u->y, -1, 0));
    } else {
        drill_deposit(w, TILE_CRUMBS, u->x + 1, u->y, 3);
    }
}

static void bitten(DrillWorld *w)
{
    for (int i = 0; i < 2; i++) {
        Unit *u = drill_rat(w, UNIT_SOLDIER);
        u->memory[0] = drill_random(w, 10);
        for (int k = 0; k < (i + w->number) % 3; k++) {
            drill_told(w, news(w, EV_BITE, u->x, u->y, u->id, drill_between(w, 1, 3)));
        }
    }
}

static void bumped(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    if (w->number % 3 == 0) {
        return;
    }
    ArenaEvent ev = news(w, EV_INVALID, u->x, u->y, -1, REFUSE_WALL);
    ev.unit = u->id;
    drill_told(w, ev);
    w->asked[u - w->arena.units] = (Intent){.kind = ACT_MOVE, .dir = drill_random(w, DIR_COUNT)};
}

static void just_filled(DrillWorld *w)
{
    Unit *u = drill_rat_by_nest(w, UNIT_WORKER);
    drill_deposit(w, TILE_CRUMBS, u->x + 1, u->y, 6);
    u->cargo = w->number % 2 == 0 ? u->cargo_max : drill_between(w, 1, u->cargo_max - 1);
    if (u->cargo == u->cargo_max) {
        ArenaEvent ev = news(w, EV_INVENTORY_FULL, u->x, u->y, -1, 0);
        ev.unit = u->id;
        drill_told(w, ev);
    }
}

static void about_to_gather(DrillWorld *w)
{
    Unit *u = drill_rat(w, UNIT_WORKER);
    drill_deposit(w, TILE_CRUMBS, u->x + 1, u->y, 6);
    u->cargo = drill_random(w, u->cargo_max);
}

static void standing_on_something(DrillWorld *w)
{
    static const Item items[] = {ITEM_LAMP, ITEM_BLADE, ITEM_LAMP, ITEM_BAG, ITEM_LAMP};
    Unit *u = drill_rat(w, UNIT_WORKER);
    drill_item(w, items[w->number % 5], drill_random(w, QUALITIES), u->x, u->y);
    if (w->number % 2 == 0) {
        u->item = ITEM_LAMP;
        u->quality = drill_random(w, QUALITIES);
    } else {
        u->item = w->number % 3 == 0 ? ITEM_BOOTS : ITEM_NONE;
    }
}

/* --- what the colony hears --------------------------------------------------------------------- */

static void round_turned(DrillWorld *w)
{
    Arena *a = &w->arena;
    drill_rat(w, UNIT_WORKER);
    a->round_every = 20;
    a->round = 1;
    a->turn = 20 + (w->number % 3 == 0 ? drill_between(w, 1, 9) : 0);
    a->now = (RoundKind)drill_between(w, ROUND_CAVE_IN, ROUND_SALE);
    drill_home(w)->shared[0] = 77;
}

/* So many news of a kind, with other from low to high and value up to most. */
static void some_news(DrillWorld *w, EventKind kind, int low, int high, int most)
{
    drill_rat(w, UNIT_WORKER);
    drill_home(w)->shared[0] = drill_random(w, 9);
    for (int i = 0; i < w->number % 4; i++) {
        const int x = drill_between(w, 3, 9);
        const int y = drill_between(w, 1, 7);
        const int other = drill_between(w, low, high);
        drill_told(w, news(w, kind, x, y, other, drill_between(w, 1, most)));
    }
}

static void rats_fell(DrillWorld *w)
{
    some_news(w, EV_DIED, -1, -1, 1);
}

static void works_fell(DrillWorld *w)
{
    some_news(w, EV_RUINED, BUILD_STORE, BUILD_TOWER, 1);
}

static void items_shown(DrillWorld *w)
{
    some_news(w, EV_FIND, ITEM_BOOTS, ITEM_LAMP, 1);
}

static void traps_shown(DrillWorld *w)
{
    some_news(w, EV_TRAP_SEEN, TRAP_SPIKE, TRAP_GLUE, 1);
}

static void species_shown(DrillWorld *w)
{
    some_news(w, EV_SPECIES, BUG_SPIDER, BUG_TERMITE, 1);
}

static void parts_came(DrillWorld *w)
{
    some_news(w, EV_COMPONENT, BUG_SPIDER, BUG_MOTH, 5);
}

static void struck_nest(DrillWorld *w)
{
    Colony *c = drill_home(w);
    drill_rat(w, UNIT_WORKER);
    c->nest_hp = drill_between(w, 5, 39);
    c->shared[0] = 50;
    if (w->number % 3 != 0) {
        ArenaEvent ev = news(w, EV_STRUCK, c->nest_x, c->nest_y, -1, 3);
        ev.side = side_other(w->side);
        drill_told(w, ev);
    }
}

static void hungry_colony(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    drill_home(w)->shared[0] = drill_random(w, 9);
    if (w->number % 3 != 0) {
        drill_told(w, news(w, EV_HUNGRY, 0, 0, -1, drill_between(w, 1, 6)));
    }
}

static void spell_against(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    if (w->number % 3 != 0) {
        ArenaEvent ev = news(w, EV_CAST, 0, 0, -1, drill_between(w, SPELL_FLOW, SPELL_FORK));
        ev.side = side_other(w->side);
        drill_told(w, ev);
    }
}

static void new_piece(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    drill_work(w, w->side, BUILD_WORKSHOP, 5, 1);
    drill_home(w)->job = (Job){.item = ITEM_BLADE, .work = 6, .level = 1, .fresh = true, .seed = w->luck};
}

/* --- the list ------------------------------------------------------------------------------------- */

static const Drill drills[] = {
    {.id = "on_turn_ended", .group = DRILL_NEWS, .words = "on_turn_ended", .make = about_to_gather, .memory = 1, .facts = "my_cargo()",
     .task = {"Depois do turno resolvido, o jogo chama on_turn_ended. Guarde na gaveta 0 a carga com que o rato terminou o turno.",
              "Once the turn is resolved, the game calls on_turn_ended. Keep in slot 0 the cargo the rat ended the turn with."},
     .hint = {"Em on_turn_started a colheita ainda não aconteceu: o número sairia velho.",
              "In on_turn_started the gathering has not happened yet: the number would be old."},
     .given = TURN("    gather(EAST);\n"),
     .answer = "void on_turn_ended(void)\n{\n    remember(0, my_cargo());\n}\n"},
    {.id = "on_enemy_detected", .group = DRILL_NEWS, .words = "on_enemy_detected", .make = enemy_shows_up, .memory = 2,
     .task = {"O jogo avisa quando um inimigo aparece. Guarde a coluna dele na gaveta 0 e a linha na gaveta 1.",
              "The game tells when an enemy shows up. Keep its column in slot 0 and its row in slot 1."},
     .hint = {"Os parâmetros x e y já são a posição.", "The parameters x and y are already the position."},
     .answer = "void on_enemy_detected(int x, int y)\n{\n    remember(0, x);\n    remember(1, y);\n}\n"},
    {.id = "on_resource_depleted", .group = DRILL_NEWS, .words = "on_resource_depleted", .make = deposit_ran_out,
     .task = {"on_turn_started insiste em colher em EAST. Quando o jogo avisar que o depósito acabou, ande para NORTH: a primeira ação pedida no "
              "turno é a que vale.",
              "on_turn_started keeps gathering to the EAST. When the game tells that the deposit ran out, walk NORTH: the first action asked for "
              "in a turn is the one that counts."},
     .hint = {"Basta pedir move(NORTH) dentro do evento.", "Just ask for move(NORTH) inside the event."},
     .given = TURN("    gather(EAST);\n"),
     .answer = "void on_resource_depleted(int x, int y)\n{\n    move(NORTH);\n}\n"},
    {.id = "on_unit_damaged", .group = DRILL_NEWS, .words = "on_unit_damaged", .make = bitten, .memory = 1, .facts = "recall(0)",
     .task = {"Some na gaveta 0 todo o dano que o rato levou. O jogo chama on_unit_damaged uma vez por golpe.",
              "Add up in slot 0 all the damage the rat took. The game calls on_unit_damaged once for each blow."},
     .hint = {"amount é o dano daquele golpe: some ao que já está na gaveta.", "amount is that blow's damage: add it to what is in the slot."},
     .answer = "void on_unit_damaged(int amount)\n{\n    remember(0, recall(0) + amount);\n}\n"},
    {.id = "on_route_blocked", .group = DRILL_NEWS, .words = "on_route_blocked", .make = bumped,
     .task = {"O rato bateu em algo ao andar para dir. Vire à direita: de NORTH para EAST, de EAST para SOUTH, de SOUTH para WEST, de WEST para "
              "NORTH, e ande.",
              "The rat bumped into something walking to dir. Turn right: from NORTH to EAST, from EAST to SOUTH, from SOUTH to WEST, from WEST to "
              "NORTH, and walk."},
     .hint = {"As direções são 0, 1, 2 e 3 nessa ordem: (dir + 1) % 4.", "The directions are 0, 1, 2 and 3 in that order: (dir + 1) % 4."},
     .given = TURN("    move(EAST);\n"),
     .answer = "void on_route_blocked(int dir)\n{\n    move((dir + 1) % 4);\n}\n"},
    {.id = "on_inventory_full", .group = DRILL_NEWS, .words = "on_inventory_full", .make = just_filled,
     .task = {"on_turn_started só sabe colher. Quando o jogo avisar que a carga encheu, entregue no ninho, que fica em WEST.",
              "on_turn_started only knows how to gather. When the game tells that the cargo is full, deliver to the nest, which is to the WEST."},
     .hint = {"O evento vem antes de on_turn_started, então a ação dele vale.", "The event comes before on_turn_started, so its action counts."},
     .given = TURN("    gather(EAST);\n"),
     .answer = "void on_inventory_full(void)\n{\n    drop(WEST);\n}\n"},
    {.id = "on_item", .group = DRILL_NEWS, .words = "on_item", .make = standing_on_something,
     .facts = "my_item()|my_grade()",
     .task = {"O rato está em cima de um objeto, e o jogo pergunta a nota de cada um: o do chão e o que ele veste. Fica a maior. Este rato só quer "
              "lâmpadas (LAMP), e a de maior grau: qualquer outra peça vale 0.",
              "The rat stands on an item, and the game asks for a score of each: the one on the floor and the one it wears. The higher stays. This "
              "rat only wants a LAMP, and the one of the highest grade: any other piece is worth 0."},
     .hint = {"Uma LAMP de grau 0 também tem de valer mais que 0: devolva 1 + grade.",
              "A LAMP of grade 0 must also be worth more than 0: return 1 + grade."},
     .answer = "int on_item(int item, int grade)\n{\n    if (item == LAMP) {\n        return 1 + grade;\n    }\n    return 0;\n}\n"},

    {.id = "on_round_started", .group = DRILL_NEWS, .words = "on_round_started", .make = round_turned, .board = 1, .facts = "shared(0)",
     .task = {"Quando uma rodada começa, escreva o evento dela na posição 0 do mural. No meio da rodada, o mural fica como está.",
              "When a round starts, write its event on place 0 of the board. In the middle of a round, the board stays as it is."},
     .hint = {"O parâmetro event é o mesmo número que a função event() responde.", "The parameter event is the same number the function event() answers."},
     .answer = "void on_round_started(int event)\n{\n    share(0, event);\n}\n"},
    {.id = "on_rat_lost", .group = DRILL_NEWS, .words = "on_rat_lost", .make = rats_fell, .board = 1, .facts = "shared(0)",
     .task = {"A posição 0 do mural conta os ratos que a colônia perdeu. Some 1 a cada queda.",
              "Place 0 of the board counts the rats the colony lost. Add 1 for each one that falls."},
     .hint = {"O jogo chama uma vez para cada rato que caiu no turno passado.", "The game calls once for each rat that fell last turn."},
     .answer = "void on_rat_lost(int x, int y)\n{\n    share(0, shared(0) + 1);\n}\n"},
    {.id = "on_work_lost", .group = DRILL_NEWS, .words = "on_work_lost", .make = works_fell, .board = 3,
     .task = {"Se cair uma torre (TOWER), escreva a coluna dela na posição 1 do mural e a linha na posição 2. As outras obras não importam.",
              "If a TOWER falls, write its column on place 1 of the board and its row on place 2. Other works do not matter."},
     .hint = {"kind é o tipo da obra que caiu.", "kind is the kind of the work that fell."},
     .answer = "void on_work_lost(int kind, int x, int y)\n{\n    if (kind == TOWER) {\n        share(1, x);\n        share(2, y);\n    }\n}\n"},
    {.id = "on_nest_hit", .group = DRILL_NEWS, .words = "on_nest_hit", .make = struck_nest, .board = 1, .facts = "nest_hp()|shared(0)",
     .task = {"O ninho levou golpes: escreva na posição 0 do mural a vida que sobrou nele.",
              "The nest took blows: write on place 0 of the board the health it has left."},
     .hint = {"O parâmetro left é essa vida.", "The parameter left is that health."},
     .answer = "void on_nest_hit(int left)\n{\n    share(0, left);\n}\n"},
    {.id = "on_hungry", .group = DRILL_NEWS, .words = "on_hungry", .make = hungry_colony, .board = 1, .facts = "shared(0)",
     .task = {"Faltaram bytes para a manutenção. Some à posição 0 do mural quantos faltaram.",
              "There were not enough bytes for upkeep. Add to place 0 of the board how many were missing."},
     .hint = {"missing diz quantos bytes faltaram desta vez.", "missing says how many bytes were short this time."},
     .answer = "void on_hungry(int missing)\n{\n    share(0, shared(0) + missing);\n}\n"},
    {.id = "on_enemy_spell", .group = DRILL_NEWS, .words = "on_enemy_spell", .make = spell_against, .board = 1,
     .task = {"A rival lançou um feitiço: escreva qual foi na posição 0 do mural.", "The rival cast a spell: write which one on place 0 of the board."},
     .hint = {"spell é o número do feitiço, o mesmo de FLOW, RUSH, SHIELD, SWEEP e FORK.",
              "spell is the spell's number, the same as FLOW, RUSH, SHIELD, SWEEP and FORK."},
     .answer = "void on_enemy_spell(int spell)\n{\n    share(0, spell);\n}\n"},
    {.id = "on_item_found", .group = DRILL_NEWS, .words = "on_item_found", .make = items_shown, .board = 3,
     .task = {"A colônia viu um objeto novo. Se são botas (BOOTS), escreva a coluna na posição 1 do mural e a linha na 2.",
              "The colony saw a new item. If it is a pair of BOOTS, write its column on place 1 of the board and its row on place 2."},
     .hint = {"item diz qual é a peça.", "item says which piece it is."},
     .answer = "void on_item_found(int x, int y, int item)\n{\n    if (item == BOOTS) {\n        share(1, x);\n        share(2, y);\n    }\n}\n"},
    {.id = "on_trap_found", .group = DRILL_NEWS, .words = "on_trap_found", .make = traps_shown, .board = 1, .facts = "shared(0)",
     .task = {"A posição 0 do mural conta as armadilhas de espinho (SPIKE) já vistas. Some 1 a cada nova. As outras não contam.",
              "Place 0 of the board counts the SPIKE traps seen so far. Add 1 for each new one. Others do not count."},
     .hint = {"O terceiro parâmetro diz o tipo da armadilha.", "The third parameter says the kind of trap."},
     .answer = "void on_trap_found(int x, int y, int trap)\n{\n    if (trap == SPIKE) {\n        share(0, shared(0) + 1);\n    }\n}\n"},
    {.id = "on_species", .group = DRILL_NEWS, .words = "on_species", .make = species_shown, .board = 3,
     .task = {"Um inseto entrou na vista. Se é uma aranha (SPIDER), escreva a coluna dela na posição 1 do mural e a linha na 2.",
              "An insect came into sight. If it is a SPIDER, write its column on place 1 of the board and its row on place 2."},
     .hint = {"species diz a espécie: compare com SPIDER.", "species says which it is: compare it with SPIDER."},
     .answer = "void on_species(int x, int y, int species)\n{\n    if (species == SPIDER) {\n        share(1, x);\n        share(2, y);\n    }\n}\n"},
    {.id = "on_component", .group = DRILL_NEWS, .words = "on_component", .make = parts_came, .board = 1, .facts = "shared(0)",
     .task = {"Chegou material de um inseto. Quando o estoque daquela espécie passa de 2, escreva a espécie na posição 0 do mural.",
              "Material from an insect came in. When the stock of that species is over 2, write the species on place 0 of the board."},
     .hint = {"total já é o estoque da espécie, contando o que chegou.", "total is already the species' stock, with what came in."},
     .answer = "void on_component(int species, int total)\n{\n    if (total > 2) {\n        share(0, species);\n    }\n}\n"},
    {.id = "on_craft", .group = DRILL_NEWS, .words = "on_craft", .make = new_piece,
     .task = {"A oficina começou uma lâmina e entrega as n partes dela fora de ordem. Deixe o vetor piece em ordem crescente, e a peça sai fina.",
              "The workshop began a blade and hands over its n parts out of order. Leave the array piece in increasing order, and it comes out fine."},
     .hint = {"Qualquer ordenação serve. Por inserção: puxe cada parte para trás enquanto a anterior for maior.",
              "Any sort will do. By insertion: pull each part back while the one before it is larger."},
     .answer = "void on_craft(int *piece, int n)\n{\n    for (int i = 1; i < n; i++) {\n        int part = piece[i];\n        int at = i;\n"
               "        while (at > 0 && piece[at - 1] > part) {\n            piece[at] = piece[at - 1];\n            at--;\n        }\n"
               "        piece[at] = part;\n    }\n}\n"},
};

DrillSet drill_set_news(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
