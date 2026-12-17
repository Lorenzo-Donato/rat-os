// O exemplo mais três ideias de quem acabou a trilha:
// um rato ergue fazendas, dois buscam a madeira que
// elas pedem, e todos lembram, no mural, da última
// migalha vista.
#include "lib.h"

void on_colony_turn(void) {
    if (population() < population_max() &&
        stored() >= price(WORKER) + 6) {
        recruit(WORKER);
    }
}

void deliver(void) {
    int d = beside(nest_x(), nest_y());
    if (d >= 0) {
        drop(d);
    } else {
        walk_to(nest_x(), nest_y());
    }
}

// Ergue uma obra ao lado, e continua ela.
int raise_one(int kind) {
    for (int d = 0; d < 4; d++) {
        int x = my_x() + dx(d);
        int y = my_y() + dy(d);
        if (building_at(x, y) == kind &&
            work_left(x, y) > 0) {
            build(d, kind);
            return 1;
        }
    }
    int d = turn() % 4;
    if (!affordable(kind) || !can_step(d)) {
        return 0;
    }
    build(d, kind);
    return 1;
}

void collect(void) {
    int d = find_beside(CRUMBS);
    int x = nearest_x(CRUMBS);
    int y = nearest_y(CRUMBS);
    if (x >= 0) {
        share(0, x);
        share(1, y);
    } else if (shared(0) > 0) {
        x = shared(0);
        y = shared(1);
    }
    if (d >= 0) {
        gather(d);
    } else if (x >= 0) {
        walk_to(x, y);
    } else {
        walk_to(map_width() - 1 - nest_x(),
                map_height() - 1 - nest_y());
    }
}

// Madeira para a próxima fazenda. 0 se não há trabalho.
int cut_wood(void) {
    if (my_id() % 3 != 0 || my_cargo() > 0) { return 0; }
    if (stock(WOOD) >= cost(FARM, WOOD)) { return 0; }
    int d = find_beside(GROVE);
    if (d >= 0) {
        gather(d);
    } else if (nearest_x(GROVE) >= 0) {
        walk_to(nearest_x(GROVE), nearest_y(GROVE));
    } else {
        return 0;
    }
    return 1;
}

void on_turn_started(void) {
    int foe = enemy_beside();
    if (foe >= 0) {
        attack(foe);
    } else if (my_id() == 1 && raise_one(FARM)) {
        return;
    } else if (my_cargo() == cargo_max() ||
               (my_cargo() > 0 && my_load() != BYTES)) {
        deliver();
    } else if (cut_wood()) {
        return;
    } else {
        collect();
    }
}
