#include "core/conquest.h"

#include <stdio.h>
#include <string.h>

#include "core/files.h"
#include "core/saves.h"

#define FILE_NAME "conquista.dat"

#define T(t) (1u << (t))

/* The seeds were measured: in each sector some of the rivals' own
 * programs win from here, and the starter project does not. */
static const Sector sectors[] = {
    {{"Copa", "Pantry"}, {12, TERRAIN_PLAIN, false, {{0, 0}, {0, 0}}}, 7, 0},
    {{"Despensa", "Larder"}, {12, TERRAIN_RUINS, false, {{0, 0}, {4, 0}}}, 38, 1},
    {{"Porão", "Cellar"}, {32, TERRAIN_PLAIN, false, {{0, 0}, {4, 0}}}, 7, 1},
    {{"Encanamento", "Plumbing"}, {32, TERRAIN_CAVES, true, {{0, 0}, {8, T(TECH_CHEEKS)}}}, 7, 2},
    {{"Sala dos cabos", "Cable room"}, {32, TERRAIN_RUINS, true, {{0, 0}, {10, T(TECH_TEETH)}}}, 1, 2},
    {{"Forro", "Ceiling"}, {64, TERRAIN_PLAIN, true, {{0, 0}, {12, T(TECH_CHEEKS)}}}, 7, 3},
    {{"Galerias", "Galleries"}, {64, TERRAIN_CAVES, true, {{0, 0}, {16, T(TECH_CHEEKS) | T(TECH_TEETH)}}}, 3, 3},
    {{"Setor 7", "Sector 7"}, {64, TERRAIN_RUINS, true, {{0, 0}, {20, T(TECH_CHEEKS) | T(TECH_TEETH) | T(TECH_CLOCK)}}}, 2, 3},
};
#define SECTOR_COUNT ((int)(sizeof sectors / sizeof sectors[0]))

static Conquest state;
static bool loaded;

int sector_count(void)
{
    return SECTOR_COUNT;
}

const Sector *sector_at(int i)
{
    return &sectors[i];
}

Conquest *conquest(void)
{
    char text[512];
    char path[SAVE_PATH_BYTES];
    if (loaded) {
        return &state;
    }
    loaded = true;
    memset(&state, 0, sizeof state);
    Conquest c = {0};
    if (save_file_path(FILE_NAME, path, sizeof path) && file_read_record(path, text, sizeof text)) {
        const char *line = strstr(text, "colony ");
        bool sound = line != NULL && sscanf(line, "colony %d %d %u %d %d", &c.held, &c.bytes, &c.techs, &c.battles, &c.wins) == 5 &&
                     c.held >= 0 && c.held <= SECTOR_COUNT && c.bytes >= 0 && c.bytes <= CONQUEST_STOCK &&
                     c.techs < T(TECH_COUNT) && c.battles >= 0 && c.wins >= 0;
        if (sound) {
            state = c;
        }
    }
    return &state;
}

void conquest_forget(void)
{
    loaded = false;
}

static void save(const Conquest *c)
{
    char text[128];
    char path[SAVE_PATH_BYTES];
    if (save_file_path(FILE_NAME, path, sizeof path)) {
        snprintf(text, sizeof text, "colony %d %d %u %d %d\n", c->held, c->bytes, c->techs, c->battles, c->wins);
        file_write_record(path, text);
    }
}

int conquest_sector(const Conquest *c)
{
    return c->held < SECTOR_COUNT ? c->held : SECTOR_COUNT - 1;
}

Battles conquest_battle(const Conquest *c, const Battles *b)
{
    const Sector *s = &sectors[conquest_sector(c)];
    Battles next = *b;
    next.setup = s->setup;
    next.setup.start[SIDE_COLONY] = (HeadStart){c->bytes, c->techs};
    next.seed = s->seed;
    next.foe = (Commander){BY_RIVAL, s->rival};
    return next;
}

Battles battle_next(void)
{
    const Battles *b = battles();
    return b->conquest ? conquest_battle(conquest(), b) : *b;
}

void conquest_record(Conquest *c, const Arena *a)
{
    const Colony *us = &a->colony[SIDE_COLONY];
    c->battles++;
    if (a->outcome == OUTCOME_WON) {
        c->wins++;
        c->held += c->held < SECTOR_COUNT;
        int bytes = us->stored / 4;
        c->bytes = bytes < CONQUEST_LEAST ? CONQUEST_LEAST : bytes > CONQUEST_STOCK ? CONQUEST_STOCK : bytes;
        for (int t = 0; t < TECH_COUNT; t++) {
            c->techs |= us->tech[t] ? T(t) : 0;
        }
    }
    save(c);
}
