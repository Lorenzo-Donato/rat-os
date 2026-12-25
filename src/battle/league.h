#ifndef RATOS_LEAGUE_H
#define RATOS_LEAGUE_H

#include "arena/match.h"
#include "battle/battles.h"

/* The league: the player's program against everyone there is, one after
 * another, on the same map and without drawing. Run in small steps, so
 * the screen goes on. The league of versions is the same against what the
 * player's own program used to be. */

#define LEAGUE_MAX 21

typedef enum { LEAGUE_EVERYONE, LEAGUE_VERSIONS } LeagueKind;

typedef struct {
    Commander who;
    char name[80];
    bool played;
    bool broken;       /* its program does not build */
    Outcome outcome;
    int mine, theirs;  /* points */
    int turns;
    int cost;          /* see battle_cost */
} LeagueRow;

typedef struct {
    LeagueKind kind;
    LeagueRow at[LEAGUE_MAX];
    int count;
    int now;           /* the one being played; count when it is over */
    bool ready;        /* the player's program builds */
    MatchStart start;
    Match *match;      /* while it runs */
    BotProgram bot;
    BotProgram foe;
} League;

/* False if there is no memory or the project does not build. */
bool league_start(League *l, LeagueKind kind, const Battles *b, const Worktree *project);
void league_free(League *l);

/* Plays some turns. True while there is more. */
bool league_step(League *l, int turns);

/* Wins and points ahead, of what was played. */
int league_wins(const League *l);

#endif
