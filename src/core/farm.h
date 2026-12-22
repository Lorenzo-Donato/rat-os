#ifndef RATOS_FARM_H
#define RATOS_FARM_H

#include <stdbool.h>

/* The farm: one plot per mission. A validated program yields units, more
 * if it takes fewer RatVM steps, and then keeps its plot producing by
 * itself, even while the player is away. Running the same solution over
 * and over stops paying: each plot rewards FARM_DAILY_RUNS runs a day. */

#define FARM_PLOTS 64       /* like mission_at */
#define FARM_DAILY_RUNS 3
#define FARM_UNIT_CAP 999999

typedef struct {
    int units;              /* produced so far, capped */
    int runs;               /* validated runs */
    int level[FARM_PLOTS];  /* best yield of each plot, 0 if never validated */
    long long last_seen;    /* unix seconds of the last visit, 0 if never */
    long long day;          /* the day today[] counts */
    int today[FARM_PLOTS];  /* runs rewarded that day */
} Farm;

/* 3 units for a program as short as the par, 2 up to three times that,
 * 1 beyond. */
int farm_yield(int steps, int par);

/* A validated run. Returns the units gained: 0 once the plot gave all it
 * gives in a day. A better program still raises the plot's level. */
int farm_record(Farm *farm, int plot, int yield, long long now);

int farm_auto_rate(const Farm *farm);      /* units per minute, all plots */

/* Adds what the automation produced since last_seen, then moves
 * last_seen to now. Returns the units added. Time going backwards or
 * a missing last_seen adds nothing. Away time is capped at a week. */
int farm_collect(Farm *farm, long long now);

bool farm_save(const char *path, const Farm *farm);
bool farm_load(const char *path, Farm *farm);
bool farm_load_from(const char *path, Farm *farm, int *source);

#endif
