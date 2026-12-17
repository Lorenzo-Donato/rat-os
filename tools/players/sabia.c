// Vence pelo saber: pesquisa tudo e faz três peças
// finas. Escolhe a ordenação pelo jeito da pilha, e
// devolve o vetor que pediu com malloc.
#include "lib.h"

// mural: 0 a obra, 1 e 2 onde, 3 quando começou, 4 o
// material que falta.
int wanted(void) {
    int list[6] = {FARM, FARM, LAB, WORKSHOP, FARM, FARM};
    int have[16];
    for (int i = 0; i < 16; i++) { have[i] = count(i); }
    for (int i = 0; i < 6; i++) {
        if (have[list[i]] == 0) { return list[i]; }
        have[list[i]]--;
    }
    return 0;
}

int missing(int kind) {
    for (int m = WOOD; m <= SCRAP; m++) {
        if (stock(m) < cost(kind, m)) { return m; }
    }
    return 0;
}

void insertion(int *v, int n) {
    for (int i = 1; i < n; i++) {
        int held = v[i];
        int k = i - 1;
        while (k >= 0 && v[k] > held) {
            v[k + 1] = v[k];
            k--;
        }
        v[k + 1] = held;
    }
}

// Poucos valores: contar custa uma passada.
void counting(int *v, int n, int most) {
    int *seen = calloc(most + 1, sizeof(int));
    for (int i = 0; i < n; i++) { seen[v[i]]++; }
    int at = 0;
    for (int k = 0; k <= most; k++) {
        while (seen[k] > 0) {
            v[at++] = k;
            seen[k]--;
        }
    }
    free(seen);
}

void on_craft(int *piece, int n) {
    int falls = 0;
    int most = 0;
    for (int i = 0; i < n; i++) {
        falls += i > 0 && piece[i - 1] > piece[i];
        if (piece[i] > most) { most = piece[i]; }
    }
    if (falls < n / 5) {
        insertion(piece, n);
    } else {
        counting(piece, n, most);
    }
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
    adopt(SCHOLARS);
    int kind = shared(0);
    if (kind != 0) {
        int here = building_at(shared(1), shared(2));
        int done = here == kind && work_left(shared(1), shared(2)) == 0;
        if (done || turn() - shared(3) > 60) { share(0, 0); }
    }
    int next = wanted();
    share(4, next != 0 ? missing(next) : 0);
    if (count(WORKSHOP) > 0 && crafting() == 0) {
        // Uma de cada: 5 guarda as que já saíram.
        int next = BAG + shared(5) % 3;
        if (next == BLADE) { next = LAMP; }
        if (next == ARMOR) { next = BOOTS; }
        if (stock(WOOD) > 3 && stock(STONE) > 0 && stock(SCRAP) > 1) {
            craft(next);
            share(5, shared(5) + 1);
        }
    }
    for (int t = CARTOGRAPHY; t <= FAST_CLOCK && count(LAB) > 0; t++) {
        if (!knows(t) && stored() >= 20) { research(t); }
    }
    if (shared(0) == 0 && next != 0 && affordable(next)) {
        place(next);
    } else if (population() < population_max() && population() < 12
               && stored() > price(WORKER) + (population() > 6 ? 20 : 4)) {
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

int tile_of(int material) {
    if (material == WOOD) { return GROVE; }
    if (material == STONE) { return WALL; }
    if (material == SCRAP) { return HEAP; }
    return CRUMBS;
}

void collect(int material) {
    int what = tile_of(material);
    int d = find_beside(what);
    if (d >= 0 && what == WALL) {
        int x = my_x() + dx(d);
        int y = my_y() + dy(d);
        if (x == 0 || y == 0 || x == map_width() - 1 || y == map_height() - 1) { d = -1; }
    }
    if (d >= 0 && what == WALL) {
        dig(d);
    } else if (d >= 0) {
        gather(d);
    } else if (nearest_x(what) >= 0) {
        walk_to(nearest_x(what), nearest_y(what));
    } else {
        walk_to(map_width() - 1 - nest_x(), map_height() - 1 - nest_y());
    }
}

void on_turn_started(void) {
    int foe = aim();
    int want = my_id() % 3 != 0 ? shared(4) : BYTES;
    if (foe >= 0) {
        attack(foe);
    } else if (my_cargo() == cargo_max() ||
               (my_cargo() > 0 && my_load() != want)) {
        deliver();
    } else if (shared(0) != 0 && my_cargo() == 0 &&
               my_id() % 3 == 0) {
        int d = beside(shared(1), shared(2));
        if (d >= 0) {
            build(d, shared(0));
        } else {
            walk_to(shared(1), shared(2));
        }
    } else {
        collect(want);
    }
}
