/* Exercises about insects, allies, the ways to win and the tasks of a run. */
#include "arena/drill_parts.h"

/* --- the field ---------------------------------------------------------------------- */

static void one_insect(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    const int x = u->x;
    const int y = u->y;
    if (w->number % 4 != 3) {
        drill_bug(w, (Species)(1 + w->number % (BUG_COUNT - 1)), x + 1, y);
    }
}

static void hole_in_the_wall(DrillWorld *w)
{
    Arena *a = &w->arena;
    drill_rat(w, UNIT_SCOUT);
    if (w->number % 4 == 3) {
        return;
    }
    int x;
    int y;
    do {
        x = drill_between(w, 4, 7);
        y = drill_between(w, 1, 7);
    } while (arena_unit_at(a, x, y) >= 0);
    a->spawn_x[0] = x;
    a->spawn_y[0] = y;
    a->spawn_count = 1;
    a->field.hive[0].level = drill_random(w, 4);
    a->evolution.genes[0] = GENE(drill_random(w, 3)) | GENE(drill_between(w, 3, 8));
}

static void carrier_beside(DrillWorld *w)
{
    const Unit *u = drill_rat(w, UNIT_WORKER);
    const int x = u->x;
    const int y = u->y;
    const int carrier = drill_random(w, DIR_COUNT);
    const int other = (carrier + drill_between(w, 1, 3)) % DIR_COUNT;
    w->arena.units[arena_unit_at(&w->arena, x, y)].cargo = 2;
    drill_unit(w, w->side, UNIT_SCOUT, x + dir_dx(other), y + dir_dy(other));
    if (w->number % 4 != 3) {
        drill_unit(w, w->side, UNIT_CARRIER, x + dir_dx(carrier), y + dir_dy(carrier));
    }
}

static void ways_to_win(DrillWorld *w)
{
    drill_rat(w, UNIT_WORKER);
    FieldStats *f = &w->arena.field.side[w->side];
    f->sectors = drill_random(w, 8);
    f->holding = f->sectors >= 5 ? drill_between(w, 1, 5) : 0;
    f->prosperous = drill_random(w, 9);
}

static void rival_seat(DrillWorld *w)
{
    w->side = SIDE_RIVAL;
    drill_room(w, ROOM_W, ROOM_H);
    w->arena.evolution.lesson = w->number;
    const Unit *u = drill_rat(w, UNIT_WORKER);
    drill_deposit(w, TILE_CRUMBS, u->x - 1, u->y, 5);
}

/* --- tasks of a run --------------------------------------------------------------------------- */

static void four_marks(DrillWorld *w)
{
    Arena *a = &w->arena;
    static const int8_t at[4][2] = {{4, 2}, {8, 6}, {5, 6}, {8, 2}};
    a->run = true;
    a->task = (Task){.kind = TASK_SEQUENCE, .want = WANT_ALL, .first = FIRST_ANY, .marks = 4, .prize = 5};
    for (int i = 0; i < 4; i++) {
        const int from = (i + w->number) % 4;
        a->task.x[i] = at[from][0];
        a->task.y[i] = at[from][1];
        a->task.value[i] = drill_between(w, 1, 60);
    }
}

static void numbers_to_add(DrillWorld *w)
{
    four_marks(w);
    w->arena.task.marks = drill_between(w, 2, 4);
    drill_unit(w, w->side, UNIT_WORKER, 6, 4);
}

static void on_a_mark(DrillWorld *w)
{
    four_marks(w);
    const Task *t = &w->arena.task;
    int *lit = drill_home(w)->run.lit;
    for (int i = 0; i < t->marks; i++) {
        lit[i] = i == 3 ? 0 : drill_random(w, 2);
    }
    for (int i = 0; i < 2; i++) {
        drill_unit(w, w->side, UNIT_WORKER, t->x[i], t->y[i]);
    }
    drill_unit(w, w->side, UNIT_WORKER, 6, 4);
}

static void next_mark(DrillWorld *w)
{
    four_marks(w);
    const Task *t = &w->arena.task;
    RunSide *r = &drill_home(w)->run;
    r->lit[1] = w->number % 2;
    r->solved = w->number % 5 == 4 ? w->arena.turn : 0;
    drill_unit(w, w->side, UNIT_WORKER, 6, drill_between(w, 3, 5));
    if (w->number % 3 != 0) {
        drill_unit(w, w->side, UNIT_WORKER, t->x[0], t->y[0]);
    }
}

/* --- the list ------------------------------------------------------------------------------------ */

static const Drill drills[] = {
    {.id = "species_at", .group = DRILL_FIELD, .words = "species_at", .make = one_insect, .facts = "species_at(my_x() + 1, my_y())",
     .task = {"Que inseto está em EAST? Diante de uma aranha (SPIDER) ou de um corruptor (CORRUPTOR), recue para WEST. De qualquer outro, "
              "ataque. Sem inseto, fique parado.",
              "Which insect is to the EAST? Facing a SPIDER or a CORRUPTOR, back off to the WEST. Attack any other. With no insect, stay "
              "put."},
     .hint = {"species_at() é 0 quando a célula à vista não tem inseto.", "species_at() is 0 when the cell in sight has no insect."},
     .answer = TURN("    int species = species_at(my_x() + 1, my_y());\n    if (species == SPIDER || species == CORRUPTOR) {\n"
                    "        move(WEST);\n    } else if (species > 0) {\n        attack(EAST);\n    }\n")},
    {.id = "hive_at", .group = DRILL_FIELD, .words = "hive_at genes_at", .make = hole_in_the_wall, .board = 2,
     .task = {"Procure o ninho de insetos entre as células à vista. Escreva na posição 0 do mural o que hive_at() responde nele e, na 1, os "
              "genes dele. Sem ninho à vista, escreva 0 nas duas.",
              "Look for the insect nest among the cells in sight. Write on place 0 of the board what hive_at() answers for it and, on 1, its "
              "genes. With no nest in sight, write 0 on both."},
     .hint = {"Dois laços percorrem o mapa. hive_at() só é maior que 0 onde há um ninho.",
              "Two loops go through the map. hive_at() is only greater than 0 where there is a nest."},
     .answer = TURN("    int level = 0;\n    int genes = 0;\n    for (int y = 0; y < map_height(); y++) {\n"
                    "        for (int x = 0; x < map_width(); x++) {\n            if (hive_at(x, y) > 0) {\n"
                    "                level = hive_at(x, y);\n                genes = genes_at(x, y);\n            }\n        }\n    }\n"
                    "    share(0, level);\n    share(1, genes);\n")},
    {.id = "ally_kind", .group = DRILL_FIELD, .words = "ally_kind", .make = carrier_beside,
     .task = {"O operário tem carga e aliados em volta. Se um dos vizinhos é um carregador (CARRIER), entregue a carga na direção dele. Sem "
              "carregador, fique parado. Os outros ratos não fazem nada.",
              "The worker has cargo and allies around. If one of its neighbors is a CARRIER, hand the cargo over in its direction. With no "
              "carrier, stay put. The other rats do nothing."},
     .hint = {"drop(dir) também entrega a um aliado. Confira my_kind() para só o WORKER agir.",
              "drop(dir) also delivers to an ally. Check my_kind() so that only the WORKER acts."},
     .answer = TURN("    if (my_kind() != WORKER) {\n        return;\n    }\n    int dx[4] = {0, 1, 0, -1};\n    int dy[4] = {-1, 0, 1, 0};\n"
                    "    for (int d = 0; d < 4; d++) {\n        if (ally_kind(my_x() + dx[d], my_y() + dy[d]) == CARRIER) {\n"
                    "            drop(d);\n        }\n    }\n")},
    {.id = "controlled", .group = DRILL_FIELD, .words = "controlled occupation prosperity", .make = ways_to_win, .board = 2,
     .task = {"A colônia vence por território ou por economia. Escreva na posição 0 do mural 1 se ela domina 5 setores ou mais, ou 0 se não. "
              "Na posição 1, a maior das duas sequências de turnos: a de ocupação ou a de prosperidade.",
              "The colony may win by territory or by economy. Write on place 0 of the board 1 if it holds 5 sectors or more, or 0 if not. On "
              "place 1, the longer of the two streaks of turns: occupation or prosperity."},
     .hint = {"controlled() conta setores; occupation() e prosperity() contam turnos seguidos.",
              "controlled() counts sectors; occupation() and prosperity() count turns in a row."},
     .answer = TURN("    share(0, controlled() >= 5);\n    if (occupation() > prosperity()) {\n        share(1, occupation());\n    } else {\n"
                    "        share(1, prosperity());\n    }\n")},
    {.id = "opening", .group = DRILL_FIELD, .words = "opening", .make = rival_seat,
     .task = {"Aqui você programa a rival, que aprende planos. No plano 1 (defesa) o rato fica parado; no plano 2 (expansão) anda para NORTH; "
              "nos outros, colhe em WEST. Na sua colônia, opening() é sempre 0.",
              "Here you program the rival, which learns plans. On plan 1 (defense) the rat stays put; on plan 2 (expansion) it walks NORTH; on "
              "the others, it gathers to the WEST. In your own colony, opening() is always 0."},
     .hint = {"Guarde opening() numa variável e compare com 1 e com 2.", "Keep opening() in a variable and compare it with 1 and with 2."},
     .answer = TURN("    int plan = opening();\n    if (plan == 1) {\n        stay();\n    } else if (plan == 2) {\n        move(NORTH);\n"
                    "    } else {\n        gather(WEST);\n    }\n")},

    {.id = "marks", .group = DRILL_TASKS, .words = "marks mark_value", .make = numbers_to_add, .board = 1,
     .facts = "mark_value(0)|mark_value(1)",
     .task = {"Numa run, cada rodada põe marcas numeradas no mapa. Some os números pares e escreva o total na posição 0 do mural.",
              "In a run, each round puts numbered marks on the map. Add up the even numbers and write the total on place 0 of the board."},
     .hint = {"As marcas vão de 0 a marks() - 1.", "Marks go from 0 to marks() - 1."},
     .answer = TURN("    int sum = 0;\n    for (int i = 0; i < marks(); i++) {\n        if (mark_value(i) % 2 == 0) {\n"
                    "            sum += mark_value(i);\n        }\n    }\n    share(0, sum);\n")},
    {.id = "press", .group = DRILL_TASKS, .words = "on_task press mark_x mark_y mark_done", .make = on_a_mark,
     .facts = "my_x()|my_y()|mark_x(0)|mark_y(0)|mark_done(0)",
     .task = {"on_task roda antes do resto enquanto a tarefa está aberta. Nela, o rato que está em cima de uma marca ainda não feita aperta a "
              "marca. Os outros seguem para on_turn_started.",
              "on_task runs before the rest while the task is open. In it, a rat standing on a mark that is not done yet presses it. The others "
              "go on to on_turn_started."},
     .hint = {"Procure a marca com mark_x(i) == my_x() e mark_y(i) == my_y().", "Look for the mark with mark_x(i) == my_x() and mark_y(i) == my_y()."},
     .given = TURN("    move(NORTH);\n"),
     .answer = "void on_task(void)\n{\n    for (int i = 0; i < marks(); i++) {\n"
               "        if (mark_x(i) == my_x() && mark_y(i) == my_y() && !mark_done(i)) {\n            press();\n        }\n    }\n}\n"},
    {.id = "toward", .group = DRILL_TASKS, .words = "toward mark_taken task_open", .make = next_mark,
     .facts = "mark_taken(0)|mark_done(1)|toward(mark_x(0), mark_y(0))",
     .task = {"Com a tarefa aberta, ande um passo até a primeira marca que não está feita nem ocupada por um rato seu. Com a tarefa resolvida, "
              "fique parado.",
              "With the task open, walk one step towards the first mark that is neither done nor taken by a rat of yours. With the task solved, "
              "stay put."},
     .hint = {"toward(x, y) responde a direção do primeiro passo, ou -1. Pare no primeiro índice que serve.",
              "toward(x, y) answers the direction of the first step, or -1. Stop at the first index that fits."},
     .answer = TURN("    if (!task_open()) {\n        return;\n    }\n    for (int i = 0; i < marks(); i++) {\n"
                    "        if (!mark_done(i) && !mark_taken(i)) {\n            int dir = toward(mark_x(i), mark_y(i));\n"
                    "            if (dir >= 0) {\n                move(dir);\n            }\n            return;\n        }\n    }\n")},
};

DrillSet drill_set_field(void)
{
    return (DrillSet){drills, (int)(sizeof drills / sizeof drills[0])};
}
