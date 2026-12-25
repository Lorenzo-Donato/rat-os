#ifndef RATOS_BATTLES_H
#define RATOS_BATTLES_H

#include "arena/arena.h"
#include "arena/bot.h"

/* The colony battles of the open save: how the next one is set up, whom
 * against and with whom, and the best result in each. */

#define BATTLE_RIVALS 10        /* one record per listed rival */
#define BATTLE_SIZES 3         /* 12, 32, 64 */

/* Whose program: one of the game's colonies (see rivals.h), the player's
 * own last winning one, the project of another save, one that another
 * player sent (see battle_invite), or an earlier version of the player's
 * colony (see core/history.h). The numbers are in the file of battles. */
typedef enum { BY_RIVAL, BY_CHAMPION, BY_SAVE, BY_VISITOR, BY_NOBODY, BY_VERSION } Author;

typedef struct {
    Author by;
    int index;                 /* a rival, a save slot, or a version's number */
} Commander;

typedef struct {
    int wins;
    int best_lead;             /* points ahead, in the best win */
    int best_cost;             /* Lowest valid steps per unit in a win */
} BattleRecord;

typedef struct {
    BattleSetup setup;
    uint32_t seed;
    Commander foe;
    Commander ally;            /* BY_NOBODY: the player's program alone */
    bool conquest;             /* the next one is a sector of the conquest */
    bool free;                 /* or a battle with everything unlocked; neither: a run */
    bool sealed;               /* a free one whose program cannot change once it starts */
    int solo, solo_wins;       /* of those, played to the end */
    int runs;                  /* played to the end: the cards and tasks of the next depend on it */
    int run_wins;
    int best_seals;            /* in one run */
    char visitor[WT_NAME_MAX + 1];
    BattleRecord best[BATTLE_RIVALS][BATTLE_SIZES];
} Battles;

Battles *battles(void);
void battles_save(void);
void battles_forget(void);     /* another save is about to be opened */

int battle_size_index(int size);

/* The program's name, in the player's language. */
void commander_name(Commander c, char *out, size_t size);

/* True if there is such a program to play with. */
bool commander_exists(Commander c);

/* The next or previous there is; saves without a colony are skipped.
 * BY_NOBODY is one of them when asked for. */
Commander commander_next(Commander c, int dir, bool or_nobody);

/* Builds the program. False if it does not compile or is gone. */
bool commander_build(Commander c, BotProgram *out);

/* Keeps a copy of a project that came from outside as the next foe. */
bool battle_invite(Battles *b, const Worktree *project, const char *name);

/* RatVM steps per unit gathered or produced. COST_NA if neither occurred. */
#define COST_NA (-1)
const char *battle_metric(int value, char out[16]);
int battle_cost(const ColonyStats *s);

/* Keeps the project as the new champion. */
void battle_crown(const Worktree *project);

/* Keeps how an autonomous match ended. */
void battle_record_solo(Battles *b, const Arena *a);

/* Keeps how a run ended, of the conquest or not. With an ally it is
 * played, but not counted among the wins. */
void battle_record_run(Battles *b, const Arena *a, bool allied);

/* Keeps a win against b's foe. True if it beat an earlier record. */
bool battle_record_win(Battles *b, const Arena *a);

#endif
