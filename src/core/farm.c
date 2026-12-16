#include "core/farm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FARM_UNIT_CAP 9999
#define FARM_AWAY_CAP_SECONDS (7LL * 24 * 60 * 60)

int farm_yield_for_steps(int steps)
{
    if (steps <= 20) {
        return 3;
    }
    if (steps <= 60) {
        return 2;
    }
    return 1;
}

void farm_record(Farm *farm, int steps)
{
    farm->runs++;
    farm->units += farm_yield_for_steps(steps);
    if (farm->units > FARM_UNIT_CAP) {
        farm->units = FARM_UNIT_CAP;
    }
    if (farm->best_steps == 0 || steps < farm->best_steps) {
        farm->best_steps = steps;
    }
}

int farm_auto_rate(const Farm *farm)
{
    if (farm->runs == 0 || farm->best_steps <= 0) {
        return 0;
    }
    return farm_yield_for_steps(farm->best_steps);
}

int farm_collect(Farm *farm, long long now)
{
    if (farm->last_seen == 0 || now <= farm->last_seen) {
        farm->last_seen = now;
        return 0;
    }
    long long elapsed = now - farm->last_seen;
    if (elapsed > FARM_AWAY_CAP_SECONDS) {
        elapsed = FARM_AWAY_CAP_SECONDS;
    }
    long long gained = (elapsed / 60) * farm_auto_rate(farm);
    long long units = (long long)farm->units + gained;
    if (units > FARM_UNIT_CAP) {
        units = FARM_UNIT_CAP;
    }
    int added = (int)(units - farm->units);
    farm->units = (int)units;
    farm->last_seen = now;
    return added;
}

bool farm_save(const char *path, const Farm *farm)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        return false;
    }
    fprintf(f, "# RatOS farm\n");
    fprintf(f, "units=%d\n", farm->units);
    fprintf(f, "runs=%d\n", farm->runs);
    fprintf(f, "best_steps=%d\n", farm->best_steps);
    fprintf(f, "last_seen=%lld\n", farm->last_seen);
    return fclose(f) == 0;
}

static long long read_ll(const char *value, long long fallback, long long min)
{
    char *end = NULL;
    long long v = strtoll(value, &end, 10);
    if (end == value || v < min) {
        return fallback;
    }
    return v;
}

static int read_int(const char *value, int fallback, int min, int max)
{
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (end == value || v < min || v > max) {
        return fallback;
    }
    return (int)v;
}

bool farm_load(const char *path, Farm *farm)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    char line[128];
    while (fgets(line, sizeof line, f) != NULL) {
        char *eq = strchr(line, '=');
        if (eq == NULL || line[0] == '#') {
            continue;
        }
        *eq = 0;
        const char *value = eq + 1;
        if (strcmp(line, "units") == 0) {
            farm->units = read_int(value, farm->units, 0, FARM_UNIT_CAP);
        } else if (strcmp(line, "runs") == 0) {
            farm->runs = read_int(value, farm->runs, 0, 1000000);
        } else if (strcmp(line, "best_steps") == 0) {
            farm->best_steps = read_int(value, farm->best_steps, 0, 1000000);
        } else if (strcmp(line, "last_seen") == 0) {
            farm->last_seen = read_ll(value, farm->last_seen, 0);
        }
    }
    fclose(f);
    return true;
}
