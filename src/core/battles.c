#include "core/battles.h"

#include <stdio.h>
#include <string.h>

#include "arena/rivals.h"
#include "arena/scenarios.h"
#include "core/files.h"
#include "core/i18n.h"
#include "core/saves.h"

#define FILE_NAME "batalhas.dat"
#define CHAMPION "arena-campeao.wt"
#define COLONY "arena-colonia.wt"
#define VISITOR "arena-visita.wt"

static Battles state;
static bool loaded;

static void parse_line(const char *line)
{
    int size;
    int terrain;
    int faults;
    int foe;
    int index;
    int r;
    int z;
    unsigned seed;
    BattleRecord b;
    if (sscanf(line, "next %d %d %d %d %d %u", &size, &terrain, &faults, &foe, &index, &seed) == 6) {
        bool known = terrain >= 0 && terrain < TERRAIN_COUNT && foe >= FOE_RIVAL && foe <= FOE_VISITOR && index >= 0;
        if (known && (size == 12 || size == 32 || size == 64) && (foe != FOE_RIVAL || index < rival_count())) {
            state.setup = (BattleSetup){size, (Terrain)terrain, faults != 0};
            state.foe = (FoeKind)foe;
            state.foe_index = index;
            state.seed = seed;
        }
    } else if (sscanf(line, "best %d %d %d %d %d", &r, &z, &b.wins, &b.best_lead, &b.best_cost) == 5 &&
               r >= 0 && r < BATTLE_RIVALS && z >= 0 && z < BATTLE_SIZES) {
        state.best[r][z] = b;
    } else if (strncmp(line, "visitor ", 8) == 0) {
        snprintf(state.visitor, sizeof state.visitor, "%.24s", line + 8);
    }
}

Battles *battles(void)
{
    static char text[4096];
    char path[SAVE_PATH_BYTES];
    if (loaded) {
        return &state;
    }
    loaded = true;
    memset(&state, 0, sizeof state);
    state.setup = (BattleSetup){32, TERRAIN_PLAIN, false};
    state.seed = ARENA_DEFAULT_SEED;
    if (save_file_path(FILE_NAME, path, sizeof path) && file_read_record(path, text, sizeof text)) {
        for (char *line = strtok(text, "\n"); line != NULL; line = strtok(NULL, "\n")) {
            parse_line(line);
        }
    }
    return &state;
}

void battles_save(void)
{
    static char text[4096];
    char path[SAVE_PATH_BYTES];
    if (!loaded || !save_file_path(FILE_NAME, path, sizeof path)) {
        return;
    }
    const BattleSetup *s = &state.setup;
    int n = snprintf(text, sizeof text, "next %d %d %d %d %d %u\n", s->size, (int)s->terrain, s->faults, (int)state.foe,
                     state.foe_index, (unsigned)state.seed);
    if (state.visitor[0] != 0) {
        n += snprintf(text + n, sizeof text - (size_t)n, "visitor %s\n", state.visitor);
    }
    for (int r = 0; r < BATTLE_RIVALS; r++) {
        for (int z = 0; z < BATTLE_SIZES; z++) {
            const BattleRecord *b = &state.best[r][z];
            if (b->wins > 0) {
                n += snprintf(text + n, sizeof text - (size_t)n, "best %d %d %d %d %d\n", r, z, b->wins, b->best_lead, b->best_cost);
            }
        }
    }
    file_write_record(path, text);
}

void battles_forget(void)
{
    loaded = false;
}

int battle_size_index(int size)
{
    return size <= 12 ? 0 : size <= 32 ? 1 : 2;
}

void battle_foe_name(const Battles *b, char *out, size_t size)
{
    if (b->foe == FOE_CHAMPION) {
        snprintf(out, size, "%s", tr(S_BT_CHAMPION));
    } else if (b->foe == FOE_SAVE) {
        const SaveInfo *save = saves_slot(b->foe_index);
        snprintf(out, size, tr(S_BT_SAVE), save != NULL ? save->name : "?");
    } else if (b->foe == FOE_VISITOR) {
        snprintf(out, size, tr(S_BT_VISITOR), b->visitor);
    } else {
        snprintf(out, size, "%s", rival_at(b->foe_index)->name[i18n_lang()]);
    }
}

static bool foe_path(const Battles *b, char *path, size_t size)
{
    switch (b->foe) {
    case FOE_CHAMPION: return save_file_path(CHAMPION, path, size);
    case FOE_VISITOR: return save_file_path(VISITOR, path, size);
    case FOE_SAVE: return saves_slot_path(b->foe_index, COLONY, path, size);
    default: return false;
    }
}

static bool foe_exists(const Battles *b)
{
    char path[SAVE_PATH_BYTES];
    return b->foe == FOE_RIVAL || (foe_path(b, path, sizeof path) && file_exists(path));
}

void battle_next_foe(Battles *b, int dir)
{
    /* one line of foes: the rivals, the champion, the visitor, the saves */
    const int champion = rival_count();
    const int visitor = champion + 1;
    const int first_save = visitor + 1;
    const int total = first_save + SAVE_SLOTS;
    int at = b->foe == FOE_RIVAL ? b->foe_index : b->foe == FOE_CHAMPION ? champion : b->foe == FOE_VISITOR ? visitor : first_save + b->foe_index;
    do {
        at = (at + dir + total) % total;
        b->foe = at < champion ? FOE_RIVAL : at == champion ? FOE_CHAMPION : at == visitor ? FOE_VISITOR : FOE_SAVE;
        b->foe_index = b->foe == FOE_RIVAL ? at : b->foe == FOE_SAVE ? at - first_save : 0;
    } while (!foe_exists(b) || (b->foe == FOE_SAVE && b->foe_index == saves_current()));
}

bool battle_invite(Battles *b, const Worktree *project, const char *name)
{
    char path[SAVE_PATH_BYTES];
    if (!save_file_path(VISITOR, path, sizeof path) || !wt_save(project, path)) {
        return false;
    }
    snprintf(b->visitor, sizeof b->visitor, "%.24s", name);
    b->foe = FOE_VISITOR;
    b->foe_index = 0;
    battles_save();
    return true;
}

bool battle_build_foe(const Battles *b, BotProgram *out)
{
    char path[SAVE_PATH_BYTES];
    Worktree wt;
    wt_init(&wt);
    bool found = true;
    if (b->foe == FOE_RIVAL) {
        rival_project(b->foe_index, &wt);
    } else {
        found = foe_path(b, path, sizeof path) && (wt_load(&wt, path) || wt_load_or_backup(&wt, path));
    }
    bool ok = found && bot_build(out, &wt);
    wt_free(&wt);
    return ok;
}

int battle_cost(const ColonyStats *s)
{
    int earned = s->gathered + s->produced;
    return earned > 0 ? s->steps / earned : 0;
}

bool battle_record_win(Battles *b, const Arena *a, const Worktree *project)
{
    char path[SAVE_PATH_BYTES];
    if (save_file_path(CHAMPION, path, sizeof path)) {
        wt_save(project, path);
    }
    if (b->foe != FOE_RIVAL) {
        return false;
    }
    BattleRecord *r = &b->best[b->foe_index][battle_size_index(a->w)];
    int lead = arena_score(a, SIDE_COLONY) - arena_score(a, SIDE_RIVAL);
    int cost = battle_cost(&a->colony[SIDE_COLONY].stats);
    bool better = r->wins == 0 || lead > r->best_lead || cost < r->best_cost;
    r->best_lead = r->wins == 0 || lead > r->best_lead ? lead : r->best_lead;
    r->best_cost = r->wins == 0 || cost < r->best_cost ? cost : r->best_cost;
    r->wins++;
    battles_save();
    return better;
}
