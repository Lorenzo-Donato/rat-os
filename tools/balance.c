/* How hard the battles are, measured: plays many matches without a screen
 * and prints who wins. The player's side is run by programs of growing
 * skill: the starter as it comes, the ones in tools/players/, and the
 * rivals' own.
 *
 *   balance table LEVEL SIZE TERRAIN MATCHES PLAYERS_DIR [HOW_MANY_PLAYERS]
 *
 *   balance csv LEVEL SIZE TERRAIN MATCHES PLAYERS_DIR [COUNT [PACE [FIRST [FAULTS [SAMPLE]]]]]
 * Use soak instead of csv for a minimum duration in seconds instead of MATCHES.
 * SAMPLE is exemplo (the starter, untouched), an example name (sabia) or
 * rival:N for both seats of rival N. Omit it for a round robin. In the home
 * column the examples are -1 to -4, in order, and the starter is -5.
 * These are battles of the free mode; runs.c measures the runs. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "arena/match.h"
#include "arena/rivals.h"
#include "battle/difficulty.h"

enum { CRAFTED = 4, PLAYERS = 1 + CRAFTED + 10, ROUND_ROBIN = -1 };

static const char *const crafted[CRAFTED] = {"aprendiz", "construtora", "escultora", "sabia"};

static Match match;
static BotProgram players[PLAYERS];
static bool built[PLAYERS];
static char names[PLAYERS][32];

static bool read_into(Worktree *wt, const char *dir, const char *name)
{
    static char text[WT_FILE_MAX];
    char path[512];
    snprintf(path, sizeof path, "%s/%s.c", dir, name);
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    text[fread(text, 1, sizeof text - 1, f)] = 0;
    fclose(f);
    return wt_write(wt, "bot.c", text) == WT_OK;
}

static void build_players(const char *dir, int count)
{
    for (int i = 0; i < count && i < PLAYERS; i++) {
        Worktree wt;
        wt_init(&wt);
        bot_init(&players[i]);
        bool found = true;
        if (i <= CRAFTED) {
            battle_starter_project(&wt);
            snprintf(names[i], sizeof names[i], "%s", i == 0 ? "exemplo" : crafted[i - 1]);
            found = i == 0 || read_into(&wt, dir, crafted[i - 1]);
        } else {
            rival_project(i - CRAFTED - 1, &wt);
            snprintf(names[i], sizeof names[i], "%s", rival_at(i - CRAFTED - 1)->name[0]);
        }
        built[i] = found && bot_build(&players[i], &wt);
        if (!built[i]) {
            char line[400];
            vm_format_diag(&players[i].result.diag, names[i], line, sizeof line);
            fprintf(stderr, "%s: %s\n", names[i], line);
            exit(1);
        }
        wt_free(&wt);
    }
}

typedef struct {
    int tired, occupied, poor, orders, reinforced, mixed, rests;
    int built, repaired, ruined, idle, deliberate, step_errors;
    int active, peak, worn, traps, disarmed, sprung, hits, hungry, errors, births, mutations;
} Counts;

static Counts totals[COLONIES];

#ifndef RATOS_BASELINE
/* Only the out-of-range write in Scatterbrain's slip() is deliberate.
 * An unrelated error in the very same profile must still be investigated. */
static void classify_error(Counts *t, const BotProgram *bot, int id)
{
    for (int i = 0; i < ARENA_MAX_UNITS; i++) {
        const BotReport *r = &match.reports[i];
        if (r->unit_id != id || !r->failed) continue;
        if (r->error.kind == VM_ERR_STEPS) {
            t->step_errors++;
        } else if (r->error.fault == FAULT_OUT_OF_BOUNDS) {
            int file = -1;
            if (bot_source(bot, r->error.file, &file) && strcmp(bot_function_at(bot, file, r->error.line), "slip") == 0) {
                t->deliberate++;
            }
        }
        return;
    }
}
#endif

static Outcome play(BotProgram *player, BotProgram *foe, const MatchStart *start)
{
    const Programs programs = {.colony = player, .rival = foe};
    memset(player->last, 0, sizeof player->last);
    memset(foe->last, 0, sizeof foe->last);
    memset(totals, 0, sizeof totals);
    match_restart(&match, start, 0);
    const Arena *a = &match.arena;
    while (match.arena.outcome == OUTCOME_RUNNING) {
        for (int c = 0; c < COLONIES; c++) {
            int n = arena_population(a, (Side)c);
            totals[c].active += n;
            if (n > totals[c].peak) totals[c].peak = n;
        }
        for (int i = 0; i < a->unit_count; i++) {
            const Unit *u = &a->units[i];
            if (u->alive && u->side < SIDE_BUGS && u->item != ITEM_NONE) totals[u->side].worn++;
        }
        int turn = a->turn;
        int units = a->unit_count;
        Side before[ARENA_MAX_UNITS];
        for (int i = 0; i < units; i++) {
            before[i] = a->units[i].alive ? a->units[i].side : SIDE_BUGS;
        }
        match_play_turn(&match, &programs);
        if (turn < MATCH_MAX_TURNS) {
            for (int i = 0; i < units; ++i) {
                Side side = before[i]; /* another unit may have taken the slot */
                if (side < SIDE_BUGS && match.inputs[turn].intents[i].kind == ACT_NONE &&
                    match.reports[i].ran && !match.reports[i].failed) totals[side].idle++;
                if (side < SIDE_BUGS && match.inputs[turn].intents[i].kind == ACT_STAY) totals[side].rests++;
            }
        }
        for (int i = 0; i < match.log.count; i++) {
            const ArenaEvent *e = &match.log.events[i];
            if (e->side == SIDE_BUGS) {
                totals[0].births += e->kind == EV_SPAWNED;
#ifndef RATOS_BASELINE
                totals[0].mutations += e->kind == EV_MUTATION;
#endif
                continue;
            }
            Counts *t = &totals[e->side];
            if (e->kind == EV_INVALID || e->kind == EV_ORDER_REFUSED) {
                t->orders += e->kind == EV_ORDER_REFUSED;
                t->tired += e->value == REFUSE_TIRED;
                t->occupied += e->value == REFUSE_OCCUPIED;
                t->poor += e->value == REFUSE_POOR;
                t->reinforced += e->value == REFUSE_REINFORCED;
                t->mixed += e->value == REFUSE_MIXED;
            }
            t->traps += e->kind == EV_TRAP_SET;
            t->disarmed += e->kind == EV_DISARMED;
            t->sprung += e->kind == EV_SPRUNG;
            t->hungry += e->kind == EV_HUNGRY;
            t->errors += e->kind == EV_SCRIPT_ERROR;
            t->built += e->kind == EV_BUILT;
            t->repaired += e->kind == EV_REPAIRED;
            t->ruined += e->kind == EV_RUINED && e->other != KIND_NONE;
#ifndef RATOS_BASELINE
            if (e->kind == EV_SCRIPT_ERROR) {
                classify_error(t, e->side == SIDE_COLONY ? player : foe, e->unit);
            }
#endif
            if (e->kind == EV_STRUCK || e->kind == EV_BITE || e->kind == EV_SHOT) t->hits += e->value;
        }
    }
    return match.arena.outcome;
}

static void foe_of(int rival, BotProgram *foe)
{
    Worktree wt;
    wt_init(&wt);
    rival_project(rival, &wt);
    bot_init(foe);
    if (!bot_build(foe, &wt)) exit(1);
    wt_free(&wt);
}

static void table(Level level, int size, Terrain terrain, int matches)
{
    for (int i = 0; i < PLAYERS; i++) {
        if (!built[i]) {
            continue;
        }
        printf("%-12s", names[i]);
        for (int r = 0; r < rival_count(); r++) {
            static BotProgram foe;
            int won = 0;
            long long steps = 0;
            long long rats = 0;
            foe_of(r, &foe);
            for (int s = 1; s <= matches; s++) {
                MatchStart start = {.setup = {.size = size, .terrain = terrain, .pace = PACE_NORMAL}, .seed = (uint32_t)s,
                                    .slips = level_rules(level)->slips};
                level_setup(level, &start.setup);
                won += play(&players[i], &foe, &start) == OUTCOME_WON;
                steps += match.arena.colony[SIDE_COLONY].stats.steps;
                rats += totals[0].active;
            }
            printf("  %3d%% ", 100 * won / matches);
            if (rats > 0) printf("(%4lld)", steps / rats);
            else printf("( N/A)");
            fflush(stdout);
            bot_free(&foe);
        }
        printf("\n");
    }
}


static void record_side(Side side)
{
    const Arena *a = &match.arena;
    const Colony *c = &a->colony[side];
    const ColonyStats *s = &c->stats;
    const Counts *t = &totals[side];
    int tech = 0;
    int delivered = 0;
    for (int i = 0; i < TECH_COUNT; i++) tech += c->tech[i];
    for (int i = 0; i < MAT_COUNT; i++) delivered += s->hauled[i];
    printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
           arena_score(a, side), c->nest_hp, c->stored, s->gathered, s->produced, delivered, s->steps, t->active,
           t->peak, s->lost, s->blocked + s->refused, t->worn, s->crafted, t->traps, t->disarmed, t->sprung,
           t->hits, t->hungry, t->errors, tech, arena_mastered(a, side), arena_count(a, side, BUILD_FARM),
           arena_count(a, side, BUILD_BARRACKS), arena_count(a, side, BUILD_MONUMENT));
    printf(",%d,%d,%d,%d,%d,%d,%d,%d", s->blocked, t->tired, t->occupied, t->poor, t->orders, t->reinforced, t->mixed, t->rests);
#ifndef RATOS_BASELINE
    printf(",%d,%d,%d,%d,%d,%d,%d,%d", s->spent, t->built, t->repaired, t->ruined, s->refused, t->idle, t->deliberate, t->step_errors);
#endif
}

static void csv_header(void)
{
    static const char *const columns[] = {"score","hp","stock","gathered","produced","delivered","steps","active",
        "peak","lost","waste","worn","crafted","traps","disarmed","sprung","damage","hungry","errors","tech",
        "mastered","farms","barracks","monument","blocked","tired","occupied","poor","orders","reinforced","mixed","rests"
#ifndef RATOS_BASELINE
        ,"spent","built","repaired","ruined","refused","idle","deliberate","step_errors"
#endif
    };
    printf("level,size,terrain,pace,faults,seed,home,away,turns,limit,result,way,births,mutations");
    for (int c = 0; c < COLONIES; c++) {
        for (size_t j = 0; j < sizeof columns / sizeof columns[0]; j++) printf(",%c_%s", 'a' + c, columns[j]);
    }
    puts("");
}

static void tournament(Level level, int size, Terrain terrain, int matches, Pace pace, int count, int first, bool faults, int sample, int focus)
{
    static BotProgram foe;
    const bool robin = sample == ROUND_ROBIN;
    const int first_home = robin ? 0 : sample > 0 ? -sample : -(CRAFTED + 1);
    const int end_home = robin ? count : first_home + 1;
    for (int r = 0; r < count; r++) {
        foe_of(r, &foe);
        for (int p = first_home; p < end_home; p++) {
            if (focus >= 0 && p != focus && r != focus) continue;
            for (int i = 0; i < matches; i++) {
                MatchStart start = {.setup = {.size = size, .terrain = terrain, .pace = pace, .faults = faults},
                                    .seed = (uint32_t)(first + i), .rival = r, .slips = level_rules(level)->slips};
                level_setup(level, &start.setup);
                Outcome result = play(&players[robin ? CRAFTED + 1 + p : sample], &foe, &start);
                const Arena *a = &match.arena;
                printf("%d,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d", (int)level, size, (int)terrain,
                       (int)pace, faults, start.seed, p, r, a->turn, a->max_turns,
                       result == OUTCOME_WON ? 1 : result == OUTCOME_DRAW ? 0 : -1, (int)a->way,
                       totals[0].births, totals[0].mutations);
                record_side(SIDE_COLONY);
                record_side(SIDE_RIVAL);
                puts("");
            }
        }
        bot_free(&foe);
    }
}

static int number(const char *s, int low, int high)
{
    char *end;
    long n = strtol(s, &end, 10);
    if (end == s || *end || n < low || n > high) {
        fprintf(stderr, "Invalid argument: %s\n", s);
        exit(2);
    }
    return (int)n;
}

int main(int argc, char **argv)
{
    const bool timed = argc >= 7 && argc <= 12 && !strcmp(argv[1], "soak");
    const bool csv = timed || (argc >= 7 && argc <= 12 && !strcmp(argv[1], "csv"));
    if (csv || (argc >= 7 && argc <= 8 && !strcmp(argv[1], "table"))) {
        Level level = (Level)number(argv[2], 0, LEVEL_COUNT - 1);
        int size = number(argv[3], 12, 64);
        if (size != 12 && size != 32 && size != 64) return 2;
        Terrain terrain = (Terrain)number(argv[4], 0, TERRAIN_COUNT - 1);
        int matches = number(argv[5], 1, 100000);
        int limit = csv ? rival_count() : 1 + CRAFTED + rival_count();
        int count = argc > 7 ? number(argv[7], 1, limit) : limit;
        build_players(argv[6], csv ? count + CRAFTED + 1 : count);
        if (csv) {
            Pace pace = argc > 8 ? (Pace)number(argv[8], 0, PACE_COUNT - 1) : PACE_NORMAL;
            int first = argc > 9 ? number(argv[9], 1, 1000000000) : 1;
            int sample = ROUND_ROBIN, focus = -1;
            if (argc == 12 && !strncmp(argv[11], "rival:", 6)) {
                focus = number(argv[11] + 6, 0, count - 1);
            } else if (argc == 12) {
                for (int i = 0; i < CRAFTED; i++) if (!strcmp(argv[11], crafted[i])) sample = i + 1;
                if (!strcmp(argv[11], "exemplo")) sample = 0;
                if (sample == ROUND_ROBIN) return 2;
            }
            bool faults = argc > 10 && number(argv[10], 0, 1);
            csv_header();
            if (timed) {
                time_t start = time(NULL);
                if (start == (time_t)-1) return 1;
                for (;;) {
                    tournament(level, size, terrain, 1, pace, count, first, faults, sample, focus);
                    if (fflush(stdout) != 0 || ferror(stdout)) return 1;
                    time_t now = time(NULL);
                    if (now == (time_t)-1 || now < start) return 1;
                    /* time() is in whole seconds. Finish the entire seed. */
                    if (difftime(now, start) > matches) break;
                    if (first == INT32_MAX) return 1;
                    first++;
                }
            } else {
                tournament(level, size, terrain, matches, pace, count, first, faults, sample, focus);
            }
        } else {
            table(level, size, terrain, matches);
        }
        for (int i = 0; i < PLAYERS; i++) if (built[i]) bot_free(&players[i]);
        return ferror(stdout) ? 1 : 0;
    }
    fprintf(stderr, "balance table|csv|soak LEVEL SIZE TERRAIN MATCHES_OR_SECONDS PLAYERS_DIR [COUNT [PACE [FIRST_SEED [FAULTS [SAMPLE]]]]]\n");
    return 2;
}
