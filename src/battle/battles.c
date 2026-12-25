#include "battle/battles.h"

#include <stdio.h>
#include <string.h>

#include "arena/rivals.h"
#include "arena/scenarios.h"
#include "core/files.h"
#include "core/i18n.h"
#include "core/saves.h"
#include "progress/project.h"

#define FILE_NAME "batalhas.dat"
#define CHAMPION "arena-campeao.wt"
#define COLONY "arena-colonia.wt"
#define VISITOR "arena-visita.wt"

static Battles state;
static bool loaded;

static bool sound(int by, int index)
{
    if (by == BY_VERSION) {
        return index > 0;
    }
    return by >= BY_RIVAL && by <= BY_NOBODY && index >= 0 && index < (by == BY_RIVAL ? rival_count() : by == BY_SAVE ? SAVE_SLOTS : 1);
}

static bool within(int value, int least, int most)
{
    return value >= least && value <= most;
}

/* Each reader takes the rest of its line, and leaves the state alone when
 * the line makes no sense. */

static void read_next(const char *line)
{
    int size, terrain, faults, foe, index;
    unsigned seed;
    if (sscanf(line, "%d %d %d %d %d %u", &size, &terrain, &faults, &foe, &index, &seed) != 6) {
        return;
    }
    const bool known = within(terrain, 0, TERRAIN_COUNT - 1) && sound(foe, index) && foe != BY_NOBODY;
    if (known && (size == 12 || size == 32 || size == 64)) {
        state.setup = (BattleSetup){.size = size, .terrain = (Terrain)terrain, .faults = faults != 0, .pace = state.setup.pace};
        state.foe = (Commander){(Author)foe, index};
        state.seed = seed;
    }
}

static void read_with(const char *line)
{
    int ally, index, conquest;
    if (sscanf(line, "%d %d %d", &ally, &index, &conquest) != 3) {
        return;
    }
    if (sound(ally, index)) {
        state.ally = (Commander){(Author)ally, index};
    }
    state.conquest = conquest != 0;
}

static bool read_record(const char *line, int *rival, int *size, BattleRecord *b)
{
    return sscanf(line, "%d %d %d %d %d", rival, size, &b->wins, &b->best_lead, &b->best_cost) == 5 &&
           within(*rival, 0, BATTLE_RIVALS - 1) && within(*size, 0, BATTLE_SIZES - 1) &&
           within(b->wins, 0, 1000000) && within(b->best_lead, -1000000, 1000000) &&
           (b->best_cost == COST_NA || within(b->best_cost, 0, 100000000));
}

static void read_best2(const char *line)
{
    int rival, size;
    BattleRecord b;
    if (read_record(line, &rival, &size, &b)) {
        state.best[rival][size] = b;
    }
}

/* Older files wrote 0 for a win that gathered nothing. */
static void read_best(const char *line)
{
    int rival, size;
    BattleRecord b;
    if (read_record(line, &rival, &size, &b)) {
        b.best_cost = b.best_cost == 0 ? COST_NA : b.best_cost;
        state.best[rival][size] = b;
    }
}

static void read_runs(const char *line)
{
    int runs, wins, seals;
    if (sscanf(line, "%d %d %d", &runs, &wins, &seals) == 3 &&
        within(runs, 0, 1000000) && within(wins, 0, runs) && within(seals, 0, RUN_ROUNDS)) {
        state.runs = runs;
        state.run_wins = wins;
        state.best_seals = seals;
    }
}

static void read_free(const char *line)
{
    int unlocked;
    if (sscanf(line, "%d", &unlocked) == 1 && within(unlocked, 0, 1)) {
        state.free = unlocked == 1;
    }
}

static void read_solo(const char *line)
{
    int sealed, played, wins;
    if (sscanf(line, "%d %d %d", &sealed, &played, &wins) == 3 &&
        within(sealed, 0, 1) && within(played, 0, 1000000) && within(wins, 0, played)) {
        state.sealed = sealed == 1;
        state.solo = played;
        state.solo_wins = wins;
    }
}

static void read_pace(const char *line)
{
    int pace;
    if (sscanf(line, "%d", &pace) == 1) {
        state.setup.pace = within(pace, 0, PACE_COUNT - 1) ? (Pace)pace : PACE_NORMAL;
    }
}

static void read_visitor(const char *line)
{
    snprintf(state.visitor, sizeof state.visitor, "%.24s", line);
    state.visitor[strcspn(state.visitor, "\r\n")] = 0;
}

static void parse_line(const char *line)
{
    static const struct {
        const char *word;
        void (*read)(const char *line);
    } lines[] = {
        {"next ", read_next}, {"with ", read_with}, {"best ", read_best}, {"best2 ", read_best2}, {"runs ", read_runs},
        {"free ", read_free}, {"solo ", read_solo}, {"pace ", read_pace}, {"visitor ", read_visitor},
    };
    for (size_t i = 0; i < sizeof lines / sizeof lines[0]; i++) {
        const size_t length = strlen(lines[i].word);
        if (strncmp(line, lines[i].word, length) == 0) {
            lines[i].read(line + length);
        }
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
    int source = 0;
    if (save_file_path(FILE_NAME, path, sizeof path) &&
        file_load_record_from(path, text, sizeof text, NULL, NULL, &source)) {
        if (source > 0) saves_note_recovery();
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
    int n = snprintf(text, sizeof text, "next %d %d %d %d %d %u\nwith %d %d %d\npace %d\nfree %d\nruns %d %d %d\nsolo %d %d %d\n", s->size, (int)s->terrain, s->faults, (int)state.foe.by,
                     state.foe.index, (unsigned)state.seed, (int)state.ally.by, state.ally.index, state.conquest, (int)s->pace, state.free, state.runs, state.run_wins, state.best_seals,
                     state.sealed, state.solo, state.solo_wins);
    if (state.visitor[0] != 0) {
        n += snprintf(text + n, sizeof text - (size_t)n, "visitor %s\n", state.visitor);
    }
    for (int r = 0; r < BATTLE_RIVALS; r++) {
        for (int z = 0; z < BATTLE_SIZES; z++) {
            const BattleRecord *b = &state.best[r][z];
            if (b->wins > 0) {
                n += snprintf(text + n, sizeof text - (size_t)n, "best2 %d %d %d %d %d\n", r, z, b->wins, b->best_lead, b->best_cost);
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

static const Version *version_of(Commander c)
{
    return c.index > 0 ? history_find(project_history(project_arena()), c.index) : NULL;
}

static void version_name(Commander c, char *out, size_t size)
{
    const Version *v = version_of(c);
    snprintf(out, size, tr(S_BT_VERSION), c.index, v != NULL && v->note[0] != 0 ? v->note : "-");
}

void commander_name(Commander c, char *out, size_t size)
{
    switch (c.by) {
    case BY_CHAMPION: snprintf(out, size, "%s", tr(S_BT_CHAMPION)); break;
    case BY_SAVE: snprintf(out, size, tr(S_BT_SAVE), saves_slot(c.index)->name); break;
    case BY_VISITOR: snprintf(out, size, tr(S_BT_VISITOR), battles()->visitor); break;
    case BY_NOBODY: snprintf(out, size, "%s", tr(S_BT_NOBODY)); break;
    case BY_VERSION: version_name(c, out, size); break;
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

/* Everyone in one line: the rivals, the champion, the player's versions
 * from the newest, the visitor, the saves, nobody. */
static int place_of(Commander c)
{
    const int versions = rival_count() + 1;
    const int after = versions + HISTORY_MAX;
    switch (c.by) {
    case BY_CHAMPION: return versions - 1;
    case BY_VERSION: {
        const Versions *h = project_history(project_arena());
        const Version *v = version_of(c);
        return v != NULL ? versions + h->count - 1 - (int)(v - h->at) : versions;
    }
    case BY_VISITOR: return after;
    case BY_SAVE: return after + 1 + c.index;
    case BY_NOBODY: return after + 1 + SAVE_SLOTS;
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
    if (at == 0) {
        return (Commander){BY_CHAMPION, 0};
    }
    at--;
    if (at < HISTORY_MAX) {
        const Versions *h = project_history(project_arena());
        return (Commander){BY_VERSION, at < h->count ? h->at[h->count - 1 - at].number : 0};
    }
    at -= HISTORY_MAX;
    return at == 0 ? (Commander){BY_VISITOR, 0} : at <= SAVE_SLOTS ? (Commander){BY_SAVE, at - 1} : (Commander){BY_NOBODY, 0};
}

bool commander_exists(Commander c)
{
    char path[SAVE_PATH_BYTES];
    char alt[SAVE_PATH_BYTES + 8];
    switch (c.by) {
    case BY_RIVAL: return c.index >= 0 && c.index < rival_count();
    case BY_NOBODY: return true;
    case BY_VERSION: return version_of(c) != NULL;
    case BY_SAVE:
        if (c.index < 0 || c.index >= SAVE_SLOTS || c.index == saves_current() ||
            !saves_slot(c.index)->used || saves_slot(c.index)->incompatible) {
            return false; /* empty, incompatible or the one being played */
        }
        break;
    default: break;
    }
    if (!archive_of(c, path, sizeof path)) {
        return false;
    }
    return file_exists(path) ||
           (snprintf(alt, sizeof alt, "%s.bak", path) < (int)sizeof alt && file_exists(alt)) ||
           (snprintf(alt, sizeof alt, "%s.tmp", path) < (int)sizeof alt && file_exists(alt));
}

Commander commander_next(Commander c, int dir, bool or_nobody)
{
    const int total = rival_count() + HISTORY_MAX + 3 + SAVE_SLOTS;
    int at = place_of(c);
    do {
        at = (at + dir + total) % total;
        c = at_place(at);
    } while (!commander_exists(c) || (c.by == BY_NOBODY && !or_nobody));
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
    } else if (c.by == BY_VERSION) {
        const Version *v = version_of(c);
        found = v != NULL && history_read(v, &wt);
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
    b->free = true;
    battles_save();
    return true;
}

/* --- results ------------------------------------------------------------------- */

const char *battle_metric(int value, char out[16])
{
    if (value == COST_NA) return "N/A";
    snprintf(out, 16, "%d", value);
    return out;
}

int battle_cost(const ColonyStats *s)
{
    long long earned = (long long)s->gathered + s->produced;
    return earned > 0 ? (int)(s->steps / earned) : COST_NA;
}

void battle_crown(const Worktree *project)
{
    char path[SAVE_PATH_BYTES];
    if (save_file_path(CHAMPION, path, sizeof path)) {
        wt_save(project, path);
    }
}

void battle_record_solo(Battles *b, const Arena *a)
{
    if (b->solo < 1000000) {
        b->solo++;
        b->solo_wins += a->outcome == OUTCOME_WON;
    }
    battles_save();
}

void battle_record_run(Battles *b, const Arena *a, bool allied)
{
    const int seals = a->colony[SIDE_COLONY].run.seals;
    if (b->runs < 1000000) {
        b->runs++;
        b->run_wins += a->outcome == OUTCOME_WON && !allied;
    }
    b->best_seals = seals > b->best_seals && !allied ? seals : b->best_seals;
    battles_save();
}

bool battle_record_win(Battles *b, const Arena *a)
{
    if (b->foe.by != BY_RIVAL) {
        return false;
    }
    BattleRecord *r = &b->best[b->foe.index][battle_size_index(a->w)];
    int lead = arena_score(a, SIDE_COLONY) - arena_score(a, SIDE_RIVAL);
    int cost = battle_cost(&a->colony[SIDE_COLONY].stats);
    bool cheaper = cost >= 0 && (r->best_cost < 0 || cost < r->best_cost);
    bool better = r->wins == 0 || lead > r->best_lead || cheaper;
    r->best_lead = r->wins == 0 || lead > r->best_lead ? lead : r->best_lead;
    r->best_cost = r->wins == 0 || cheaper ? cost : r->best_cost;
    if (r->wins < 1000000) {
        r->wins++;
    }
    battles_save();
    return better;
}
