#ifndef RATOS_COLONY_PARTS_H
#define RATOS_COLONY_PARTS_H

#include "arena/arena.h"
#include "arena/rules.h"

/* What the files of the colony share. */

enum {
    MEDIC_HEALS = 2,
    FREE_POPULATION = 6,
    FARM_POPULATION = 3,     /* more rats a farm can feed, per level */
    INN_POPULATION = 2,      /* and an inn */
    INN_HEALS_EVERY = 3,     /* turns, for a rat beside it */
    INN_WARMS = 3,           /* bytes of upkeep it saves in the cold, per level */
    PIPE_TOLL = 1,
    DIG_WORK = 8,
    WALL_STONE = 3,
    MINER_STONE = 5,
    UNITS_PER_UPKEEP = 3,    /* this many mouths or walls cost one byte */
    HELD_PER_UPKEEP = 32,    /* ints of the archive in use, for one byte */
    CLINIC_COOLS = 25,       /* heat, for a rat beside it */
    KITCHEN_GIVES = 20,      /* breath, for one byte */
    DEBT_PAID = 10,          /* of the leaks, per repair of the nest */
    RUBBLE = 5,              /* of a ruined building's price, the share left as scrap */
    CROWD = 4,               /* each of a kind adds its price over this to the next */
};

extern const KindFacts colony_kinds[KIND_END];
int colony_capacity(const Arena *a, const Building *b, int nominal);
Price colony_base_price(const Arena *a, Side side, Kind kind);
void colony_spend(Colony *c, int bytes);
int colony_mended(int *hp, int full, int amount);
void colony_clear_building(Arena *a, Building *b);

#endif
