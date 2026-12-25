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
        unsigned genes = a->evolution.genes[b->hive];
        u->max_hp += (h->level > 2 ? 2 : h->level) + (genes & GENE(G_SHELL) ? 2 : 0);
        if (genes & GENE(G_FANG)) u->attack++;
        if (genes & GENE(G_SIEGE)) b->species = BUG_TERMITE;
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
    int cost = a->evolution.genes[i] & GENE(G_BUD) ? 6 : 8;
    if (a->spawn_count >= ARENA_MAX_SPAWNS || h->biomass < cost || !h->level ||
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
        /* Only foundational traits cross the bottleneck. */
        for (int root = 0; root < GENE_COUNT; root += 3) {
            if (a->evolution.genes[i] & GENE(root)) {
                a->evolution.genes[site] |= GENE(root);
                a->field.hive[site].level++;
            }
        }
        h->biomass -= cost;
        h->last_spawn = a->turn;
        arena_emit(log, unit_event(u, EV_SETTLED, 4, 0));
        return true;
    }
    return false;
}

/* Five roots, each followed by one exclusive specialization. A hive
 * can sustain two branches. The mask is also the public RatVM encoding. */
bool ecology_evolve(Arena *a, int site, Gene gene, ArenaLog *log)
{
    if (a->field.enabled < 2 || site < 0 || site >= a->spawn_count || (unsigned)gene >= GENE_COUNT) return false;
    Hive *h = &a->field.hive[site];
    unsigned *traits = &a->evolution.genes[site];
    int root = (int)gene / 3 * 3;
    int cost = (int)gene == root ? 4 : 3;
    if (h->biomass <= cost || (*traits & GENE(gene))) return false;
    if ((int)gene == root) {
        int branches = 0;
        for (int g = 0; g < GENE_COUNT; g += 3) branches += (*traits & GENE(g)) != 0;
        if (branches >= 2) return false;
    } else if (!(*traits & GENE(root)) || (*traits & (6u << root))) return false;
    *traits |= GENE(gene);
    h->level++;
    h->biomass -= cost;
    a->field.mutations++;
    arena_emit(log, (ArenaEvent){.kind = EV_MUTATION, .side = SIDE_BUGS, .unit = -1, .other = -1,
               .x = a->spawn_x[site], .y = a->spawn_y[site], .value = h->level});
    return true;
}

int ecology_survivor(const Arena *a)
{
    int votes[5] = {0};
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        int site = a->field.bug[i].hive;
        if (!u->alive || u->side != SIDE_BUGS || site < 0) continue;
        for (int k = 0; k < 5; k++) {
            if (a->evolution.genes[site] & GENE(k * 3)) votes[k]++;
        }
    }
    int best = 0, family = 0;
    for (int k = 0; k < 5; k++) {
        if (votes[k] > best) {
            family = k + 1;
            best = votes[k];
        } else if (votes[k] == best) family = 0;
    }
    return family;
}

static void adapt(Arena *a, int i, ArenaLog *log)
{
    const Hive *h = &a->field.hive[i];
    if (h->level >= 4 || (h->pressure < 2 && h->biomass < 7)) return;
    bool raid = h->rally_until > a->turn;
    /* In quiet territory vary the founding lineage by mirrored pair.
     * A remembered lineage can bias this decision, never waive its cost. */
    unsigned salt = a->seed + (unsigned)(i / 2) + (unsigned)(a->turn / 30);
    int priority = raid ? G_FANG : h->pressure >= 4 ? G_SHELL : h->pressure >= 2 ? G_SENSE :
                   h->biomass >= 10 ? G_BROOD : (int)(salt % 5u) * 3;
    int family = a->evolution.lesson / 4;
    if (!h->level && !raid && h->pressure < 4 && family > 0 && family <= 5) priority = (family - 1) * 3;
    for (int k = 0; k < 5; k++) {
        int root = (priority + 3 * k) % GENE_COUNT;
        int choice = root;
        if (a->evolution.genes[i] & GENE(root)) {
            bool second = root == G_BROOD ? a->spawn_count < ARENA_MAX_SPAWNS :
                          root == G_FANG ? raid : (salt & 1u) != 0;
            choice += second ? 2 : 1;
        }
        if (ecology_evolve(a, i, (Gene)choice, log)) break;
    }
}

static bool inhabited(const Arena *a, int hive)
{
    for (int j = 0; j < a->unit_count; j++) {
        if (a->units[j].alive && a->units[j].side == SIDE_BUGS && a->field.bug[j].hive == hive) return true;
    }
    return false;
}

/* What was taken near the nest calls its insects there. */
static void feel_gathering(const Arena *a, Hive *h, int x, int y, const ArenaLog *log)
{
    for (int k = 0; k < log->count; k++) {
        const ArenaEvent *e = &log->events[k];
        if ((e->kind == EV_GATHERED || e->kind == EV_QUARRIED) && abs(x - e->x) + abs(y - e->y) <= 5 + h->level) {
            if (h->pressure < 12) h->pressure++;
            h->rally_x = e->x;
            h->rally_y = e->y;
            h->rally_until = a->turn + 8;
        }
    }
}

static void develop(Arena *a, int i, ArenaLog *log)
{
    Hive *h = &a->field.hive[i];
    const int x = a->spawn_x[i], y = a->spawn_y[i];
    if (a->tile[y][x] != TILE_FLOOR) return;
    if (a->turn % 12 == 0 && inhabited(a, i)) { /* dormant nests cannot deplete a map */
        forage(a, i, 5 + 2 * (h->level > 2 ? 2 : h->level) + (a->evolution.genes[i] & GENE(G_RANGE) ? 3 : 0));
    }
    feel_gathering(a, h, x, y, log);
    if (a->turn % 20 == 0 && h->pressure > 0) h->pressure--;
    if (a->turn % 30 != 0 || settle(a, i, log)) return;
    if (a->field.enabled >= 2) {
        adapt(a, i, log);
        return;
    }
    if (h->pressure >= 2 && h->level < 2 && h->biomass >= 5) {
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

static void mutate(Arena *a, Unit *u, Insect *b, Hive *h, unsigned genes, ArenaLog *log)
{
    if (b->rank != 0 || a->turn - b->born < 14 || u->damage_taken <= 0 || h->biomass < 3) return;
    h->biomass -= 2;
    b->rank++;
    u->attack += genes & GENE(G_VENOM) ? 2 : 1;
    if (genes & GENE(G_MOLT)) u->hp = u->max_hp;
    a->field.mutations++;
    arena_emit(log, unit_event(u, EV_MUTATION, b->rank, 0));
}

/* An ant that sees a rat calls its hive there. */
static void scout(const Arena *a, const Unit *u, Hive *h, unsigned genes)
{
    for (int j = 0; j < a->unit_count; j++) {
        const Unit *r = &a->units[j];
        if (r->alive && r->side != SIDE_BUGS && abs(r->x - u->x) + abs(r->y - u->y) <= 4) {
            h->rally_x = r->x;
            h->rally_y = r->y;
            h->rally_until = a->turn + (genes & GENE(G_SIGNAL) ? 10 : 5);
            return;
        }
    }
}

/* A beetle digs; whoever does not, or found nowhere to, leaves its trap. */
static bool lay(Arena *a, Unit *u, const Insect *b, ArenaLog *log)
{
    static const TrapKind trap[BUG_COUNT] = {TRAP_NONE, TRAP_GLUE, TRAP_ROT, TRAP_SPIKE, TRAP_THIEF, TRAP_NOISE, TRAP_ROT};
    if (b->species == BUG_BEETLE && excavate(a, u, log)) return true;
    for (int k = 0; k < DIR_COUNT; k++) {
        int d = (k + u->id + a->turn) % DIR_COUNT;
        if (traps_biological(a, trap[b->species], u->x + dir_dx(d), u->y + dir_dy(d))) return true;
    }
    return false;
}

void ecology_tick(Arena *a, ArenaLog *log)
{
    const int sites = a->spawn_count;
    for (int i = 0; i < sites; i++) develop(a, i, log);
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        Insect *b = &a->field.bug[i];
        if (!u->alive || u->side != SIDE_BUGS || b->hive < 0 || u->stunned > 0) continue;
        Hive *h = &a->field.hive[b->hive];
        unsigned genes = a->evolution.genes[b->hive];
        mutate(a, u, b, h, genes, log);
        if (b->species == BUG_ANT) scout(a, u, h, genes);
        if (a->turn - b->last_trap < (genes & GENE(G_WEB) ? 5 : 8) || h->biomass < (h->pressure ? 3 : 6)) continue;
        if (lay(a, u, b, log)) {
            h->biomass -= 2;
            b->last_trap = a->turn;
        }
    }
}
