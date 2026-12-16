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

static bool sound(int by, int index)
{
    return by >= BY_RIVAL && by <= BY_NOBODY && index >= 0 && index < (by == BY_RIVAL ? rival_count() : by == BY_SAVE ? SAVE_SLOTS : 1);
}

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
        bool known = terrain >= 0 && terrain < TERRAIN_COUNT && sound(foe, index) && foe != BY_NOBODY;
        if (known && (size == 12 || size == 32 || size == 64)) {
            state.setup = (BattleSetup){.size = size, .terrain = (Terrain)terrain, .faults = faults != 0, .pace = state.setup.pace};
            state.foe = (Commander){(Author)foe, index};
            state.seed = seed;
        }
    } else if (sscanf(line, "with %d %d %d", &foe, &index, &faults) == 3) {
        if (sound(foe, index)) {
            state.ally = (Commander){(Author)foe, index};
        }
        state.conquest = faults != 0;
    } else if (sscanf(line, "best %d %d %d %d %d", &r, &z, &b.wins, &b.best_lead, &b.best_cost) == 5 &&
               r >= 0 && r < BATTLE_RIVALS && z >= 0 && z < BATTLE_SIZES) {
        state.best[r][z] = b;
    } else if (sscanf(line, "pace %d", &r) == 1) {
        state.setup.pace = r >= 0 && r < PACE_COUNT ? (Pace)r : PACE_NORMAL;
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
    state.setup = (BattleSetup){.size = 32, .terrain = TERRAIN_PLAIN, .pace = PACE_NORMAL};
    state.ally = (Commander){BY_NOBODY, 0};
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
    int n = snprintf(text, sizeof text, "next %d %d %d %d %d %u\nwith %d %d %d\npace %d\n", s->size, (int)s->terrain, s->faults, (int)state.foe.by,
                     state.foe.index, (unsigned)state.seed, (int)state.ally.by, state.ally.index, state.conquest, (int)s->pace);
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

/* --- whose program ------------------------------------------------------------ */

void commander_name(Commander c, char *out, size_t size)
{
    switch (c.by) {
    case BY_CHAMPION: snprintf(out, size, "%s", tr(S_BT_CHAMPION)); break;
    case BY_SAVE: snprintf(out, size, tr(S_BT_SAVE), saves_slot(c.index)->name); break;
    case BY_VISITOR: snprintf(out, size, tr(S_BT_VISITOR), battles()->visitor); break;
    case BY_NOBODY: snprintf(out, size, "%s", tr(S_BT_NOBODY)); break;
    default: snprintf(out, size, "%s", rival_at(c.index)->name[i18n_lang()]); break;
    }
}

static bool archive_of(Commander c, char *path, size_t size)
{
    switch (c.by) {
    case BY_CHAMPION: return save_file_path(CHAMPION, path, size);
    case BY_VISITOR: return save_file_path(VISITOR, path, size);
    case BY_SAVE: return saves_slot_path(c.index, COLONY, path, size);
    default: return false;
    }
}

/* Everyone in one line: the rivals, the champion, the visitor, the saves,
 * nobody. */
static int place_of(Commander c)
{
    const int rivals = rival_count();
    switch (c.by) {
    case BY_CHAMPION: return rivals;
    case BY_VISITOR: return rivals + 1;
    case BY_SAVE: return rivals + 2 + c.index;
    case BY_NOBODY: return rivals + 2 + SAVE_SLOTS;
    default: return c.index;
    }
}

static Commander at_place(int at)
{
    const int rivals = rival_count();
    if (at < rivals) {
        return (Commander){BY_RIVAL, at};
    }
    at -= rivals;
    return at == 0 ? (Commander){BY_CHAMPION, 0} : at == 1 ? (Commander){BY_VISITOR, 0}
         : at < 2 + SAVE_SLOTS ? (Commander){BY_SAVE, at - 2} : (Commander){BY_NOBODY, 0};
}

static bool exists(Commander c, bool or_nobody)
{
    char path[SAVE_PATH_BYTES];
    if (c.by == BY_RIVAL || c.by == BY_NOBODY) {
        return c.by == BY_RIVAL || or_nobody;
    }
    bool open_one = c.by == BY_SAVE && c.index == saves_current();
    return !open_one && archive_of(c, path, sizeof path) && file_exists(path);
}

Commander commander_next(Commander c, int dir, bool or_nobody)
{
    const int total = rival_count() + 3 + SAVE_SLOTS;
    int at = place_of(c);
    do {
        at = (at + dir + total) % total;
        c = at_place(at);
    } while (!exists(c, or_nobody));
    return c;
}

bool commander_build(Commander c, BotProgram *out)
{
    char path[SAVE_PATH_BYTES];
    Worktree wt;
    wt_init(&wt);
    bool found = true;
    if (c.by == BY_RIVAL) {
        rival_project(c.index, &wt);
    } else {
        found = archive_of(c, path, sizeof path) && wt_load_or_backup(&wt, path);
    }
    bool ok = found && bot_build(out, &wt);
    wt_free(&wt);
    return ok;
}

bool battle_invite(Battles *b, const Worktree *project, const char *name)
{
    char path[SAVE_PATH_BYTES];
    if (!save_file_path(VISITOR, path, sizeof path) || !wt_save(project, path)) {
        return false;
    }
    snprintf(b->visitor, sizeof b->visitor, "%.24s", name);
    b->foe = (Commander){BY_VISITOR, 0};
    b->conquest = false;
    battles_save();
    return true;
}

/* --- results ------------------------------------------------------------------- */

int battle_cost(const ColonyStats *s)
{
    int earned = s->gathered + s->produced;
    return earned > 0 ? s->steps / earned : 0;
}

void battle_crown(const Worktree *project)
{
    char path[SAVE_PATH_BYTES];
    if (save_file_path(CHAMPION, path, sizeof path)) {
        wt_save(project, path);
    }
}

bool battle_record_win(Battles *b, const Arena *a)
{
    if (b->foe.by != BY_RIVAL) {
        return false;
    }
    BattleRecord *r = &b->best[b->foe.index][battle_size_index(a->w)];
    int lead = arena_score(a, SIDE_COLONY) - arena_score(a, SIDE_RIVAL);
    int cost = battle_cost(&a->colony[SIDE_COLONY].stats);
    bool better = r->wins == 0 || lead > r->best_lead || cost < r->best_cost;
    r->best_lead = r->wins == 0 || lead > r->best_lead ? lead : r->best_lead;
    r->best_cost = r->wins == 0 || cost < r->best_cost ? cost : r->best_cost;
    r->wins++;
    battles_save();
    return better;
}
