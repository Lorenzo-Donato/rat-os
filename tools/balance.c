/* How hard the battles are, measured: plays many matches without a screen
 * and prints who wins. The player's side is run by programs of growing
 * skill: the starter as it comes, the ones in tools/players/, and the
 * rivals' own.
 *
 *   balance table LEVEL SIZE TERRAIN MATCHES PLAYERS_DIR [HOW_MANY_PLAYERS]
 *
 * These are battles of the free mode; runs.c measures the runs. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/match.h"
#include "arena/rivals.h"
#include "core/difficulty.h"

enum { CRAFTED = 4, PLAYERS = 1 + CRAFTED + 4 };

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
        if (found && !built[i]) {
            char line[400];
            vm_format_diag(&players[i].result.diag, names[i], line, sizeof line);
            fprintf(stderr, "%s\n", line);
        }
        wt_free(&wt);
    }
}

static Outcome play(BotProgram *player, BotProgram *foe, const MatchStart *start)
{
    const Programs programs = {.colony = player, .rival = foe};
    match_restart(&match, start, 0);
    while (match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &programs);
    }
    return match.arena.outcome;
}

static void foe_of(int rival, BotProgram *foe)
{
    Worktree wt;
    wt_init(&wt);
    rival_project(rival, &wt);
    bot_init(foe);
    bot_build(foe, &wt);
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
            long steps = 0;
            long rats = 0;
            foe_of(r, &foe);
            for (int s = 1; s <= matches; s++) {
                MatchStart start = {.setup = {.size = size, .terrain = terrain, .pace = PACE_NORMAL}, .seed = (uint32_t)s,
                                    .slips = level_rules(level)->slips};
                level_setup(level, &start.setup);
                won += play(&players[i], &foe, &start) == OUTCOME_WON;
                steps += match.arena.colony[SIDE_COLONY].stats.steps;
                rats += match.arena.turn * arena_population(&match.arena, SIDE_COLONY);
            }
            printf("  %3d%% (%4ld)", 100 * won / matches, rats > 0 ? steps / rats : 0);
            fflush(stdout);
            bot_free(&foe);
        }
        printf("\n");
    }
}

int main(int argc, char **argv)
{
    if (argc >= 7 && strcmp(argv[1], "table") == 0) {
        build_players(argv[6], argc > 7 ? atoi(argv[7]) : PLAYERS);
        table((Level)atoi(argv[2]), atoi(argv[3]), (Terrain)atoi(argv[4]), atoi(argv[5]));
        return 0;
    }
    fprintf(stderr, "balance table LEVEL SIZE TERRAIN MATCHES PLAYERS_DIR [HOW_MANY_PLAYERS]\n");
    return 2;
}
