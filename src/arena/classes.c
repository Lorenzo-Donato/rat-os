#include "arena/rules.h"

/* What only one class of rat can do, besides the numbers of its facts:
 *   worker    may learn another trade, with train();
 *   scout     nearest and route answer it even through the jamming, and
 *             towers do not notice it from afar;
 *   soldier   shelters the allies beside it;
 *   engineer  starts a work for three quarters of the price;
 *   carrier   pays no toll at a pipe;
 *   medic     also cools an overheated head;
 *   slinger   bites from three cells away, in a straight line;
 *   miner     breaks a wall in a turn and gets more stone out of it. */

enum {
    SHELTER = 1,         /* damage a soldier keeps off */
    SCOUT_NOTICED = 1,   /* steps from a tower */
    TRAIN_SHARE = 2,     /* a trade costs the class's price over this */
};

int class_shelter(const Arena *a, int index, int damage)
{
    const Unit *u = &a->units[index];
    int hive = a->field.bug[index].hive;
    bool shell = u->side == SIDE_BUGS && hive >= 0 && (a->evolution.genes[hive] & GENE(G_PLATE));
    const int plate = worn(u, ITEM_ARMOR) + shell + (u->side == SIDE_BUGS && a->field.bug[index].species == BUG_BEETLE);
    damage = damage > plate ? damage - plate : damage > 0;
    for (int d = 0; d < DIR_COUNT && damage > SHELTER && side_is_colony(u->side) && u->kind != UNIT_SOLDIER; d++) {
        int o = arena_unit_at(a, u->x + dir_dx(d), u->y + dir_dy(d));
        if (o >= 0 && a->units[o].side == u->side && a->units[o].kind == UNIT_SOLDIER && a->units[o].stunned == 0) {
            return damage - SHELTER;
        }
    }
    return damage;
}

bool class_noticed(const Unit *u, int distance)
{
    return u->kind != UNIT_SCOUT || distance <= SCOUT_NOTICED;
}

Price class_work_price(Kind who, Price price)
{
    return who == UNIT_ENGINEER ? price_times(price, 3, 4) : price;
}

/* --- learning a trade ------------------------------------------------------------ */

int arena_train_price(Kind kind)
{
    return kind_is_unit(kind) ? (kind_facts(kind)->cost + TRAIN_SHARE - 1) / TRAIN_SHARE : 0;
}

/* At the nest; fighters, at a finished barracks. */
ArenaRefusal class_check_train(const Arena *a, const Unit *u, Kind kind, int x, int y)
{
    int b = arena_building_at(a, x, y);
    bool barracks = b >= 0 && a->buildings[b].side == u->side && a->buildings[b].kind == BUILD_BARRACKS && a->buildings[b].work == 0;
    if (!kind_is_unit(kind)) {
        return REFUSE_BAD_KIND;
    }
    if (u->kind != UNIT_WORKER || kind == UNIT_WORKER) {
        return REFUSE_CLASS;
    }
    if (class_fights(kind) ? !barracks : arena_nest_at(a, x, y) != (int)u->side) {
        return REFUSE_NO_SCHOOL;
    }
    return a->colony[u->side].stored < arena_train_price(kind) ? REFUSE_POOR : REFUSE_NONE;
}

void class_train(Arena *a, Unit *u, Kind kind, int line, ArenaLog *log)
{
    const KindFacts *f = kind_facts(kind);
    const bool *tech = a->colony[u->side].tech;
    int wounds = u->max_hp - u->hp;
    u->kind = kind;
    u->max_hp = f->hp;
    u->hp = f->hp > wounds ? f->hp - wounds : 1;
    u->attack = f->attack + (tech[TECH_TEETH] && class_fights(kind) ? 1 : 0);
    u->cargo_max = f->cargo; /* with none, none; gear_fit adds the rest */
    u->cargo = f->cargo > 0 ? u->cargo : 0;
    gear_fit(a, u);
    ArenaEvent ev = unit_event(u, EV_TRAINED, 0, line);
    ev.other = (int)kind;
    arena_emit(log, ev);
}
