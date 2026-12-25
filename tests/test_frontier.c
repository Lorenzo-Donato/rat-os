#include "core/play_clock.h"
#include "test.h"
#include "stage.h"

#include <stdlib.h>
#include <string.h>
#include "arena/match_save.h"
#include "arena/rivals.h"
#include "battle/bench.h"

/* Create an old native-layout save to exercise migration. */
#define HEAD "match 4 %zu %zu %zu %d %08x %d %d\n"

typedef struct {
    char *out;
    size_t size, used;
} Text;

static void put(Text *t, const char *s)
{
    const size_t n = strlen(s);
    if (t->used + n < t->size) {
        memcpy(t->out + t->used, s, n + 1);
    }
    t->used += n;
}

/* Two digits a byte, and "z12_" for a run of zeros: most of it is. */
static void put_blob(Text *t, const void *data, size_t size)
{
    const unsigned char *p = data;
    char word[24];
    for (size_t i = 0; i < size;) {
        size_t zeros = 0;
        while (i + zeros < size && p[i + zeros] == 0) {
            zeros++;
        }
        if (zeros > 2) {
            snprintf(word, sizeof word, "z%zx_", zeros);
            i += zeros;
        } else {
            snprintf(word, sizeof word, "%02x", p[i]);
            i++;
        }
        put(t, word);
    }
    put(t, "\n");
}

static size_t legacy_save(const Match *m, char *out, size_t size)
{
    Text t = {out, size, 0};
    char head[160];
    snprintf(head, sizeof head, HEAD, sizeof(MatchStart), sizeof(TurnInput), sizeof(Arena), m->arena.turn, (unsigned)arena_hash(&m->arena),
             m->rival_back, m->steps);
    put(&t, head);
    put_blob(&t, &m->start, sizeof m->start);
    put_blob(&t, &m->arena, sizeof m->arena); /* with what the programs remember, which no input tells */
    for (int i = 0; i <= m->arena.turn && i < MATCH_MAX_TURNS; i++) { /* the next one has the cards already taken */
        put_blob(&t, &m->inputs[i], sizeof m->inputs[i]);
    }
    return t.used;
}

static void costs(void)
{
    double clock = 0.0;
    int played = 0;
    for (int frame = 0; frame < 60; frame++) played += replay_due(&clock, 1.0 / 60, 200, 500 - played);
    CHECK(played >= 199 && played <= 200 && clock < 0.005);
    clock = 0;
    CHECK(replay_due(&clock, 0.032, 200, 3) == 3);
    CHECK(replay_due(&clock, 0.2, 200, 90) == 8 && clock > 0.15);
    clock = 0;
    CHECK(replay_due(&clock, 0.3, 2, 10) == 0 && replay_due(&clock, 0.3, 2, 10) == 1);
    char text[16];
    CHECK(battle_cost(&(ColonyStats){.steps = 500}) == COST_NA);
    CHECK(strcmp(battle_metric(COST_NA, text), "N/A") == 0);
    CHECK(battle_cost(&(ColonyStats){.steps = 25, .gathered = 3, .produced = 2}) == 5);
    static Bench b;
    b.now = 2 * BENCH_SIDES;
    b.at[0][0] = (BenchGame){.cost = COST_NA, .active = 4, .steps = 50};
    b.at[1][0] = (BenchGame){.cost = 80, .active = 6, .steps = 30};
    BenchSum sum = bench_sum(&b, BENCH_NOW);
    CHECK(sum.samples == 1 && sum.cost == 80 && sum.active == 10 && sum.steps == 80);
    b.at[1][0].components[BUG_MOTH] = 2;
    b.at[0][0].sightings[BUG_MOTH] = 3;
    sum = bench_sum(&b, BENCH_NOW);
    CHECK(sum.sightings[BUG_MOTH] == 3 && sum.components[BUG_MOTH] == 2);
    b.at[1][0].cost = COST_NA;
    CHECK(bench_sum(&b, BENCH_NOW).cost == COST_NA);
}

static void goals(void)
{
    stage_open(UNIT_WORKER);
    stage_raise(SIDE_COLONY, BUILD_FARM, 3, 5);
    stage_raise(SIDE_COLONY, BUILD_FARM, 4, 5);
    Colony *c = &world.colony[0];
    c->stored = 18;
    c->stats.hauled[MAT_BYTES] = world.max_turns / 4;
    world.field.enabled = 3;
    stage_turn();
    CHECK(world.field.side[0].prosperous == 0 && arena_control_turns(&world) == 8);
    world.field.enabled = 4;
    c->stored = 18;
    stage_turn();
    CHECK(world.field.side[0].prosperous == 1 && arena_control_turns(&world) == 6);
    c->stored = 0;
    stage_turn();
    c->stored = 40;
    c->stats.hauled[MAT_BYTES] = world.max_turns / 3;
    for (int i = 0; i < 9; i++) stage_turn();
    CHECK(world.outcome == OUTCOME_RUNNING && world.field.side[0].prosperous == 9);
    c->stored = 0;
    stage_turn();
    CHECK(world.field.side[0].prosperous == 0);
    c->stored = 40;
    for (int i = 0; i < 10; i++) stage_turn();
    CHECK(world.outcome == OUTCOME_WON && world.way == WAY_ECONOMY);
    stage_open(UNIT_WORKER);
    stage_raise(SIDE_COLONY, BUILD_FARM, 1, 1);
    stage_raise(SIDE_COLONY, BUILD_STORE, 10, 1);
    stage_raise(SIDE_COLONY, BUILD_STORE, 1, 6);
    stage_raise(SIDE_COLONY, BUILD_STORE, 10, 6);
    Unit *rival = &world.units[stage_other()];
    stage_turn();
    CHECK(world.field.side[0].sectors == 5 && world.field.side[0].holding == 1);
    rival->x = 9;
    rival->y = 5;
    stage_turn();
    CHECK(world.field.side[0].sectors == 4 && !world.field.side[0].holding);
    rival->y = 9;
    world.field.enabled = 4;
    for (int i = 0; i < 5; i++) stage_turn();
    CHECK(world.outcome == OUTCOME_RUNNING);
    stage_turn();
    CHECK(world.outcome == OUTCOME_WON && world.way == WAY_TERRITORY);
}

/* Four sectors count in the last 20 turns of a 12 x 12, with the rival behind. */
static void closing(void)
{
    for (int rules = 4; rules <= 5; rules++) {
        stage_open(UNIT_WORKER);
        stage_raise(SIDE_COLONY, BUILD_FARM, 1, 1);
        stage_raise(SIDE_COLONY, BUILD_STORE, 10, 1);
        stage_raise(SIDE_COLONY, BUILD_STORE, 1, 6);
        stage_raise(SIDE_COLONY, BUILD_STORE, 10, 6);
        Unit *rival = &world.units[stage_other()];
        rival->x = 9;
        rival->y = 5;
        world.field.enabled = rules;
        world.turn = world.max_turns - 22;
        stage_turn();
        stage_turn();
        CHECK(world.turn == world.max_turns - 20 && !arena_closing(&world));
        CHECK(world.field.side[0].sectors == 4 && !world.field.side[0].holding);
        for (int i = 1; i <= 5; i++) {
            stage_turn();
            CHECK(world.outcome == OUTCOME_RUNNING && world.field.side[0].holding == (rules == 5 ? i : 0));
        }
        stage_turn();
        CHECK(rules == 4 ? world.outcome == OUTCOME_RUNNING : world.outcome == OUTCOME_WON && world.way == WAY_TERRITORY);
    }
    world.w = 32;
    CHECK(!arena_closing(&world));
}

static void workshop(void)
{
    stage_open(UNIT_ENGINEER);
    stage_raise(SIDE_COLONY, BUILD_WORKSHOP, 4, 4);
    Colony *c = &world.colony[0];
    FieldStats *f = &world.field.side[0];
    f->components[BUG_BEETLE] = 1;
    int scrap = arena_stock(&world, SIDE_COLONY, MAT_SCRAP);
    input.orders[0].craft = HYBRID_ORDER + BUG_BEETLE;
    stage_turn();
    CHECK(stage_told(EV_HYBRID) && !f->components[BUG_BEETLE] && c->items[ITEM_ARMOR][2] == 1);
    input.orders[0].craft = HYBRID_ORDER + BUG_BEETLE;
    stage_turn();
    CHECK(stage_told(EV_ORDER_REFUSED) && c->items[ITEM_ARMOR][2] == 1);
    input.orders[0].craft = RECYCLE_ORDER + ITEM_ARMOR;
    stage_turn();
    CHECK(stage_told(EV_SALVAGED_ITEM) && (f->studied & (1 << ITEM_ARMOR)) && c->items[ITEM_ARMOR][2] == 0);
    input.orders[0].craft = RECYCLE_ORDER + ITEM_ARMOR;
    stage_turn();
    CHECK(stage_told(EV_ORDER_REFUSED) && arena_stock(&world, SIDE_COLONY, MAT_SCRAP) == scrap - 1);
    world.trap_count = 0;
    f->components[BUG_SPIDER] = 1;
    input.orders[0].craft = HYBRID_ORDER + BUG_SPIDER;
    stage_turn();
    CHECK(f->reinforced);
    input.intents[0] = (Intent){.kind = ACT_SET_TRAP, .dir = DIR_WEST, .what = TRAP_GLUE};
    stage_turn();
    CHECK(f->placed == 1 && world.traps[0].uses == 3 && !f->reinforced);
    input.intents[0] = (Intent){.kind = ACT_SET_TRAP, .dir = DIR_EAST, .what = TRAP_GLUE};
    stage_turn();
    CHECK(stage_refused(REFUSE_BUSY) && f->placed == 1);
}

static void biology(void)
{
    stage_open(UNIT_WORKER);
    world.trap_count = 0;
    world.spawn_count = 1;
    world.spawn_x[0] = 3;
    world.spawn_y[0] = 3;
    world.field.hive[0].biomass = 8;
    int i = arena_add_unit(&world, SIDE_BUGS, KIND_NONE, 3, 3);
    CHECK(i >= 0);
    if (i < 0) return;
    world.field.bug[i].species = BUG_SPIDER;
    world.turn = 8;
    events.count = 0;
    ecology_tick(&world, &events);
    CHECK(world.field.hive[0].biomass == 6 && arena_traps_set(&world, SIDE_BUGS) == 1);
    CHECK(!traps_biological(&world, TRAP_GLUE, 3, 3));
    world.turn += 18;
    traps_tick(&world, &events);
    CHECK(arena_traps_set(&world, SIDE_BUGS) == 0);
    world.field.hive[0].biomass = 4;
    world.field.hive[0].pressure = 4;
    world.turn = 30;
    ecology_tick(&world, &events);
    CHECK(world.field.hive[0].level == 0);
    world.field.hive[0].biomass = 8;
    world.turn = 60;
    ecology_tick(&world, &events);
    CHECK(world.field.hive[0].level == 1 && stage_told(EV_MUTATION));
    ecology_loot(&world, i, SIDE_COLONY, &events);
    CHECK(stage_told(EV_COMPONENT) && world.field.side[0].components[BUG_SPIDER] == 1);
    static BotProgram p;
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c",
        "void on_species(int x,int y,int k){ share(3,k); }\n"
        "void on_component(int k,int n){ share(2,n); }\n"
        "void on_colony_turn(void){ share(0,species_at(3,3)); share(1,hive_at(3,3)); share(4,genes_at(3,3)); share(5,opening()); }\n"
        "void on_turn_started(void){}\n");
    CHECK(bot_build(&p, &wt));
    static BotReport reports[ARENA_MAX_UNITS];
    BotReport mind;
    Colony *c = &world.colony[0];
    c->visible[3][3] = false;
    arena_emit(&events, (ArenaEvent){.kind = EV_SPECIES, .side = SIDE_RIVAL, .other = BUG_SPIDER});
    bot_plan(&p, &world, SIDE_COLONY, EVERY_PILOT, &events, &input, reports, &mind);
    CHECK(!mind.failed && c->shared[4] == -1 && c->shared[0] == -1 && c->shared[1] == -1 && c->shared[2] == 1 && !c->shared[3]);
    c->visible[3][3] = true;
    arena_emit(&events, (ArenaEvent){.kind = EV_SPECIES, .side = SIDE_COLONY, .other = BUG_SPIDER});
    bot_plan(&p, &world, SIDE_COLONY, EVERY_PILOT, &events, &input, reports, &mind);
    CHECK(!mind.failed && c->shared[0] == BUG_SPIDER && c->shared[1] == 2 && c->shared[3] == BUG_SPIDER);
    CHECK(c->shared[4] == (int)world.evolution.genes[0] && c->shared[4] > 0 && c->shared[5] == 0);
    world.evolution.lesson = 14;
    bot_plan(&p, &world, SIDE_RIVAL, EVERY_PILOT, &events, &input, reports, &mind);
    CHECK(!mind.failed && world.colony[1].shared[5] == 2);
    bot_free(&p);
    wt_free(&wt);
}

static void genetics(void)
{
    for (int root = 0; root < GENE_COUNT; root += 3) {
        for (int leaf = 1; leaf <= 2; leaf++) {
            stage_open(UNIT_WORKER);
            world.spawn_count = 1;
            Hive *h = &world.field.hive[0];
            h->biomass = 4;
            CHECK(!ecology_evolve(&world, 0, (Gene)root, &events));
            h->biomass = 16;
            CHECK(!ecology_evolve(&world, 0, (Gene)(root + leaf), &events));
            CHECK(ecology_evolve(&world, 0, (Gene)root, &events));
            CHECK(!ecology_evolve(&world, 0, (Gene)root, &events));
            CHECK(ecology_evolve(&world, 0, (Gene)(root + leaf), &events));
            CHECK(!ecology_evolve(&world, 0, (Gene)(root + 3 - leaf), &events));
            CHECK(h->biomass == 9 && h->level == 2);
            CHECK(ecology_evolve(&world, 0, (Gene)((root + 3) % GENE_COUNT), &events));
            CHECK(!ecology_evolve(&world, 0, (Gene)((root + 6) % GENE_COUNT), &events));
        }
    }
    stage_open(UNIT_WORKER);
    world.spawn_count = 1;
    world.spawn_x[0] = world.spawn_y[0] = 3;
    world.field.hive[0].biomass = 8;
    world.evolution.lesson = 12;
    world.turn = 30;
    ecology_tick(&world, &events);
    CHECK(world.evolution.genes[0] == GENE(G_SENSE));
    int slot = arena_add_unit(&world, SIDE_BUGS, KIND_NONE, 3, 3);
    CHECK(slot >= 0 && ecology_survivor(&world) == 3);
    if (slot >= 0) world.units[slot].alive = false;
    CHECK(ecology_survivor(&world) == 0);
}

static void settlement(void)
{
    stage_open(UNIT_WORKER);
    world.spawn_count = 1;
    world.spawn_x[0] = 1;
    world.spawn_y[0] = 1;
    world.trap_count = 0;
    int slot = arena_add_unit(&world, SIDE_BUGS, KIND_NONE, 6, 6);
    CHECK(slot >= 0);
    if (slot < 0) return;
    world.field.hive[0] = (Hive){.level = 2, .biomass = 8};
    world.evolution.genes[0] = GENE(G_SHELL) | GENE(G_PLATE);
    world.turn = 30;
    events.count = 0;
    ecology_tick(&world, &events);
    CHECK(stage_told(EV_SETTLED) && world.spawn_count == 2);
    CHECK(world.field.hive[0].biomass == 0 && world.field.hive[1].biomass == 4);
    CHECK(world.evolution.genes[1] == GENE(G_SHELL) && world.field.hive[1].level == 1);
    CHECK(world.field.bug[slot].hive == 1 && world.spawn_x[1] == 6 && world.spawn_y[1] == 6);
    ecology_tick(&world, &events);
    CHECK(world.spawn_count == 2);
}

static void playback(void)
{
    static Match m;
    static Arena again;
    const MatchStart start = {.setup = {.size = 32, .pace = PACE_NORMAL, .lesson = 14}, .seed = 13};
    match_restart(&m, &start, 1);
    Arena *a = &m.arena;
    const Colony *home = &a->colony[0];
    a->spawn_x[0] = home->nest_x;
    a->spawn_y[0] = home->nest_y;
    match_replay_turn(&m);
    CHECK(m.hives[1][0].turn == 1 && m.hives[1][0].biomass == 8);
    a->spawn_x[0] = a->colony[1].nest_x;
    a->spawn_y[0] = a->colony[1].nest_y;
    a->field.hive[0].biomass = 2;
    match_replay_turn(&m);
    CHECK(m.hives[2][0].turn == 1 && m.hives[2][0].biomass == 8);
    match_restart(&m, &start, 1);
    for (int i = 0; i < 100; i++) match_replay_turn(&m);
    uint32_t hash = arena_hash(&m.arena);
    match_state_at(&m, m.arena.turn, &again);
    CHECK(again.field.enabled == 5 && arena_hash(&again) == hash && again.field.side[0].active > 0);
    size_t bytes = match_export(&m, NULL, 0);
    char *log_text = malloc(bytes + 1);
    CHECK(log_text != NULL);
    if (!log_text) return;
    CHECK(match_export(&m, log_text, bytes + 1) == bytes && strlen(log_text) == bytes);
    CHECK(strstr(log_text, "RatOS-replay 1\nmap battle ") == log_text);
    CHECK(strstr(log_text, "\nturn 99 ") && strstr(log_text, "\nresult "));
    CHECK(arena_hash(&m.arena) == hash);
    static Match imported;
    CHECK(match_import(&imported, log_text) && arena_hash(&imported.arena) == hash);
    log_text[bytes - 1] = 0;
    CHECK(!match_import(&imported, log_text));
    CHECK(!match_import(&imported, "RatOS-replay 1\nmap battle 4294967296 12 0 0 0 0 0 0 4 0 1\n"));
    free(log_text);
    m.arena.colony[0].grabbed[ARENA_SHARED] = 3;
    m.arena.colony[0].held = 3;
    hash = arena_hash(&m.arena);
    m.arena.units[0].memory[1] = INT32_MIN;
    m.arena.colony[0].shared[7] = INT32_MAX;
    size_t n = match_save(&m, NULL, 0);
    char *data = malloc(n + 1);
    CHECK(data != NULL);
    if (!data) return;
    CHECK(match_save(&m, data, n + 1) == n && match_load(&m, data, NULL, NULL));
    CHECK(arena_hash(&m.arena) == hash && m.arena.evolution.lesson == 14 && m.start.setup.lesson == 14);
    CHECK(!strncmp(data, "match 5\nRatOS-replay 1\n", 23));
    CHECK(m.arena.units[0].memory[1] == INT32_MIN && m.arena.colony[0].shared[7] == INT32_MAX);
    CHECK(m.arena.colony[0].held == 3 && m.arena.colony[0].grabbed[ARENA_SHARED] == 3);
    m.arena.colony[0].held = 0;
    m.arena.colony[0].grabbed[ARENA_SHARED] = 0;
    hash = arena_hash(&m.arena);
    data[n / 2] ^= 1;
    CHECK(!match_load(&m, data, NULL, NULL));
    data[n / 2] ^= 1;
    data[6] = '9';
    CHECK(!match_load(&m, data, NULL, NULL));
    free(data);
    match_restart(&m, &start, 1);
    for (int i = 0; i < 100; i++) match_replay_turn(&m);
    CHECK(arena_hash(&m.arena) == hash);
    /* v3 kept the rule set in the world, with classic still zero in MatchStart. */
    MatchStart old = start;
    old.setup.classic = 2;
    match_restart(&m, &old, 1);
    for (int i = 0; i < 100; i++) match_replay_turn(&m);
    uint32_t previous = arena_hash(&m.arena);
    m.start.setup.classic = 0;
    n = legacy_save(&m, NULL, 0);
    data = malloc(n + 1);
    CHECK(data != NULL);
    if (!data) return;
    CHECK(legacy_save(&m, data, n + 1) == n && data[6] == '4');
    data[6] = '3';
    CHECK(match_load(&m, data, NULL, NULL));
    CHECK(m.start.setup.classic == 2 && arena_hash(&m.arena) == previous);
    match_state_at(&m, 100, &again);
    CHECK(arena_hash(&again) == previous);
    free(data);
    /* Rules 3 used the current save layout, but the former victory thresholds. */
    old.setup.classic = 3;
    match_restart(&m, &old, 1);
    for (int i = 0; i < 100; i++) match_replay_turn(&m);
    previous = arena_hash(&m.arena);
    m.start.setup.classic = 0;
    n = legacy_save(&m, NULL, 0);
    data = malloc(n + 1);
    CHECK(data != NULL);
    if (!data) return;
    CHECK(legacy_save(&m, data, n + 1) == n && match_load(&m, data, NULL, NULL));
    CHECK(m.start.setup.classic == 3 && arena_hash(&m.arena) == previous);
    free(data);
    /* Rules 4 had no closing turns: a finished 12 x 12 must end the same way. */
    old = (MatchStart){.setup = {.size = 12, .pace = PACE_NORMAL, .classic = 4}, .seed = 4101};
    match_restart(&m, &old, 1);
    while (m.arena.outcome == OUTCOME_RUNNING) match_replay_turn(&m);
    previous = arena_hash(&m.arena);
    n = match_save(&m, NULL, 0);
    data = malloc(n + 1);
    CHECK(data != NULL);
    if (!data) return;
    CHECK(match_save(&m, data, n + 1) == n && match_load(&m, data, NULL, NULL));
    CHECK(m.arena.field.enabled == 4 && arena_hash(&m.arena) == previous);
    free(data);
    match_restart(&m, &(MatchStart){.setup = {.size = 64}, .seed = 19}, 1);
    while (m.arena.outcome == OUTCOME_RUNNING && m.arena.turn < MATCH_MAX_TURNS) match_replay_turn(&m);
    CHECK(m.arena.turn == MATCH_MAX_TURNS);
    n = match_save(&m, NULL, 0);
    data = malloc(n + 1);
    CHECK(data != NULL);
    if (!data) return;
    CHECK(match_save(&m, data, n + 1) == n && match_load(&m, data, NULL, NULL));
    CHECK(m.arena.turn == MATCH_MAX_TURNS);
    free(data);
}

void test_frontier(void)
{
    costs();
    goals();
    closing();
    workshop();
    biology();
    genetics();
    settlement();
    playback();
}
