/* Exercises about one rat: who it is, what it sees and what it does. */
#include "arena/drill_parts.h"

/* --- who am I --------------------------------------------------------------------- */

static void one_worker(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
}

static void four_workers(DrillWorld *w)
{
    w->arena.next_id = drill_between(w, 1, 9);
    for (int i = 0; i < 4; i++) {
        drill_rat(w, UNIT_WORKER);
    }
}

static void three_hurt(DrillWorld *w)
{
    for (int i = 0; i < 3; i++) {
        drill_rat(w, UNIT_WORKER)->hp = 1 + (i + w->number) % 5;
    }
}

static void three_kinds(DrillWorld *w)
{
    static const Kind kinds[] = {UNIT_WORKER, UNIT_SCOUT, UNIT_SOLDIER};
    for (int i = 0; i < 3; i++) {
        drill_rat(w, kinds[(i + w->number) % 3]);
    }
}

static void any_size(DrillWorld *w)
{
    drill_room(w, drill_between(w, 11, 16), drill_between(w, 7, 11));
    drill_rat(w, UNIT_WORKER);
}

static void moved_nest(DrillWorld *w)
{
    Colony *c = drill_home(w);
    w->arena.tile[c->nest_y][c->nest_x] = TILE_FLOOR;
    c->nest_x = drill_between(w, 1, 2);
    c->nest_y = drill_between(w, 1, 6);
    w->arena.tile[c->nest_y][c->nest_x] = TILE_NEST;
    drill_rat(w, UNIT_WORKER);
}

/* Half of the times on the nest's row, or on its column. */
static void lined_up(DrillWorld *w)
{
    const Colony *c = drill_home(w);
    if (w->number % 3 == 0) {
        drill_unit(w, w->side, UNIT_WORKER, c->nest_x, w->number % 2 == 0 ? 1 : 7);
    } else {
        drill_rat(w, UNIT_WORKER);
    }
}

/* --- what is around ------------------------------------------------------------------ */

static void maybe_wall(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    if (w->number % 2 == 0) {
        w->arena.tile[u->y][u->x + 1] = TILE_WALL;
    }
}

static void two_deposits(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    const int less = drill_between(w, 1, 5);
    const bool east = w->number % 2 == 0;
    drill_deposit(w, TILE_CRUMBS, u->x + (east ? 1 : -1), u->y, less + drill_between(w, 1, 4));
    drill_deposit(w, TILE_CRUMBS, u->x - (east ? 1 : -1), u->y, less);
}

static void mixed_deposits(DrillWorld *w)
{
    static const Tile kinds[] = {TILE_CRUMBS, TILE_GROVE, TILE_HEAP, TILE_FLOOR};
    const Unit *u = drill_rat(w, UNIT_WORKER);
    for (int d = 0; d < DIR_COUNT; d++) {
        const Tile t = kinds[(d + w->number) % 4];
        drill_deposit(w, t, u->x + dir_dx(d), u->y + dir_dy(d), t == TILE_FLOOR ? 0 : drill_between(w, 1, 9));
    }
}

static void friend_and_foe(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_SOLDIER);
    const int x = u->x;
    const int y = u->y;
    const int foe = drill_random(w, DIR_COUNT);
    if (w->number % 4 != 3) {
        drill_bug(w, BUG_ANT, x + dir_dx(foe), y + dir_dy(foe));
    }
    const int ally = (foe + drill_between(w, 1, 3)) % DIR_COUNT;
    drill_unit(w, w->side, UNIT_MEDIC, x + dir_dx(ally), y + dir_dy(ally));
}

static void bug_in_sight(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_SCOUT);
    const int x = u->x;
    const int y = u->y;
    if (w->number % 3 != 0) {
        drill_bug(w, BUG_ANT, x - 1, y + (w->number % 2 == 0 ? 1 : -1));
        drill_bug(w, BUG_BEETLE, x, y + (w->number % 2 == 0 ? -1 : 1));
    }
}

static void far_crumbs(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    const int x = u->x;
    const int y = u->y;
    if (w->number % 3 == 0) {
        const int d = drill_random(w, DIR_COUNT);
        drill_deposit(w, TILE_CRUMBS, x + dir_dx(d), y + dir_dy(d), 4);
        return;
    }
    for (int placed = 0; placed < 3;) {
        const int cx = drill_between(w, 4, 9);
        const int cy = drill_between(w, 1, 7);
        if (w->arena.tile[cy][cx] == TILE_FLOOR && arena_unit_at(&w->arena, cx, cy) < 0) {
            drill_deposit(w, TILE_CRUMBS, cx, cy, 5);
            placed++;
        }
    }
}

static void slinger_range(DrillWorld *w)
{
    const Unit *u = drill_unit(w, w->side, UNIT_SLINGER, 5, 4);
    const int x = u->x;
    const int y = u->y;
    const int d = drill_random(w, DIR_COUNT);
    const int away = w->number % 4 == 3 ? 0 : drill_between(w, 1, 2);
    if (away > 0) {
        drill_bug(w, BUG_ANT, x + away * dir_dx(d), y + away * dir_dy(d));
    } else {
        drill_bug(w, BUG_ANT, x + 1, y + 1);
    }
}

/* --- cargo, breath and head --------------------------------------------------------------- */

static void between_nest_and_crumbs(DrillWorld *w)
{
    Unit *u = drill_rat_by_nest(w, w->number % 3 == 0 ? UNIT_CARRIER : UNIT_WORKER);
    if (u->kind == UNIT_CARRIER) { /* its cheeks are bigger, but it does not gather */
        u->cargo = u->cargo_max;
    } else {
        u->cargo = w->number % 2 == 0 ? u->cargo_max : drill_random(w, u->cargo_max);
    }
    drill_deposit(w, TILE_CRUMBS, u->x + 1, u->y, 8);
}

static void some_load(DrillWorld *w)
{
    static const Matter loads[] = {MAT_WOOD, MAT_BYTES, MAT_STONE, MAT_WOOD, MAT_SCRAP};
    Unit *u = drill_rat_by_nest(w, UNIT_WORKER);
    u->cargo = drill_between(w, 1, 3);
    u->load = loads[w->number % 5];
}

static void short_breath(DrillWorld *w)
{
    static const Kind kinds[] = {UNIT_WORKER, UNIT_SCOUT, UNIT_MINER};
    Unit *u = drill_rat(w, kinds[w->number % 3]);
    const int half = arena_breath_max(u) / 2;
    u->breath = w->number % 2 == 0 ? half - drill_between(w, 1, 12) : half + drill_random(w, 15);
}

static void hot_head(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER)->heat = w->number % 2 == 0 ? drill_between(w, 60, 90) : drill_between(w, 0, 59);
}

static void few_steps(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    drill_home(w)->debt = w->number % 2 == 0 ? drill_between(w, 75, 88) : drill_between(w, 0, 30);
}

/* --- the list ---------------------------------------------------------------------------------- */

static const Drill drills[] = {
    {.id = "my_x", .group = DRILL_RAT, .words = "on_turn_started my_x my_y share", .make = one_worker, .board = 2,
     .task = {"Diga onde o rato está: escreva a coluna dele na posição 0 do mural e a linha na posição 1.",
              "Say where the rat is: write its column on place 0 of the board and its row on place 1."},
     .hint = {"share(posição, valor) escreve no mural. A coluna é x, a linha é y.",
              "share(place, value) writes on the board. The column is x, the row is y."},
     .answer = TURN("    share(0, my_x());\n    share(1, my_y());\n")},
    {.id = "my_id", .group = DRILL_RAT, .words = "my_id move", .make = four_workers,
     .task = {"Divida a turma: os ratos de número par andam para EAST e os de número ímpar para WEST.",
              "Split the team: rats with an even number walk EAST and the ones with an odd number WEST."},
     .hint = {"O programa roda uma vez para cada rato. my_id() % 2 é 0 nos pares.",
              "The program runs once for each rat. my_id() % 2 is 0 for the even ones."},
     .answer = TURN("    if (my_id() % 2 == 0) {\n        move(EAST);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "my_hp", .group = DRILL_RAT, .words = "my_hp stay", .make = three_hurt,
     .task = {"Um rato com menos de 3 de vida fica parado de propósito, com stay(). Os outros andam para NORTH.",
              "A rat with less than 3 health stays put on purpose, with stay(). The others walk NORTH."},
     .hint = {"stay() conta como a ação do turno, igual a move().", "stay() counts as the turn's action, just like move()."},
     .answer = TURN("    if (my_hp() < 3) {\n        stay();\n    } else {\n        move(NORTH);\n    }\n")},
    {.id = "my_kind", .group = DRILL_RAT, .words = "my_kind", .make = three_kinds,
     .task = {"Cada classe para um lado: SCOUT anda para NORTH, WORKER para SOUTH. As outras classes não fazem nada.",
              "Each class its way: a SCOUT walks NORTH, a WORKER walks SOUTH. Other classes do nothing."},
     .hint = {"Compare my_kind() com SCOUT e com WORKER.", "Compare my_kind() with SCOUT and with WORKER."},
     .answer = TURN("    if (my_kind() == SCOUT) {\n        move(NORTH);\n    } else if (my_kind() == WORKER) {\n"
                    "        move(SOUTH);\n    }\n")},
    {.id = "turn", .group = DRILL_RAT, .words = "turn", .make = one_worker,
     .task = {"Nos turnos múltiplos de 3 ande para EAST. Nos outros, ande para WEST.",
              "On turns that are multiples of 3 walk EAST. On the others, walk WEST."},
     .hint = {"O resto da divisão por 3 é 0 nos múltiplos de 3.", "The remainder of a division by 3 is 0 for its multiples."},
     .answer = TURN("    if (turn() % 3 == 0) {\n        move(EAST);\n    } else {\n        move(WEST);\n    }\n")},
    {.id = "map_width", .group = DRILL_RAT, .words = "map_width map_height", .make = any_size, .board = 3,
     .task = {"Escreva no mural: na posição 0, quantas colunas o mapa tem; na 1, quantas linhas; na 2, quantas células "
              "ficam dentro da parede da borda, que tem 1 célula de cada lado.",
              "Write on the board: on place 0, how many columns the map has; on 1, how many rows; on 2, how many cells "
              "are inside the border wall, which is 1 cell thick on each side."},
     .hint = {"Tire 2 da largura e 2 da altura antes de multiplicar.", "Take 2 from the width and 2 from the height before multiplying."},
     .answer = TURN("    share(0, map_width());\n    share(1, map_height());\n"
                    "    share(2, (map_width() - 2) * (map_height() - 2));\n")},
    {.id = "nest_x", .group = DRILL_RAT, .words = "nest_x nest_y", .make = moved_nest, .board = 1, .facts = "my_x()|my_y()",
     .task = {"Escreva na posição 0 do mural quantos passos separam o rato do ninho: a diferença das colunas mais a das "
              "linhas, sem sinal.",
              "Write on place 0 of the board how many steps there are from the rat to the nest: the difference of the "
              "columns plus the one of the rows, without a sign."},
     .hint = {"Se a diferença for negativa, troque o sinal antes de somar.", "If a difference is negative, change its sign before adding."},
     .answer = TURN("    int dx = my_x() - nest_x();\n    int dy = my_y() - nest_y();\n"
                    "    if (dx < 0) dx = -dx;\n    if (dy < 0) dy = -dy;\n    share(0, dx + dy);\n")},
    {.id = "move", .group = DRILL_RAT, .words = "move", .make = lined_up, .facts = "my_x()|my_y()|nest_x()|nest_y()",
     .task = {"Volte para casa um passo por vez: enquanto a coluna for outra, ande para o lado do ninho (EAST ou WEST). "
              "Na coluna certa, suba ou desça (NORTH ou SOUTH).",
              "Go home one step at a time: while the column is another one, walk towards the nest's side (EAST or WEST). "
              "On the right column, go up or down (NORTH or SOUTH)."},
     .hint = {"x cresce para EAST e y cresce para SOUTH.", "x grows to the EAST and y grows to the SOUTH."},
     .answer = TURN("    if (my_x() < nest_x()) {\n        move(EAST);\n    } else if (my_x() > nest_x()) {\n        move(WEST);\n"
                    "    } else if (my_y() < nest_y()) {\n        move(SOUTH);\n    } else {\n        move(NORTH);\n    }\n")},

    {.id = "look", .group = DRILL_EYES, .words = "look", .make = maybe_wall, .facts = "my_x()|my_y()|look(my_x() + 1, my_y())",
     .task = {"Se a célula à direita do rato for parede (WALL), ande para NORTH. Senão, ande para EAST.",
              "If the cell at the rat's right is a wall (WALL), walk NORTH. Otherwise, walk EAST."},
     .hint = {"A célula à direita é (my_x() + 1, my_y()).", "The cell at the right is (my_x() + 1, my_y())."},
     .answer = TURN("    if (look(my_x() + 1, my_y()) == WALL) {\n        move(NORTH);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "crumbs", .group = DRILL_EYES, .words = "crumbs gather", .make = two_deposits,
     .facts = "crumbs(my_x() + 1, my_y())|crumbs(my_x() - 1, my_y())",
     .task = {"Há um depósito de migalhas em EAST e outro em WEST. Colha do que tem mais bytes.",
              "There is a deposit of crumbs to the EAST and another to the WEST. Gather from the one with more bytes."},
     .hint = {"Compare crumbs() das duas células vizinhas e use gather() na direção da maior.",
              "Compare crumbs() of the two cells beside the rat and gather() in the direction of the larger."},
     .answer = TURN("    if (crumbs(my_x() + 1, my_y()) > crumbs(my_x() - 1, my_y())) {\n        gather(EAST);\n    } else {\n"
                    "        gather(WEST);\n    }\n")},
    {.id = "left_at", .group = DRILL_EYES, .words = "left_at", .make = mixed_deposits, .board = 4,
     .facts = "left_at(my_x(), my_y() - 1)|left_at(my_x() + 1, my_y())",
     .task = {"Escreva nas posições 0 a 3 do mural quanto sobra nas células NORTH, EAST, SOUTH e WEST do rato, nessa ordem. "
              "Há migalhas, bosque e monte de sucata, e crumbs() só conta migalhas.",
              "Write on places 0 to 3 of the board how much is left on the cells NORTH, EAST, SOUTH and WEST of the rat, in "
              "that order. There are crumbs, a grove and a heap of scrap, and crumbs() only counts crumbs."},
     .hint = {"NORTH vale 0, EAST 1, SOUTH 2 e WEST 3: dois vetores com dx e dy resolvem com um laço.",
              "NORTH is 0, EAST 1, SOUTH 2 and WEST 3: two arrays with dx and dy solve it in one loop."},
     .answer = TURN("    int dx[4] = {0, 1, 0, -1};\n    int dy[4] = {-1, 0, 1, 0};\n    for (int d = 0; d < 4; d++) {\n"
                    "        share(d, left_at(my_x() + dx[d], my_y() + dy[d]));\n    }\n")},
    {.id = "unit_at", .group = DRILL_EYES, .words = "unit_at attack", .make = friend_and_foe,
     .facts = "unit_at(my_x(), my_y() - 1)|unit_at(my_x() + 1, my_y())|unit_at(my_x(), my_y() + 1)|unit_at(my_x() - 1, my_y())",
     .task = {"O soldado tem gente em volta. Ataque (attack) na direção em que há um ENEMY ao lado. Nunca ataque um ALLY. "
              "O médico roda o mesmo programa e não ataca: só um SOLDIER deve atacar.",
              "The soldier has company. Attack in the direction with an ENEMY beside it. Never attack an ALLY. The medic "
              "runs the same program and does not attack: only a SOLDIER should."},
     .hint = {"Olhe as quatro células vizinhas com unit_at() e compare com ENEMY.",
              "Look at the four cells around with unit_at() and compare them with ENEMY."},
     .answer = TURN("    if (my_kind() != SOLDIER) {\n        return;\n    }\n    int dx[4] = {0, 1, 0, -1};\n    int dy[4] = {-1, 0, 1, 0};\n"
                    "    for (int d = 0; d < 4; d++) {\n        if (unit_at(my_x() + dx[d], my_y() + dy[d]) == ENEMY) {\n"
                    "            attack(d);\n        }\n    }\n")},
    {.id = "enemy_x", .group = DRILL_EYES, .words = "enemy_x enemy_y", .make = bug_in_sight, .board = 3,
     .task = {"Escreva no mural onde está o inimigo à vista mais perto: coluna na posição 0 e linha na posição 1. Na posição "
              "2, escreva 1 se há algum à vista e 0 se não há.",
              "Write on the board where the nearest enemy in sight is: column on place 0 and row on place 1. On place 2, "
              "write 1 if there is one in sight and 0 if there is none."},
     .hint = {"Sem inimigo à vista, as duas funções respondem -1.", "With no enemy in sight, both functions answer -1."},
     .answer = TURN("    share(0, enemy_x());\n    share(1, enemy_y());\n    share(2, enemy_x() >= 0);\n")},
    {.id = "nearest_x", .group = DRILL_EYES, .words = "nearest_x nearest_y", .make = far_crumbs,
     .facts = "my_x()|my_y()|nearest_x(CRUMBS)|nearest_y(CRUMBS)",
     .task = {"Vá até a migalha mais perto (CRUMBS): primeiro acerte a coluna, depois a linha. Se ela já estiver ao lado, "
              "colha na direção dela em vez de andar.",
              "Go to the nearest crumbs (CRUMBS): first match the column, then the row. If they are already beside the rat, "
              "gather in their direction instead of walking."},
     .hint = {"Decida a direção uma vez só. A distância é |dx| + |dy|: com 1, use gather(); senão, move().",
              "Decide the direction only once. The distance is |dx| + |dy|: at 1, use gather(); otherwise, move()."},
     .answer = TURN("    int dx = nearest_x(CRUMBS) - my_x();\n    int dy = nearest_y(CRUMBS) - my_y();\n    int dir;\n"
                    "    if (dx > 0) {\n        dir = EAST;\n    } else if (dx < 0) {\n        dir = WEST;\n"
                    "    } else if (dy > 0) {\n        dir = SOUTH;\n    } else {\n        dir = NORTH;\n    }\n"
                    "    if (dx * dx + dy * dy == 1) {\n        gather(dir);\n    } else {\n        move(dir);\n    }\n")},
    {.id = "aim", .group = DRILL_EYES, .words = "aim", .make = slinger_range,
     .task = {"O atirador alcança longe. Se há um alvo na linha de tiro, ataque na direção certa. Se não há, ande para NORTH.",
              "The slinger reaches far. If there is a target in the line of fire, attack in the right direction. If there is "
              "none, walk NORTH."},
     .hint = {"aim() já responde a direção, ou -1. Guarde a resposta numa variável.",
              "aim() already answers the direction, or -1. Keep the answer in a variable."},
     .answer = TURN("    int dir = aim();\n    if (dir >= 0) {\n        attack(dir);\n    } else {\n        move(NORTH);\n    }\n")},

    {.id = "my_cargo", .group = DRILL_HANDS, .words = "my_cargo cargo_max drop", .make = between_nest_and_crumbs,
     .task = {"O ninho está em WEST e as migalhas em EAST. Com a bochecha cheia, entregue no ninho com drop(). Senão, colha.",
              "The nest is to the WEST and the crumbs to the EAST. With full cheeks, deliver to the nest with drop(). "
              "Otherwise, gather."},
     .hint = {"Cheia é quando my_cargo() chega a cargo_max(), que muda com a classe.",
              "Full is when my_cargo() reaches cargo_max(), which changes with the class."},
     .answer = TURN("    if (my_cargo() == cargo_max()) {\n        drop(WEST);\n    } else {\n        gather(EAST);\n    }\n")},
    {.id = "my_load", .group = DRILL_HANDS, .words = "my_load", .make = some_load,
     .task = {"O rato está ao lado do ninho, que fica em WEST. Entregue só se a carga for madeira (WOOD). Com outra coisa, "
              "ande para EAST.",
              "The rat is beside the nest, which is to the WEST. Deliver only if the load is WOOD. With anything else, walk EAST."},
     .hint = {"my_load() responde BYTES, WOOD, STONE ou SCRAP.", "my_load() answers BYTES, WOOD, STONE or SCRAP."},
     .answer = TURN("    if (my_load() == WOOD) {\n        drop(WEST);\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "breath", .group = DRILL_HANDS, .words = "breath breath_max", .make = short_breath,
     .task = {"Com menos da metade do fôlego cheio da classe, descanse. Senão, ande para EAST.",
              "With less than half of the class's full breath, rest. Otherwise, walk EAST."},
     .hint = {"Compare breath() * 2 com breath_max(): assim a divisão não perde a metade.",
              "Compare breath() * 2 with breath_max(): that way the division does not lose a half."},
     .answer = TURN("    if (breath() * 2 < breath_max()) {\n        stay();\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "heat", .group = DRILL_HANDS, .words = "heat", .make = hot_head,
     .task = {"Pensar muito esquenta a cabeça. Com 60 ou mais de calor, fique parado. Com menos, ande para EAST.",
              "Thinking hard heats the head. With 60 or more of heat, stay put. With less, walk EAST."},
     .hint = {"heat() vai de 0 a 100.", "heat() goes from 0 to 100."},
     .answer = TURN("    if (heat() >= 60) {\n        stay();\n    } else {\n        move(EAST);\n    }\n")},
    {.id = "steps_left", .group = DRILL_HANDS, .words = "steps_left", .make = few_steps,
     .task = {"A dívida de memória às vezes come os passos do turno. Se sobram menos de 3000 passos, poupe: fique parado. "
              "Senão, ande para EAST.",
              "Memory debt sometimes eats the turn's steps. If fewer than 3000 steps are left, save them: stay put. "
              "Otherwise, walk EAST."},
     .hint = {"steps_left() diminui enquanto o programa roda: pergunte logo no começo.",
              "steps_left() goes down as the program runs: ask right at the start."},
     .answer = TURN("    if (steps_left() < 3000) {\n        stay();\n    } else {\n        move(EAST);\n    }\n")},
};

DrillSet drill_set_rat(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
