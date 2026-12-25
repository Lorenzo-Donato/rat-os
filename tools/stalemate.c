/* Why do 12 x 12 battles reach the last turn? Plays the 24 small
 * configurations of tools/championship.py --tuning, every reference profile
 * in both seats (2,400 games), and prints how far each colony went on every
 * way to win. tools/stalemate.py sums it up.
 *
 * usage: stalemate EXTRA PART PARTS [FIRST_SEED] > file.csv
 * EXTRA turns are given after the limit, for diagnosis only: the game's
 * rules are not touched. PART of PARTS runs a share of the configurations. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/match.h"
#include "arena/rivals.h"
#include "battle/difficulty.h"

enum { PROFILES = 10, CONFIGS = 24, SIZE = 12, FIRST_SEED = 4101 };

/* level, terrain, pace, faults: the same as campaign_tuning() */
static const int configs[CONFIGS][4] = {
    {3, 0, 2, 0}, {3, 1, 2, 0}, {3, 2, 2, 0}, {3, 0, 2, 1}, {3, 1, 2, 1}, {3, 2, 2, 1},
    {3, 0, 1, 0}, {3, 1, 3, 0}, {3, 2, 1, 1}, {3, 0, 3, 1}, {3, 1, 1, 0}, {3, 2, 3, 1},
    {0, 0, 2, 0}, {0, 1, 2, 1}, {0, 2, 1, 0}, {0, 0, 3, 1}, {1, 0, 2, 0}, {1, 1, 2, 0},
    {1, 2, 2, 1}, {1, 1, 3, 1}, {2, 0, 2, 1}, {2, 1, 1, 0}, {2, 2, 2, 0}, {2, 2, 3, 1},
};

/* How far a colony went on each way to win. */
typedef struct {
    int hold_best;     /* turns in a row with the territory */
    int hold_runs;     /* times it began to count */
    int rich_best;     /* the same, for the economy */
    int stock, made, farms; /* turns with each part of the economy in place */
    int damage;
} Tally;

static void build_profile(int profile, BotProgram *b)
{
    Worktree w;
    wt_init(&w);
    rival_project(profile, &w);
    bot_init(b);
    if (!bot_build(b, &w)) {
        fprintf(stderr, "stalemate: profile %d does not build\n", profile);
        exit(1);
    }
    wt_free(&w);
}

static void tally_turn(const Match *m, Tally tally[COLONIES], int limit)
{
    const Arena *a = &m->arena;
    for (int s = 0; s < COLONIES; s++) {
        const FieldStats *f = &a->field.side[s];
        const Colony *c = &a->colony[s];
        Tally *t = &tally[s];
        if (f->holding > t->hold_best) t->hold_best = f->holding;
        if (f->prosperous > t->rich_best) t->rich_best = f->prosperous;
        t->hold_runs += f->holding == 1;
        t->stock += c->stored >= 18;
        t->made += c->stats.produced + c->stats.hauled[MAT_BYTES] >= limit / 4;
        t->farms += arena_count(a, (Side)s, BUILD_FARM) >= 2;
    }
    for (int i = 0; i < m->log.count; i++) {
        const ArenaEvent *e = &m->log.events[i];
        if (e->kind == EV_STRUCK && e->side < COLONIES) tally[e->side].damage += e->value;
    }
}

static void print_side(const Arena *a, Side side, const Tally *t)
{
    int monument = -1; /* work left in it: 0 stands, -1 has none */
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind == BUILD_MONUMENT && b->side == side) monument = b->work;
    }
    printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", arena_population(a, side), a->colony[side].stats.lost,
           a->colony[side].nest_hp, monument, t->hold_best, t->hold_runs, t->rich_best, t->stock, t->made,
           t->farms, arena_mastered(a, side), arena_count(a, side, BUILD_BARRACKS));
    printf(",%d", t->damage);
}

static void play(Match *m, BotProgram *home, BotProgram *away, int config, int home_id, int away_id, int extra, int first_seed)
{
    const int *q = configs[config];
    MatchStart start = {
        .setup = {.size = SIZE, .terrain = q[1], .pace = q[2], .faults = q[3]},
        .seed = (uint32_t)(first_seed + config),
        .rival = away_id,
        .slips = level_rules((Level)q[0])->slips,
    };
    level_setup((Level)q[0], &start.setup);
    Programs programs = {.colony = home, .rival = away};
    memset(home->last, 0, sizeof home->last);
    memset(away->last, 0, sizeof away->last);
    match_restart(m, &start, 0);

    Arena *a = &m->arena;
    const int limit = a->max_turns;
    Tally tally[COLONIES] = {{0}};
    while (a->outcome == OUTCOME_RUNNING) {
        if (extra > 0 && a->turn == limit - 1) a->max_turns = limit + extra;
        match_play_turn(m, &programs);
        tally_turn(m, tally, limit);
    }
    printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", config, home_id, away_id, q[0], q[1], q[2], q[3], a->turn,
           (int)a->way, (int)a->outcome);
    print_side(a, SIDE_COLONY, &tally[SIDE_COLONY]);
    print_side(a, SIDE_RIVAL, &tally[SIDE_RIVAL]);
    putchar('\n');
}

int main(int argc, char **argv)
{
    static BotProgram home[PROFILES], away[PROFILES];
    static Match match;
    if (argc < 4 || argc > 5 || atoi(argv[1]) < 0 || atoi(argv[2]) < 0 || atoi(argv[3]) < 1) {
        fprintf(stderr, "usage: stalemate EXTRA_TURNS PART PARTS [FIRST_SEED]\n");
        return 2;
    }
    const int first_seed = argc == 5 ? atoi(argv[4]) : FIRST_SEED;
    for (int i = 0; i < PROFILES; i++) {
        build_profile(i, &home[i]);
        build_profile(i, &away[i]);
    }
    printf("config,home,away,level,terrain,pace,faults,turns,way,outcome");
    for (int s = 0; s < COLONIES; s++) {
        static const char *const columns[] = {"pop", "lost", "hp", "monument", "hold_best", "hold_runs", "rich_best",
                                              "stock", "made", "farms", "mastered", "barracks", "damage"};
        for (size_t i = 0; i < sizeof columns / sizeof columns[0]; i++) {
            printf(",%s_%s", s == 0 ? "home" : "away", columns[i]);
        }
    }
    putchar('\n');
    for (int config = atoi(argv[2]); config < CONFIGS; config += atoi(argv[3])) {
        for (int r = 0; r < PROFILES; r++) {
            for (int p = 0; p < PROFILES; p++) {
                play(&match, &home[p], &away[r], config, p, r, atoi(argv[1]), first_seed);
            }
        }
    }
    return 0;
}
