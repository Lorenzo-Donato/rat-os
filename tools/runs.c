/* How much coding all through a run is worth, measured: plays many runs
 * without a screen and prints who wins and how many tasks each solved.
 *
 *   runs LEVEL SIZE TERRAIN MATCHES [SEED [PLAYER]]   all the players, or one
 *   runs sectors LEVEL [SEEDS]                       the conquest, sector by sector
 *   runs ally STYLE ...                              any of these, with an ally
 *   runs trace LEVEL SIZE TERRAIN SEED RIVAL PLAYER   one of them, told
 *
 * The players differ in when they write code:
 *   exemplo     never: the starter as it comes
 *   uma vez     once, before the first round: farms and wood
 *   modulos     and then the module of each round
 *   tarefas     or the task of each round, and bytes instead of cards
 *   adapta      both */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/ledger.h"
#include "arena/match.h"
#include "arena/rivals.h"
#include "arena/run_code.h"
#include "battle/conquest.h"
#include "battle/difficulty.h"

typedef struct {
    const char *name;
    bool base, modules, tasks;
} Player;

static const Player players[] = {
    {"exemplo", false, false, false}, {"uma vez", true, false, false}, {"modulos", true, true, false},
    {"tarefas", true, false, true},   {"adapta", true, true, true},
};
#define PLAYERS ((int)(sizeof players / sizeof players[0]))

static Match match;
static int ally; /* its style plus 1; 0: nobody */

/* How the tasks went for the player, by kind. */
static struct { int played, solved, turns, first; } tally[TASK_KINDS];

static void count_round(void)
{
    const Arena *a = &match.arena;
    const RunSide *us = &a->colony[SIDE_COLONY].run;
    const RunSide *them = &a->colony[SIDE_RIVAL].run;
    const int began = (a->turn / a->round_every) * a->round_every;
    if (a->turn % a->round_every == a->round_every - 1) {
        tally[a->task.kind].played++;
        tally[a->task.kind].solved += us->solved > 0;
        tally[a->task.kind].turns += us->solved > 0 ? us->solved - began : 0;
        tally[a->task.kind].first += us->solved > 0 && (them->solved == 0 || us->solved <= them->solved);
    }
}

/* Where the colony's bytes and materials came from. */
static Ledger ledger;
static struct { long hauled, made, other; int runs; } income;

static void count_income(void)
{
    const LedgerTurn *end = &ledger.at[ledger.last];
    income.hauled += end->hauled;
    income.made += end->produced;
    income.other += ledger_income(&ledger, 0, ledger.last) - end->hauled - end->produced;
    income.runs++;
}

static void print_income(void)
{
    const long all = income.hauled + income.made + income.other;
    if (income.runs > 0 && all > 0) {
        printf("    por run: %ld do transporte (%ld%%), %ld das obras (%ld%%), %ld de premios e espolio (%ld%%)\n", income.hauled / income.runs,
               100 * income.hauled / all, income.made / income.runs, 100 * income.made / all, income.other / income.runs, 100 * income.other / all);
    }
    memset(&income, 0, sizeof income);
}

static void print_tally(void)
{
    for (int k = TASK_NONE + 1; k < TASK_KINDS; k++) {
        const int solved = tally[k].solved;
        printf("    %-16s %3d de %3d, em %2d turnos, %3d primeiro\n", task_name((TaskKind)k), solved, tally[k].played, solved > 0 ? tally[k].turns / solved : 0, tally[k].first);
    }
    memset(tally, 0, sizeof tally);
}

/* What this player has on disk for the round that begins. */
static void write_code(const Player *p, BotProgram *bot)
{
    static char text[WT_FILE_MAX];
    const Arena *a = &match.arena;
    Worktree wt;
    wt_init(&wt);
    run_starter_project(&wt);
    if (p->base) {
        run_base_code(1, text, sizeof text);
        wt_write(&wt, "bot.c", text);
    }
    for (int m = MOD_NONE + 1; m < MOD_COUNT && p->modules; m++) {
        if (module_owned(a, SIDE_COLONY, (Module)m)) {
            module_code_for(a, SIDE_COLONY, (Module)m, p->tasks ? PART_SOLVES : PART_IGNORES, text, sizeof text);
            wt_write(&wt, module_file((Module)m), text);
        }
    }
    if (p->tasks) {
        task_code(a, SIDE_COLONY, CODE_WHOLE, text, sizeof text);
        wt_write(&wt, RUN_TASK_FILE, text);
    }
    bot->locked = bot_locks(a, SIDE_COLONY);
    if (!bot_build(bot, &wt)) {
        char line[400];
        vm_format_diag(&bot->result.diag, p->name, line, sizeof line);
        fprintf(stderr, "%s\n%s\n", line, text);
        exit(1);
    }
    wt_free(&wt);
}

static void tell_turn(void)
{
    char line[200];
    for (int i = 0; i < match.log.count; i++) {
        const ArenaEvent *ev = &match.log.events[i];
        const bool quiet = ev->kind == EV_MOVED || ev->kind == EV_GATHERED || ev->kind == EV_INVENTORY_FULL || ev->kind == EV_BLOCKED ||
                           ev->kind == EV_COLLISION || ev->kind == EV_DELIVERED || ev->kind == EV_ENEMY_SEEN || ev->kind == EV_REPAIRED || ev->kind == EV_BITE;
        if (!quiet) {
            arena_event_text(&match.arena, ev, line, sizeof line);
            printf("%4d %s\n", match.arena.turn, line);
        }
    }
}

static Outcome play(const Player *p, int rival, const MatchStart *start, bool told)
{
    static BotProgram bot;
    static BotProgram foe;
    static BotProgram friend;
    bot_init(&friend);
    bot_init(&bot);
    bot_init(&foe);
    match_restart(&match, start, 0);
    ledger_start(&ledger, &match.arena);
    Arena *a = &match.arena;
    while (a->outcome == OUTCOME_RUNNING) {
        if (a->turn % a->round_every == 0) {
            if (run_offered(a, SIDE_COLONY)) {
                match_pick(&match, p->modules ? run_rival_card(1, a, SIDE_COLONY) : CARD_BYTES);
            }
            write_code(p, &bot);
            if (told) {
                char rule[400];
                task_rule(a, rule, sizeof rule);
                printf("--- %d: %s %s\n    pontos %d a %d, modulos %x a %x\n", a->round + 1, task_name(a->task.kind), rule, arena_score(a, SIDE_COLONY),
                       arena_score(a, SIDE_RIVAL), a->colony[0].run.modules, a->colony[1].run.modules);
            }
        }
        match_play_turn(&match, &(Programs){.colony = &bot, .ally = start->ally > 0 ? &friend : NULL, .rival = &foe});
        ledger_note(&ledger, &match);
        count_round();
        if (told) {
            tell_turn();
        }
    }
    count_income();
    (void)rival;
    bot_free(&bot);
    bot_free(&foe);
    bot_free(&friend);
    return a->outcome;
}

static MatchStart start_of(Level level, int size, Terrain terrain, uint32_t seed, int rival)
{
    MatchStart start = {.setup = {.size = size, .terrain = terrain, .run = true, .luck = seed}, .seed = seed,
                        .slips = level_rules(level)->slips, .rival = rival, .ally = ally};
    level_setup(level, &start.setup);
    return start;
}

/* Runs won in each sector: at the first try, and after as many defeats
 * there as make it give way. */
static void sectors(Level level, int seeds)
{
    for (int k = 0; k < sector_count(); k++) {
        const Sector *sector = sector_at(k);
        printf("%d %-14s", k + 1, sector->name[0]);
        for (int p = 0; p < PLAYERS; p++) {
            if (players[p].modules != players[p].tasks) {
                continue;
            }
            printf("  %s", players[p].name);
            for (int defeats = 0; defeats <= CONQUEST_SIEGE; defeats += CONQUEST_SIEGE) {
                int won = 0;
                for (int s = 0; s < seeds; s++) {
                    MatchStart start = {.setup = sector->setup, .seed = sector->seed, .slips = level_rules(level)->slips, .rival = sector->rival};
                    HeadStart *theirs = &start.setup.start[SIDE_RIVAL];
                    theirs->bytes -= theirs->bytes * defeats / CONQUEST_SIEGE;
                    theirs->techs = defeats == CONQUEST_SIEGE ? 0 : theirs->techs;
                    start.setup.start[SIDE_COLONY].bytes = k > 0 ? 8 : 0;
                    start.setup.run = true;
                    start.setup.luck = (uint32_t)s;
                    level_setup(level, &start.setup);
                    won += play(&players[p], sector->rival, &start, false) == OUTCOME_WON;
                }
                printf(" %3d%%", 100 * won / seeds);
                fflush(stdout);
            }
        }
        printf("\n");
    }
}

int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "ally") == 0) {
        ally = atoi(argv[2]) + 1;
        argc -= 2;
        argv += 2;
    }
    if (argc >= 8 && strcmp(argv[1], "trace") == 0) {
        const int rival = atoi(argv[6]);
        const MatchStart start = start_of((Level)atoi(argv[2]), atoi(argv[3]), (Terrain)atoi(argv[4]), (uint32_t)atoi(argv[5]), rival);
        play(&players[atoi(argv[7]) % PLAYERS], rival, &start, true);
        printf("fim %d: %d a %d, selos %d a %d\n", (int)match.arena.outcome, arena_score(&match.arena, SIDE_COLONY), arena_score(&match.arena, SIDE_RIVAL),
               match.arena.colony[0].run.seals, match.arena.colony[1].run.seals);
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "sectors") == 0) {
        sectors((Level)atoi(argv[2]), argc > 3 ? atoi(argv[3]) : 4);
        return 0;
    }
    if (argc < 5) {
        fprintf(stderr, "runs LEVEL SIZE TERRAIN MATCHES [SEED [PLAYER]]\nruns sectors LEVEL [SEEDS]\nruns trace LEVEL SIZE TERRAIN SEED RIVAL PLAYER\n");
        return 2;
    }
    const int matches = atoi(argv[4]);
    const int first = argc > 5 ? atoi(argv[5]) : 1;
    printf("%-9s", "");
    for (int r = 0; r < rival_count(); r++) {
        printf("  %-26s", rival_at(r)->name[0]);
    }
    printf("\n");
    const int only = argc > 6 ? atoi(argv[6]) % PLAYERS : -1;
    for (int p = 0; p < PLAYERS; p++) {
        if (only >= 0 && p != only) {
            continue;
        }
        printf("%-9s", players[p].name);
        for (int r = 0; r < rival_count(); r++) {
            int won = 0;
            int seals[COLONIES] = {0, 0};
            long score[COLONIES] = {0, 0};
            for (int s = 0; s < matches; s++) {
                const MatchStart start = start_of((Level)atoi(argv[1]), atoi(argv[2]), (Terrain)atoi(argv[3]), (uint32_t)(first + s), r);
                won += play(&players[p], r, &start, false) == OUTCOME_WON;
                for (int c = 0; c < COLONIES; c++) {
                    seals[c] += match.arena.colony[c].run.seals;
                    score[c] += arena_score(&match.arena, (Side)c);
                }
            }
            printf("  %3d%% %4ld/%-4ld %3.1f/%3.1f", 100 * won / matches, score[0] / matches, score[1] / matches, (double)seals[0] / matches, (double)seals[1] / matches);
            printf("    ");
            fflush(stdout);
        }
        printf("\n");
        print_income();
        if (players[p].tasks) {
            print_tally();
        }
        memset(tally, 0, sizeof tally);
    }
    return 0;
}
