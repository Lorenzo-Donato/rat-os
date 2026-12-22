#include "core/matches.h"

#include <stdio.h>
#include <string.h>

#include "core/files.h"
#include "core/saves.h"

#define FILE_NAME "partidas.dat"
#define LINE "%lld %d %d %u %d %d %d %d %d %d %d "

enum { MOST = MATCHES_KEPT * 200 + 1 };

static Matches state;
static bool loaded;

static void put(const MatchNote *m)
{
    if (state.count == MATCHES_KEPT) {
        memmove(state.at, state.at + 1, sizeof state.at[0] * (MATCHES_KEPT - 1));
        state.count--;
    }
    state.at[state.count++] = *m;
}

/* A line that makes no sense is left out; the others stay. */
static void parse_line(const char *line)
{
    MatchNote m;
    int mode = 0;
    int won = 0;
    int name = 0;
    memset(&m, 0, sizeof m);
    const bool learned = strncmp(line, "v3 ", 3) == 0;
    const bool legacy = !learned && strncmp(line, "v2 ", 3) != 0;
    if (!legacy) line += 3;
    if (learned) {
        int offset = 0;
        if (sscanf(line, "%d %d %d %d %n", &m.rival_id, &m.opening, &m.reward, &m.lineage, &offset) != 4 ||
            m.rival_id < 0 || m.rival_id > 64 || m.opening < 0 || m.opening > 2 ||
            m.reward < 0 || m.reward > 2 || m.lineage < 0 || m.lineage > 5) return;
        line += offset;
    }
    if (sscanf(line, LINE "%n", &m.when, &mode, &m.size, &m.seed, &won, &m.mine, &m.theirs, &m.turns, &m.wasted, &m.cost, &m.version, &name) == 11 &&
        name > 0 && mode >= 0 && mode < MATCH_MODES && (m.size == 12 || m.size == 32 || m.size == 64) &&
        won >= 0 && won <= 2 && m.turns >= 0 && m.turns <= 100000 && m.wasted >= 0 && m.wasted <= 100 &&
        m.mine >= -1000000 && m.mine <= 1000000 && m.theirs >= -1000000 && m.theirs <= 1000000 &&
        m.cost >= -1 && m.cost <= 100000000 && m.version >= 0 && m.version <= 1000000) {
        if (legacy && m.cost == 0) m.cost = -1;
        m.mode = (MatchMode)mode;
        m.won = won == 1;
        m.draw = won == 2; /* Legacy files only distinguished wins from non-wins. */
        snprintf(m.foe, sizeof m.foe, "%.39s", line + name);
        m.foe[strcspn(m.foe, "\r\n")] = 0;
        put(&m);
    }
}

const Matches *matches(void)
{
    static char text[MOST];
    char path[SAVE_PATH_BYTES];
    if (!loaded) {
        loaded = true;
        memset(&state, 0, sizeof state);
        int source = 0;
        if (save_file_path(FILE_NAME, path, sizeof path) &&
            file_load_record_from(path, text, sizeof text, NULL, NULL, &source)) {
            if (source > 0) saves_note_recovery();
            for (char *line = strtok(text, "\n"); line != NULL; line = strtok(NULL, "\n")) {
                parse_line(line);
            }
        }
    }
    return &state;
}

/* Compare smoothed win rates using integer arithmetic. Each opening
 * starts with one virtual draw. A loss favors trying an unused opening.
 * The high bits remember the most successful surviving hive family. */
uint8_t matches_lesson(const Matches *history, int rival_id, int size)
{
    int reward[3] = {1, 1, 1}, games[3] = {1, 1, 1}, roots[6] = {0};
    int best = 0, family = 0;
    for (int i = history->count - 1, n = 0; i >= 0 && n < 12; i--) {
        const MatchNote *m = &history->at[i];
        if (!rival_id || m->rival_id != rival_id || m->size != size ||
            (unsigned)m->opening >= 3 || (unsigned)m->lineage >= 6 ||
            (m->mode != MATCH_SOLO && m->mode != MATCH_FREE)) continue;
        n++;
        reward[m->opening] += m->reward;
        games[m->opening]++;
        if (m->lineage) roots[m->lineage] += n <= 4 ? 2 : 1;
    }
    for (int i = 1; i < 3; i++) {
        if (reward[i] * games[best] > reward[best] * games[i]) best = i;
    }
    for (int i = 1; i <= 5; i++) {
        if (roots[i] > roots[family]) family = i;
    }
    return (uint8_t)(best + 4 * family);
}

void matches_add(const MatchNote *m)
{
    static char text[MOST];
    char path[SAVE_PATH_BYTES];
    size_t n = 0;
    matches();
    put(m);
    if (!save_file_path(FILE_NAME, path, sizeof path)) {
        return;
    }
    text[0] = 0;
    for (int i = 0; i < state.count && n + 200 < sizeof text; i++) {
        const MatchNote *k = &state.at[i];
        n += (size_t)snprintf(text + n, sizeof text - n, "v3 %d %d %d %d " LINE "%s\n", k->rival_id, k->opening, k->reward, k->lineage, k->when, (int)k->mode, k->size, (unsigned)k->seed, k->draw ? 2 : k->won, k->mine, k->theirs,
                              k->turns, k->wasted, k->cost, k->version, k->foe);
    }
    file_write_record(path, text);
}

void matches_forget(void)
{
    loaded = false;
}
