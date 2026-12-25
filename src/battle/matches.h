#ifndef RATOS_MATCHES_H
#define RATOS_MATCHES_H

#include <stdbool.h>
#include <stdint.h>

/* The last battles and runs of the open save, in numbers, to see whether
 * the code is getting better from one to the next. */

#define MATCHES_KEPT 40

typedef enum { MATCH_RUN, MATCH_CONQUEST, MATCH_FREE, MATCH_SOLO, MATCH_MODES } MatchMode;

typedef struct {
    long long when;       /* unix seconds */
    MatchMode mode;
    char foe[40];
    int size;
    uint32_t seed;
    bool won, draw;
    int mine, theirs;     /* points */
    int turns;
    int wasted;           /* of a hundred turns of a rat, refused or blocked */
    int cost;             /* see battle_cost */
    int rival_id;         /* built-in rival + 1, zero for unranked/old entries */
    int opening, reward;  /* rival payoff: loss 0, draw 1, win 2 */
    int lineage;          /* strongest surviving hive root + 1 */
    int version;          /* the one kept of the code that played; 0: none */
} MatchNote;

typedef struct {
    MatchNote at[MATCHES_KEPT]; /* oldest first */
    int count;
} Matches;

const Matches *matches(void);
uint8_t matches_lesson(const Matches *history, int rival_id, int size);
void matches_add(const MatchNote *m);  /* and saves */
void matches_forget(void);             /* another save is about to be opened */

#endif
