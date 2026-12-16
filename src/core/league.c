#include "core/league.h"

#include <stdlib.h>
#include <string.h>

#include "core/saves.h"

static void list_everyone(League *l)
{
    const Commander first = {BY_RIVAL, 0};
    Commander c = first;
    do {
        LeagueRow *r = &l->at[l->count++];
        r->who = c;
        commander_name(c, r->name, sizeof r->name);
        c = commander_next(c, 1, false);
    } while (l->count < LEAGUE_MAX && (c.by != first.by || c.index != first.index));
}

/* Builds the next one that can play and sets the map up. */
static void next_match(League *l)
{
    while (l->now < l->count) {
        if (commander_build(l->at[l->now].who, &l->foe)) {
            match_restart(l->match, &l->start, 0);
            return;
        }
        l->at[l->now++].broken = true;
    }
    free(l->match);
    l->match = NULL;
}

bool league_start(League *l, const Battles *b, const Worktree *project)
{
    league_free(l);
    bot_init(&l->bot);
    bot_init(&l->foe);
    l->match = calloc(1, sizeof *l->match);
    l->ready = l->match != NULL && bot_build(&l->bot, project);
    if (!l->ready) {
        league_free(l);
        return false;
    }
    l->start = (MatchStart){.setup = b->setup, .seed = b->seed};
    list_everyone(l);
    next_match(l);
    return true;
}

void league_free(League *l)
{
    free(l->match);
    bot_free(&l->bot);
    bot_free(&l->foe);
    memset(l, 0, sizeof *l);
}

static void write_result(LeagueRow *r, const Arena *a)
{
    r->played = true;
    r->outcome = a->outcome;
    r->mine = arena_score(a, SIDE_COLONY);
    r->theirs = arena_score(a, SIDE_RIVAL);
    r->turns = a->turn;
    r->cost = battle_cost(&a->colony[SIDE_COLONY].stats);
}

bool league_step(League *l, int turns)
{
    const Programs programs = {.colony = &l->bot, .rival = &l->foe};
    for (int i = 0; i < turns && l->match != NULL; i++) {
        match_play_turn(l->match, &programs);
        if (l->match->arena.outcome != OUTCOME_RUNNING) {
            write_result(&l->at[l->now++], &l->match->arena);
            next_match(l);
        }
    }
    return l->match != NULL;
}

int league_wins(const League *l)
{
    int wins = 0;
    for (int i = 0; i < l->count; i++) {
        wins += l->at[i].played && l->at[i].outcome == OUTCOME_WON;
    }
    return wins;
}
