#include "arena/run_code.h"

#include <stdio.h>
#include <string.h>

#include "arena/rivals.h"

/* Whoever runs the rival in a run. It takes a card when the player does
 * and puts the module's program to work; some turns into the round, its
 * level decides how many, it has the task written too. What it plays is
 * C for the RatVM like everybody's, and depends only on the state of the
 * match: played again, it comes out the same. */

typedef struct {
    int farms;
    int workers;
    Module likes[MOD_COUNT - 1];   /* best first */
} Habit;

static const Habit habits[] = {
    {1, 5, {MOD_INNS, MOD_SCHOOL, MOD_TUNNELS, MOD_ATLAS, MOD_WALLS, MOD_SPELLS, MOD_WORKSHOP, MOD_LIBRARY, MOD_BARRACKS, MOD_MONUMENT}},
    {3, 12, {MOD_WORKSHOP, MOD_ATLAS, MOD_LIBRARY, MOD_SPELLS, MOD_INNS, MOD_SCHOOL, MOD_MONUMENT, MOD_TUNNELS, MOD_WALLS, MOD_BARRACKS}},
    {3, 9, {MOD_WALLS, MOD_MONUMENT, MOD_INNS, MOD_LIBRARY, MOD_TUNNELS, MOD_ATLAS, MOD_WORKSHOP, MOD_SCHOOL, MOD_SPELLS, MOD_BARRACKS}},
    {2, 8, {MOD_BARRACKS, MOD_SPELLS, MOD_WORKSHOP, MOD_LIBRARY, MOD_ATLAS, MOD_WALLS, MOD_INNS, MOD_TUNNELS, MOD_SCHOOL, MOD_MONUMENT}},
    {2, 7, {MOD_WALLS, MOD_WORKSHOP, MOD_ATLAS, MOD_INNS, MOD_SCHOOL, MOD_TUNNELS, MOD_SPELLS, MOD_LIBRARY, MOD_BARRACKS, MOD_MONUMENT}},
    {1, 7, {MOD_BARRACKS, MOD_WORKSHOP, MOD_TUNNELS, MOD_INNS, MOD_SCHOOL, MOD_ATLAS, MOD_WALLS, MOD_SPELLS, MOD_LIBRARY, MOD_MONUMENT}},
    {2, 8, {MOD_ATLAS, MOD_LIBRARY, MOD_SCHOOL, MOD_INNS, MOD_TUNNELS, MOD_WALLS, MOD_SPELLS, MOD_WORKSHOP, MOD_BARRACKS, MOD_MONUMENT}},
    {3, 8, {MOD_WORKSHOP, MOD_WALLS, MOD_MONUMENT, MOD_INNS, MOD_SCHOOL, MOD_TUNNELS, MOD_ATLAS, MOD_SPELLS, MOD_LIBRARY, MOD_BARRACKS}},
    {2, 6, {MOD_TUNNELS, MOD_BARRACKS, MOD_SPELLS, MOD_INNS, MOD_SCHOOL, MOD_ATLAS, MOD_WALLS, MOD_WORKSHOP, MOD_LIBRARY, MOD_MONUMENT}},
    {2, 7, {MOD_LIBRARY, MOD_SCHOOL, MOD_WORKSHOP, MOD_INNS, MOD_TUNNELS, MOD_ATLAS, MOD_WALLS, MOD_SPELLS, MOD_BARRACKS, MOD_MONUMENT}},
};

static const Habit *habit_of(int rival)
{
    return &habits[rival >= 0 && rival < (int)(sizeof habits / sizeof habits[0]) ? rival : 0];
}

static const char base[] =
    "#include \"lib.h\"\n"
    "\n"
    "void deliver(void) {\n"
    "    int d = beside(nest_x(), nest_y());\n"
    "    if (d >= 0) { drop(d); }\n"
    "    if (d < 0) { walk_to(nest_x(), nest_y()); }\n"
    "}\n"
    "\n"
    "void collect(int what) {\n"
    "    int d = find_beside(what);\n"
    "    int x = nearest_x(what);\n"
    "    if (d >= 0) {\n"
    "        gather(d);\n"
    "    } else if (x >= 0) {\n"
    "        walk_to(x, nearest_y(what));\n"
    "    } else {\n"
    "        walk_to(map_width() - 1 - nest_x(),\n"
    "                map_height() - 1 - nest_y());\n"
    "    }\n"
    "}\n"
    "\n"
    "// Quanto uma peça vale para este rato. O jogo pergunta\n"
    "// quando ele pisa em uma, e fica a de nota maior.\n"
    "int on_item(int item, int grade) {\n"
    "    int arms = cargo_max() == 0;\n"
    "    if (item == BLADE) { return arms ? 12 + grade : 0; }\n"
    "    if (item == BAG) { return cargo_max() > 1 ? 10 + grade : 0; }\n"
    "    if (item == BOOTS) { return 8 + grade; }\n"
    "    if (item == ARMOR) { return 5 + grade; }\n"
    "    if (item == LAMP) { return 2 + grade; }\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "// Sem carga e sem peça, desvia até o achado mais perto.\n"
    "int go_find(void) {\n"
    "    if (my_item() != 0 || my_cargo() > 0) { return 0; }\n"
    "    int best = -1;\n"
    "    int near = 9;\n"
    "    for (int i = 0; i < finds(); i++) {\n"
    "        int d = distance(find_x(i), find_y(i));\n"
    "        if (d > 0 && d < near && on_item(find_item(i), 0) > 4) {\n"
    "            best = i;\n"
    "            near = d;\n"
    "        }\n"
    "    }\n"
    "    if (best >= 0) { walk_to(find_x(best), find_y(best)); }\n"
    "    return best >= 0;\n"
    "}\n"
    "\n"
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max()\n"
    "        && count(WORKER) < WORKERS && !saving()\n"
    "        && stored() >= price(WORKER) + 4) {\n"
    "        recruit(WORKER);\n"
    "    }\n"
    "}\n"
    "\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_x() < 0 ? -1 : enemy_beside();\n"
    "    if (foe >= 0) {\n"
    "        attack(foe);\n"
    "        return;\n"
    "    }\n"
    "    if (put_up(FARM, FARMS)) { return; }\n"
    "    if (go_find()) { return; }\n"
    "    // Um em cada quatro busca a madeira que falta.\n"
    "    int wood = count(FARM) < FARMS && my_id() / 2 % 4 == 0\n"
    "            && stock(WOOD) < cost(FARM, WOOD);\n"
    "    int what = wood && nearest_x(GROVE) >= 0 ? GROVE : CRUMBS;\n"
    "    int load = wood && what == GROVE ? WOOD : BYTES;\n"
    "    if (my_cargo() == cargo_max()\n"
    "        || (my_cargo() > 0 && my_load() != load)) {\n"
    "        deliver();\n"
    "    } else {\n"
    "        collect(what);\n"
    "    }\n"
    "}\n";

void run_base_code(int rival, char *out, size_t size)
{
    const Habit *h = habit_of(rival);
    snprintf(out, size, "// %s\n#define FARMS %d\n#define WORKERS %d\n%s", rival_at(rival)->name[LANG_PT], h->farms, h->workers, base);
}

void run_rival_project(int rival, const Arena *a, Side side, bool knows_task, Worktree *wt)
{
    static char text[WT_FILE_MAX];
    run_starter_project(wt);
    run_base_code(rival, text, sizeof text);
    wt_write(wt, "bot.c", text);
    for (int m = MOD_NONE + 1; m < MOD_COUNT; m++) {
        if (module_owned(a, side, (Module)m)) {
            module_code((Module)m, CODE_WHOLE, text, sizeof text);
            wt_write(wt, module_file((Module)m), text);
        }
    }
    if (knows_task) {
        task_code(a, side, CODE_WHOLE, text, sizeof text);
        wt_write(wt, RUN_TASK_FILE, text);
    }
}

int run_rival_card(int rival, const Arena *a, Side side)
{
    const int *offer = a->colony[side].run.offer;
    const Habit *h = habit_of(rival);
    for (int k = 0; k < MOD_COUNT - 1; k++) {
        for (int i = 0; i < RUN_CARDS; i++) {
            if (offer[i] != MOD_NONE && offer[i] == (int)h->likes[k]) {
                return i + 1;
            }
        }
    }
    return 0;
}

void run_rival_adapt(BotProgram *p, int rival, const Arena *a, Side side, bool knows_task)
{
    const unsigned modules = a->colony[side].run.modules;
    const uint32_t key = (modules << 5 | (uint32_t)a->round << 2 | (uint32_t)knows_task << 1 | 1u) * 16u + (uint32_t)rival;
    if (p->coached == key && p->ok) {
        return;
    }
    Worktree wt;
    wt_init(&wt);
    run_rival_project(rival, a, side, knows_task, &wt);
    p->locked = bot_locks(a, side);
    bot_build(p, &wt);
    p->coached = key;
    wt_free(&wt);
}
