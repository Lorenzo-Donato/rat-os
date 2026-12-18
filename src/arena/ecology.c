#include "arena/rules.h"
#include "core/i18n.h"

#include <stdlib.h>

/* Insects pay for births, traps and adaptation out of finite local food.
 * No global RNG draws: a nest is paired with its reflection on the map. */
const char *species_name(Species species)
{
    static const char *const names[BUG_COUNT][LANG_COUNT] = {
        {"-", "-"}, {"Aranha", "Spider"}, {"Cupim", "Termite"}, {"Besouro", "Beetle"},
        {"Formiga", "Ant"}, {"Mariposa", "Moth"}, {"Corruptor", "Corruptor"}
    };
    return names[species > 0 && species < BUG_COUNT ? species : 0][i18n_lang()];
}

const char *component_name(Species species)
{
    static const char *const names[BUG_COUNT][LANG_COUNT] = {
        {"-", "-"}, {"Seda", "Silk"}, {"Mandíbula", "Mandible"}, {"Quitina", "Chitin"},
        {"Feromônio", "Pheromone"}, {"Antena", "Antenna"}, {"Núcleo", "Core"}
    };
    return names[species > 0 && species < BUG_COUNT ? species : 0][i18n_lang()];
}

static int home_of(const Arena *a, int x, int y)
{
    int best = -1;
    int near = ARENA_MAX_W + ARENA_MAX_H;
    for (int i = 0; i < a->spawn_count; i++) {
        int d = abs(x - a->spawn_x[i]) + abs(y - a->spawn_y[i]);
        if (d < near) {
            best = i;
            near = d;
        }
    }
    return best;
}

void ecology_birth(Arena *a, int slot)
{
    Insect *b = &a->field.bug[slot];
    Unit *u = &a->units[slot];
    *b = (Insect){0};
    if (u->side != SIDE_BUGS) return;
    b->hive = home_of(a, u->x, u->y);
    b->born = b->last_trap = a->turn;
    b->species = 1 + (int)((a->seed + (unsigned)(a->turn / 15) + (unsigned)(b->hive / 2)) % (BUG_COUNT - 1));
    if (b->hive >= 0) {
        const Hive *h = &a->field.hive[b->hive];
        if (h->pressure >= 4) {
            /* A raid calls for sentries, repeated extraction for demolition. */
            b->species = h->rally_until > a->turn ? BUG_TERMITE : h->level ? BUG_SPIDER : BUG_ANT;
        }
        u->max_hp += h->level;
    }
    u->max_hp += b->species == BUG_BEETLE ? 2 : 0;
    u->hp = u->max_hp;
}

void ecology_loot(Arena *a, int slot, Side side, ArenaLog *log)
{
    const Unit *u = &a->units[slot];
    const Insect *b = &a->field.bug[slot];
    if (b->species <= 0 || b->species >= BUG_COUNT) return;
    if (b->hive >= 0) {
        Hive *h = &a->field.hive[b->hive];
        if (h->pressure < 10) h->pressure += 2;
    }
    int *stock = &a->field.side[side].components[b->species];
    if (*stock >= 6) return;
    (*stock)++;
    arena_emit(log, (ArenaEvent){.kind = EV_COMPONENT, .side = side, .unit = -1, .other = b->species,
               .x = u->x, .y = u->y, .value = *stock});
}

static void forage(Arena *a, int i, int radius)
{
    Hive *h = &a->field.hive[i];
    if (h->biomass >= 15) return;
    for (int r = 1; r <= radius; r++) {
        for (int dx = -r; dx <= r; dx++) {
            for (int sign = -1; sign <= 1; sign += 2) {
                int x = a->spawn_x[i] + (i % 2 ? -dx : dx);
                int y = a->spawn_y[i] + (i % 2 ? -sign : sign) * (r - abs(dx));
                if (!arena_in_bounds(a, x, y) || a->tile[y][x] != TILE_CRUMBS || a->amount[y][x] <= 1) continue;
                a->amount[y][x]--;
                h->biomass += 2;
                return;
            }
        }
    }
}

/* A living forager can found a daughter hive at its actual position.
 * It receives half the investment. The other half is construction cost.
 * The map's four-site limit and the global insect cap still apply. */
static bool settle(Arena *a, int i, ArenaLog *log)
{
    Hive *h = &a->field.hive[i];
    if (a->spawn_count >= ARENA_MAX_SPAWNS || h->biomass < 8 || !h->level ||
        h->pressure > 2 || a->turn - h->last_spawn < 12) return false;
    for (int k = 0; k < a->unit_count; k++) {
        const Unit *u = &a->units[k];
        if (!u->alive || u->side != SIDE_BUGS || a->field.bug[k].hive != i ||
            a->tile[u->y][u->x] != TILE_FLOOR || arena_trap_at(a, u->x, u->y) >= 0) continue;
        bool clear = true;
        for (int j = 0; j < a->spawn_count; j++) {
            if (abs(u->x - a->spawn_x[j]) + abs(u->y - a->spawn_y[j]) < 4) clear = false;
        }
        for (int j = 0; j < COLONIES; j++) {
            if (abs(u->x - a->colony[j].nest_x) + abs(u->y - a->colony[j].nest_y) < 6) clear = false;
        }
        if (!clear) continue;
        int site = a->spawn_count++;
        a->spawn_x[site] = u->x;
        a->spawn_y[site] = u->y;
        a->field.hive[site] = (Hive){.biomass = 4, .last_spawn = a->turn};
        a->field.bug[k].hive = site;
        h->biomass -= 8;
        h->last_spawn = a->turn;
        arena_emit(log, unit_event(u, EV_SETTLED, 4, 0));
        return true;
    }
    return false;
}

static void develop(Arena *a, int i, ArenaLog *log)
{
    Hive *h = &a->field.hive[i];
    const int x = a->spawn_x[i], y = a->spawn_y[i];
    if (a->tile[y][x] != TILE_FLOOR) return;
    if (a->turn % 12 == 0) {
        /* Dormant nests cannot deplete a map. */
        for (int j = 0; j < a->unit_count; j++) {
            if (a->units[j].alive && a->units[j].side == SIDE_BUGS && a->field.bug[j].hive == i) {
                forage(a, i, 5 + 2 * h->level);
                break;
            }
        }
    }
    for (int k = 0; k < log->count; k++) {
        const ArenaEvent *e = &log->events[k];
        if ((e->kind == EV_GATHERED || e->kind == EV_QUARRIED) && abs(x - e->x) + abs(y - e->y) <= 5 + h->level) {
            if (h->pressure < 12) h->pressure++;
            h->rally_x = e->x;
            h->rally_y = e->y;
            h->rally_until = a->turn + 8;
        }
    }
    if (a->turn % 20 == 0 && h->pressure > 0) h->pressure--;
    if (a->turn % 30 == 0 && settle(a, i, log)) return;
    if (a->turn % 30 == 0 && h->pressure >= 2 && h->level < 2 && h->biomass >= 5) {
        h->level++;
        h->biomass -= 4;
        a->field.mutations++;
        arena_emit(log, (ArenaEvent){.kind = EV_MUTATION, .side = SIDE_BUGS, .unit = -1, .x = x, .y = y, .value = h->level});
    }
}

/* Dig a shortcut. Loose rubble slows the first trespasser like glue,
 * then settles. No wall is added, even if the trap limit is reached. */
static bool excavate(Arena *a, const Unit *u, ArenaLog *log)
{
    for (int d = 0; d < DIR_COUNT; d++) {
        int x = u->x + dir_dx(d), y = u->y + dir_dy(d);
        if (x <= 0 || y <= 0 || x >= a->w - 1 || y >= a->h - 1 || a->tile[y][x] != TILE_WALL) continue;
        if (a->tile[y + dir_dy(d)][x + dir_dx(d)] != TILE_FLOOR) continue;
        a->tile[y][x] = TILE_FLOOR;
        a->amount[y][x] = 0;
        traps_biological(a, TRAP_GLUE, x, y);
        arena_emit(log, (ArenaEvent){.kind = EV_DUG, .side = SIDE_BUGS, .unit = u->id, .x = x, .y = y});
        return true;
    }
    return false;
}

void ecology_tick(Arena *a, ArenaLog *log)
{
    static const TrapKind trap[BUG_COUNT] = {TRAP_NONE, TRAP_GLUE, TRAP_ROT, TRAP_SPIKE, TRAP_THIEF, TRAP_NOISE, TRAP_ROT};
    const int sites = a->spawn_count;
    for (int i = 0; i < sites; i++) develop(a, i, log);
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        Insect *b = &a->field.bug[i];
        if (!u->alive || u->side != SIDE_BUGS || b->hive < 0 || u->stunned > 0) continue;
        Hive *h = &a->field.hive[b->hive];
        if (b->rank == 0 && a->turn - b->born >= 14 && u->damage_taken > 0 && h->biomass >= 3) {
            h->biomass -= 2;
            b->rank++;
            u->attack++;
            a->field.mutations++;
            arena_emit(log, unit_event(u, EV_MUTATION, b->rank, 0));
        }
        if (b->species == BUG_ANT) {
            for (int j = 0; j < a->unit_count; j++) {
                const Unit *r = &a->units[j];
                if (r->alive && r->side != SIDE_BUGS && abs(r->x-u->x) + abs(r->y-u->y) <= 4) {
                    h->rally_x = r->x;
                    h->rally_y = r->y;
                    h->rally_until = a->turn + 5;
                    break;
                }
            }
        }
        if (a->turn - b->last_trap < 8 || h->biomass < (h->pressure ? 3 : 6)) continue;
        if (b->species == BUG_BEETLE && excavate(a, u, log)) {
            h->biomass -= 2;
            b->last_trap = a->turn;
            continue;
        }
        for (int k = 0; k < DIR_COUNT; k++) {
            int d = (k + u->id + a->turn) % DIR_COUNT;
            int x = u->x + dir_dx(d), y = u->y + dir_dy(d);
            if (!traps_biological(a, trap[b->species], x, y)) continue;
            h->biomass -= 2;
            b->last_trap = a->turn;
            break;
        }
    }
}
