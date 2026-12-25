#include "battle/conquest.h"

#include <stdio.h>
#include <string.h>

#include "battle/difficulty.h"
#include "core/files.h"
#include "core/saves.h"

#define FILE_NAME "conquista.dat"

#define T(t) (1u << (t))

/* Every sector is a run: see arena/run.h. */
#define RUN_ON(side, ground, ...) \
    {.size = (side), .terrain = (ground), .pace = PACE_STILL, .start = {{0, 0, false}, __VA_ARGS__}, .run = true}

/* The seeds were measured with tools/balance.c: the starter project does
 * not win any sector, simple programs lose the later ones at first, and
 * some of them win after insisting (see conquest_garrison). */
static const Sector sectors[] = {
    {{"Copa", "Pantry"}, RUN_ON(12, TERRAIN_PLAIN, {0, 0, false}), 10, 0},
    {{"Despensa", "Larder"}, RUN_ON(12, TERRAIN_RUINS, {4, 0, false}), 1, 1},
    {{"Porão", "Cellar"}, RUN_ON(32, TERRAIN_PLAIN, {4, 0, false}), 3, 1},
    {{"Encanamento", "Plumbing"}, RUN_ON(32, TERRAIN_CAVES, {8, T(TECH_CHEEKS), false}), 10, 2},
    {{"Sala dos cabos", "Cable room"}, RUN_ON(32, TERRAIN_RUINS, {10, T(TECH_TEETH), false}), 9, 2},
    {{"Forro", "Ceiling"}, RUN_ON(64, TERRAIN_PLAIN, {12, T(TECH_CHEEKS), false}), 12, 3},
    {{"Galerias", "Galleries"}, RUN_ON(64, TERRAIN_CAVES, {16, T(TECH_CHEEKS) | T(TECH_TEETH), false}), 9, 3},
    {{"Setor 7", "Sector 7"}, RUN_ON(64, TERRAIN_RUINS, {20, T(TECH_CHEEKS) | T(TECH_TEETH) | T(TECH_CLOCK), false}), 6, 3},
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
    int source = 0;
    if (save_file_path(FILE_NAME, path, sizeof path) &&
        file_load_record_from(path, text, sizeof text, NULL, NULL, &source)) {
        if (source > 0) saves_note_recovery();
        const char *line = strstr(text, "colony ");
        bool sound = line != NULL && sscanf(line, "colony %d %d %u %d %d %d", &c.held, &c.bytes, &c.techs, &c.battles, &c.wins, &c.siege) >= 5 &&
                     c.held >= 0 && c.held <= SECTOR_COUNT && c.bytes >= 0 && c.bytes <= CONQUEST_STOCK &&
                     c.techs < T(TECH_COUNT) && c.battles >= 0 && c.battles <= 1000000 &&
                     c.wins >= 0 && c.wins <= c.battles && c.siege >= 0 && c.siege <= 1000000;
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
        snprintf(text, sizeof text, "colony %d %d %u %d %d %d\n", c->held, c->bytes, c->techs, c->battles, c->wins, c->siege);
        file_write_record(path, text);
    }
}

int conquest_sector(const Conquest *c)
{
    return c->held < SECTOR_COUNT ? c->held : SECTOR_COUNT - 1;
}

HeadStart conquest_garrison(const Conquest *c)
{
    HeadStart all = sectors[conquest_sector(c)].setup.start[SIDE_RIVAL];
    const int siege = !level_rules(level_now())->gives_way ? 0 : c->siege < CONQUEST_SIEGE ? c->siege : CONQUEST_SIEGE;
    all.bytes -= all.bytes * siege / CONQUEST_SIEGE;
    all.techs = siege == CONQUEST_SIEGE ? 0 : all.techs;
    return all;
}

Battles conquest_battle(const Conquest *c, const Battles *b)
{
    const Sector *s = &sectors[conquest_sector(c)];
    Battles next = *b;
    next.setup = s->setup;
    next.setup.start[SIDE_RIVAL] = conquest_garrison(c);
    next.setup.start[SIDE_COLONY] = (HeadStart){.bytes = c->bytes, .techs = c->techs};
    next.seed = s->seed;
    next.foe = (Commander){BY_RIVAL, s->rival};
    return next;
}

Battles battle_next(void)
{
    const Battles *b = battles();
    if (b->free) {
        Battles free_next = *b;
        if (!commander_exists(free_next.foe)) {
            free_next.foe = (Commander){BY_RIVAL, 0};
        }
        if (!commander_exists(free_next.ally)) {
            free_next.ally = (Commander){BY_NOBODY, 0};
        }
        return free_next;
    }
    Battles next = b->conquest ? conquest_battle(conquest(), b) : *b;
    if (!b->conquest) {
        next.setup = (BattleSetup){.size = b->setup.size, .terrain = b->setup.terrain, .pace = PACE_STILL, .run = true};
        next.foe = b->foe.by == BY_RIVAL && commander_exists(b->foe) ? b->foe : (Commander){BY_RIVAL, 0};
    }
    next.sealed = false;
    if (b->conquest || b->ally.by != BY_RIVAL || !commander_exists(b->ally)) { /* in a run an ally writes as it goes: only the game's can */
        next.ally = (Commander){BY_NOBODY, 0};
    }
    next.setup.luck = (uint32_t)b->runs;
    return next;
}

void conquest_record(Conquest *c, const Arena *a)
{
    const Colony *us = &a->colony[SIDE_COLONY];
    if (c->battles < 1000000) {
        c->battles++;
    }
    c->siege = a->outcome == OUTCOME_WON ? 0 : (c->siege < 1000000 ? c->siege + 1 : c->siege);
    if (a->outcome == OUTCOME_WON) {
        if (c->wins < 1000000) {
            c->wins++;
        }
        c->held += c->held < SECTOR_COUNT;
        int bytes = us->stored / 4;
        c->bytes = bytes < CONQUEST_LEAST ? CONQUEST_LEAST : bytes > CONQUEST_STOCK ? CONQUEST_STOCK : bytes;
        for (int t = 0; t < TECH_COUNT; t++) {
            c->techs |= us->tech[t] ? T(t) : 0;
        }
    }
    save(c);
}
