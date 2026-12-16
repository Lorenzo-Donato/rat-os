#ifndef RATOS_FARM_H
#define RATOS_FARM_H

#include <stdbool.h>

/* The first farm: every validated program yields units. Efficient code
 * (fewer RatVM steps) yields more, so the quality of the code changes
 * what the colony gets. The farm is saved between sessions. */

typedef struct {
    int units;          /* produced so far, capped */
    int runs;           /* validated runs */
    int best_steps;     /* fewest steps of any validated run, 0 if none */
    long long last_seen; /* unix seconds of the last visit, 0 if never */
} Farm;

/* 3 units for up to 20 steps, 2 up to 60, 1 beyond that. */
int farm_yield_for_steps(int steps);

void farm_record(Farm *farm, int steps);

/* Automation: once a program passes, the farm keeps producing by itself
 * at the rate of its best program, even while the player is away. */
int farm_auto_rate(const Farm *farm);      /* units per minute */

/* Adds what the automation produced since last_seen, then moves
 * last_seen to now. Returns the units added. Time going backwards or
 * a missing last_seen adds nothing. Away time is capped at a week. */
int farm_collect(Farm *farm, long long now);

bool farm_save(const char *path, const Farm *farm);
bool farm_load(const char *path, Farm *farm);

#endif
