// Quem leu o manual: o mural guarda uma obra por vez,
// ergue uma de cada tipo antes de repetir, e treina um
// engenheiro para pagar menos.
#include "lib.h"

// mural: 0 a obra, 1 e 2 onde, 3 quando começou,
// 10 e 11 a última migalha.
int wanted(void) {
    if (event() == COLD && count(INN) == 0) { return INN; }
    if (event() == SWARM && count(TOWER) == 0) { return TOWER; }
    int list[12] = {FARM, FARM, LAB, FARM, INN, STORE,
                    RADAR, TOWER, BARRACKS, FARM, FARM, TOWER};
    int have[16];
    for (int i = 0; i < 16; i++) { have[i] = count(i); }
    for (int i = 0; i < 12; i++) {
        if (have[list[i]] == 0) { return list[i]; }
        have[list[i]]--;
    }
    return 0;
}

int good_site(int x, int y) {
    if (look(x, y) != FLOOR) { return 0; }
    int open = 0;
    for (int d = 0; d < 4; d++) {
        open += look(x + dx(d), y + dy(d)) == FLOOR;
    }
    return open >= 3;
}

void place(int kind) {
    for (int r = 2; r < 7; r++) {
        for (int a = -r; a <= r; a++) {
            int b = a < 0 ? r + a : r - a;
            int x = nest_x() + a;
            for (int s = -1; s <= 1; s += 2) {
                int y = nest_y() + s * b;
                if ((x + y) % 2 == 0 && good_site(x, y)) {
                    share(0, kind);
                    share(1, x);
                    share(2, y);
                    share(3, turn());
                    return;
                }
            }
        }
    }
}

void on_colony_turn(void) {
    int kind = shared(0);
    if (kind != 0) {
        int here = building_at(shared(1), shared(2));
        int done = here == kind && work_left(shared(1), shared(2)) == 0;
        if (done || turn() - shared(3) > 40) { share(0, 0); }
    }
    int next = wanted();
    if (shared(0) == 0 && next != 0 && stored() >= price(next)) {
        place(next);
    }
    if (!knows(CARTOGRAPHY) && count(LAB) > 0) {
        research(CARTOGRAPHY);
    } else if (population() < population_max() &&
               (shared(0) == 0 || stored() > price(shared(0)) + 6)) {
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

void collect(void) {
    int d = find_beside(CRUMBS);
    int x = nearest_x(CRUMBS);
    int y = nearest_y(CRUMBS);
    if (x >= 0) {
        share(10, x);
        share(11, y);
    } else {
        x = shared(10);
        y = shared(11);
    }
    if (d >= 0) {
        gather(d);
    } else if (x > 0) {
        walk_to(x, y);
    } else {
        walk_to(map_width() - 1 - nest_x(),
                map_height() - 1 - nest_y());
    }
}

void on_turn_started(void) {
    int foe = enemy_beside();
    int home = beside(nest_x(), nest_y());
    if (foe >= 0 && my_kind() != SCOUT) {
        attack(foe);
    } else if (my_cargo() == cargo_max()) {
        deliver();
    } else if (home >= 0 && my_kind() == WORKER && turn() > 20 &&
               count(ENGINEER) == 0 && stored() >= 10) {
        train(home, ENGINEER);
    } else if (shared(0) != 0 && my_cargo() == 0 &&
               (my_kind() == ENGINEER || my_id() % 3 == 0)) {
        int d = beside(shared(1), shared(2));
        if (d >= 0) {
            build(d, shared(0));
        } else {
            walk_to(shared(1), shared(2));
        }
    } else {
        collect();
    }
}
