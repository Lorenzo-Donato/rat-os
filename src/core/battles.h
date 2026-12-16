#ifndef RATOS_BATTLES_H
#define RATOS_BATTLES_H

#include "arena/arena.h"
#include "arena/bot.h"

/* The colony battles of the open save: how the next one is set up, whom
 * against, and the best result in each. */

#define BATTLE_RIVALS 8        /* room for more than there are */
#define BATTLE_SIZES 3         /* 12, 32, 64 */

/* Whom to play against: one of the game's colonies (see rivals.h), the
 * player's own last winning program, the project of another save, or one
 * that another player sent (see battle_invite). */
typedef enum { FOE_RIVAL, FOE_CHAMPION, FOE_SAVE, FOE_VISITOR } FoeKind;

typedef struct {
    int wins;
    int best_lead;             /* points ahead, in the best win */
    int best_cost;             /* RatVM steps per byte earned, the lowest in a win */
} BattleRecord;

typedef struct {
    BattleSetup setup;
    uint32_t seed;
    FoeKind foe;
    int foe_index;             /* a rival, or a save slot */
    char visitor[WT_NAME_MAX + 1];
    BattleRecord best[BATTLE_RIVALS][BATTLE_SIZES];
} Battles;

Battles *battles(void);
void battles_save(void);
void battles_forget(void);     /* another save is about to be opened */

int battle_size_index(int size);

/* The foe's name, in the player's language. */
void battle_foe_name(const Battles *b, char *out, size_t size);

/* The next or previous foe there is; saves without a colony are skipped. */
void battle_next_foe(Battles *b, int dir);

/* Keeps a copy of a project that came from outside as the next foe. */
bool battle_invite(Battles *b, const Worktree *project, const char *name);

/* Builds the foe's program. False if it does not compile or is gone. */
bool battle_build_foe(const Battles *b, BotProgram *out);

/* RatVM steps for each byte gathered or produced; 0 without any. */
int battle_cost(const ColonyStats *s);

/* Keeps a win against b's foe, and the project as the new champion.
 * True if it beat an earlier record. */
bool battle_record_win(Battles *b, const Arena *a, const Worktree *project);

#endif
