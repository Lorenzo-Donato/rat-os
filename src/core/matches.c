#include "core/matches.h"

#include <stdio.h>
#include <string.h>

#include "core/files.h"
#include "core/saves.h"

#define FILE_NAME "partidas.dat"
#define LINE "%lld %d %d %u %d %d %d %d %d %d %d "

enum { MOST = MATCHES_KEPT * 200 };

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
    const bool legacy = strncmp(line, "v2 ", 3) != 0;
    if (!legacy) line += 3;
    if (sscanf(line, LINE "%n", &m.when, &mode, &m.size, &m.seed, &won, &m.mine, &m.theirs, &m.turns, &m.wasted, &m.cost, &m.version, &name) == 11 &&
        name > 0 && mode >= 0 && mode < MATCH_MODES && m.turns >= 0 && m.wasted >= 0 && m.wasted <= 100) {
        if (legacy && m.cost == 0) m.cost = -1;
        m.mode = (MatchMode)mode;
        m.won = won == 1;
        snprintf(m.foe, sizeof m.foe, "%.39s", line + name);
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
        if (save_file_path(FILE_NAME, path, sizeof path) && file_read_record(path, text, sizeof text)) {
            for (char *line = strtok(text, "\n"); line != NULL; line = strtok(NULL, "\n")) {
                parse_line(line);
            }
        }
    }
    return &state;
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
        n += (size_t)snprintf(text + n, sizeof text - n, "v2 " LINE "%s\n", k->when, (int)k->mode, k->size, (unsigned)k->seed, k->won, k->mine, k->theirs,
                              k->turns, k->wasted, k->cost, k->version, k->foe);
    }
    file_write_record(path, text);
}

void matches_forget(void)
{
    loaded = false;
}
