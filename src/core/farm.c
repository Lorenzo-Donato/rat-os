#include "core/farm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/files.h"
#include "core/mission.h"

#define AWAY_CAP_SECONDS (7LL * 24 * 60 * 60)
#define DAY_SECONDS (24LL * 60 * 60)
#define BEST_YIELD 3

int farm_yield(int steps, int par)
{
    return steps <= par ? BEST_YIELD : steps <= par * 3 ? 2 : 1;
}

/* Adds units up to the cap. Returns how many fit. */
static int add_units(Farm *farm, long long gained)
{
    long long room = FARM_UNIT_CAP - farm->units;
    int added = (int)(gained < room ? gained : room);
    farm->units += added;
    return added;
}

int farm_record(Farm *farm, int plot, int yield, long long now)
{
    long long day = now / DAY_SECONDS;
    if (day > farm->day) { /* a clock set back does not start a new day */
        farm->day = day;
        memset(farm->today, 0, sizeof farm->today);
    }
    if (farm->runs < 1000000) {
        farm->runs++;
    }
    if (yield > farm->level[plot]) {
        farm->level[plot] = yield;
    }
    if (farm->today[plot] >= FARM_DAILY_RUNS) {
        return 0;
    }
    farm->today[plot]++;
    return add_units(farm, yield);
}

int farm_auto_rate(const Farm *farm)
{
    int rate = 0;
    for (int i = 0; i < FARM_PLOTS; i++) {
        rate += farm->level[i];
    }
    return rate;
}

int farm_collect(Farm *farm, long long now)
{
    long long elapsed = now - farm->last_seen;
    bool counts = farm->last_seen != 0 && elapsed > 0;
    farm->last_seen = now;
    if (!counts) {
        return 0;
    }
    if (elapsed > AWAY_CAP_SECONDS) {
        elapsed = AWAY_CAP_SECONDS;
    }
    return add_units(farm, (elapsed / 60) * farm_auto_rate(farm));
}

/* --- file --------------------------------------------------------------------- */

bool farm_save(const char *path, const Farm *farm)
{
    char text[4096];
    int used = snprintf(text, sizeof text, "# RatOS farm\nunits=%d\nruns=%d\nlast_seen=%lld\nday=%lld\n", farm->units,
                        farm->runs, farm->last_seen, farm->day);
    for (int i = 0; i < mission_count() && used < (int)sizeof text; i++) {
        used += snprintf(text + used, sizeof text - (size_t)used, "plot.%s=%d %d\n", mission_at(i)->id, farm->level[i],
                         farm->today[i]);
    }
    return used < (int)sizeof text && file_write_record(path, text);
}

static long long read_number(const char *value, long long fallback, long long min, long long max)
{
    char *end = NULL;
    long long v = strtoll(value, &end, 10);
    return end == value || v < min || v > max ? fallback : v;
}

static void load_plot(const char *id, const char *value, Farm *farm)
{
    int i = mission_find(id);
    const char *second = strchr(value, ' ');
    if (i < 0 || second == NULL) {
        return;
    }
    farm->level[i] = (int)read_number(value, 0, 0, BEST_YIELD);
    farm->today[i] = (int)read_number(second + 1, 0, 0, FARM_DAILY_RUNS);
}

static void load_entry(const char *key, const char *value, Farm *farm)
{
    const long long forever = 1LL << 53;
    if (strcmp(key, "units") == 0) {
        farm->units = (int)read_number(value, farm->units, 0, FARM_UNIT_CAP);
    } else if (strcmp(key, "runs") == 0) {
        farm->runs = (int)read_number(value, farm->runs, 0, 1000000);
    } else if (strcmp(key, "last_seen") == 0) {
        farm->last_seen = read_number(value, farm->last_seen, 0, forever);
    } else if (strcmp(key, "day") == 0) {
        farm->day = read_number(value, farm->day, 0, forever);
    } else if (strcmp(key, "best_steps") == 0) {
        /* a farm from before the campaign: it only had the first mission */
        int steps = (int)read_number(value, 0, 0, 1000000);
        if (steps > 0) {
            farm->level[0] = farm_yield(steps, mission_at(0)->par);
        }
    } else if (strncmp(key, "plot.", 5) == 0) {
        load_plot(key + 5, value, farm);
    }
}

bool farm_load_from(const char *path, Farm *farm, int *source)
{
    char text[4608];
    if (!file_load_record_from(path, text, sizeof text, NULL, NULL, source)) {
        return false;
    }
    for (char *line = strtok(text, "\r\n"); line != NULL; line = strtok(NULL, "\r\n")) {
        char *eq = strchr(line, '=');
        if (eq != NULL && line[0] != '#') {
            *eq = 0;
            load_entry(line, eq + 1, farm);
        }
    }
    return true;
}

bool farm_load(const char *path, Farm *farm)
{
    return farm_load_from(path, farm, NULL);
}
