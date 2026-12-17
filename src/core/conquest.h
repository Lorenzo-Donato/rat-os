#ifndef RATOS_CONQUEST_H
#define RATOS_CONQUEST_H

#include "core/battles.h"
#include "core/i18n.h"

/* The conquest: a line of sectors, each held by a colony that brings more
 * to the battle than the one before. The player's colony goes on from one
 * to the next with what it learned and part of what it stored. */

typedef struct {
    const char *name[LANG_COUNT];
    BattleSetup setup;         /* with the rival's head start */
    uint32_t seed;
    int rival;
} Sector;

enum {
    CONQUEST_LEAST = 4,        /* bytes a victory always carries on */
    CONQUEST_STOCK = 20,       /* and the most it does */
    CONQUEST_SIEGE = 4,        /* defeats in a sector that leave its colony with nothing extra */
};

typedef struct {
    int held;                  /* sectors won: the next one's index */
    int bytes;                 /* carried */
    unsigned techs;            /* bit t: Tech t */
    int battles;
    int wins;
    int siege;                 /* defeats in this sector since the last victory */
} Conquest;

int sector_count(void);
const Sector *sector_at(int i);

/* Of the open save, read on first use. */
Conquest *conquest(void);
void conquest_forget(void);

/* The sector being fought for; after the last one, the last again. */
int conquest_sector(const Conquest *c);

/* What the sector's colony still brings: each battle it wins costs it a
 * part of its head start, so that insisting pays. Not for a purist. */
HeadStart conquest_garrison(const Conquest *c);

/* The battle for it, as the player set the rest (the ally) up. */
Battles conquest_battle(const Conquest *c, const Battles *b);

/* The next battle of the open save, of the conquest or on its own. */
Battles battle_next(void);

/* A battle for the sector ended. A victory takes along what was learned
 * and a quarter of the stock, within the limits above. */
void conquest_record(Conquest *c, const Arena *a);

#endif
