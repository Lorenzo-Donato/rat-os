#include "battle/run_script.h"

#include <stdlib.h>
#include <string.h>

#include "arena/match_save.h"
#include "core/files.h"
#include "core/saves.h"

enum { MOST = 4 * 1024 * 1024, ENVELOPE = 22 }; /* of file_write_record, with the NUL */

static const char *const names[] = {"run-ultima.dat", "run-anterior.dat"};

void run_script_init(RunScript *s)
{
    memset(s, 0, sizeof *s);
    rewind_init(&s->code);
}

void run_script_free(RunScript *s)
{
    rewind_free(&s->code);
    run_script_init(s);
}

/* --- keeping -------------------------------------------------------------------- */

static void pass_on(const char *last, const char *before)
{
    char *text = malloc(MOST);
    if (text != NULL && file_load_record(last, text, MOST, NULL, NULL)) {
        file_write_record(before, text);
    }
    free(text);
}

bool run_script_keep(const Match *m, const Rewind *r)
{
    char last[SAVE_PATH_BYTES];
    char before[SAVE_PATH_BYTES];
    if (!m->arena.run || m->arena.outcome == OUTCOME_RUNNING || m->by_hand || r->take_count == 0 || r->takes[0].turn != 0 ||
        !save_file_path(names[SCRIPT_LAST], last, sizeof last) || !save_file_path(names[SCRIPT_BEFORE], before, sizeof before)) {
        return false;
    }
    const size_t played = match_save(m, NULL, 0);
    const size_t size = played + rewind_save(r, NULL, 0) + 1;
    char *text = played > 0 && size + ENVELOPE <= MOST ? malloc(size) : NULL;
    if (text == NULL) {
        return false;
    }
    match_save(m, text, size);
    rewind_save(r, text + played, size - played);
    pass_on(last, before);
    const bool ok = file_write_record(last, text);
    free(text);
    return ok;
}

/* --- reading -------------------------------------------------------------------- */

static void note_luck(void *ctx, const Match *m)
{
    const Arena *a = &m->arena;
    if (a->round >= 0 && a->round < RUN_ROUNDS) {
        ((RunScript *)ctx)->luck[a->round] = a->luck;
    }
}

static bool builds(RunScript *s)
{
    bool ok = true;
    for (int i = 0; i < s->code.take_count && ok; i++) {
        ok = bot_build(&s->code.bot, &s->code.takes[i].code);
    }
    return ok;
}

static bool take(void *ctx, char *text)
{
    static Match match; /* large */
    RunScript *s = ctx;
    const char *played = strstr(text, "match "); /* after the seal */
    char *code = strstr(text, "takes ");
    run_script_free(s);
    bool ok = played != NULL && rewind_load(&s->code, code) && s->code.takes[0].turn == 0 && builds(s);
    if (ok) {
        *code = 0; /* what comes before is the whole match */
        ok = match_load(&match, played, note_luck, s) && match.arena.run;
    }
    if (!ok) {
        run_script_free(s);
        return false;
    }
    s->start = match.start;
    memcpy(s->took, match.arena.colony[SIDE_COLONY].run.took, sizeof s->took);
    s->score = arena_score(&match.arena, SIDE_COLONY) - arena_score(&match.arena, SIDE_RIVAL);
    return true;
}

bool run_script_load(RunScript *s, ScriptAge age)
{
    char path[SAVE_PATH_BYTES];
    char *text = malloc(MOST);
    run_script_free(s);
    const bool ok = text != NULL && save_file_path(names[age], path, sizeof path) && file_load_record(path, text, MOST, take, s);
    free(text);
    return ok;
}

/* --- repeating ------------------------------------------------------------------ */

MatchStart run_script_start(const RunScript *s, uint32_t seed)
{
    MatchStart start = s->start;
    start.seed = seed;
    start.setup.luck = run_same_luck(s->start.setup.luck, s->start.seed, seed);
    return start;
}

void run_script_rewind(RunScript *s)
{
    memset(s->code.bot.last, 0, sizeof s->code.bot.last);
}

/* The module the run took then; on this map a card may be missing. */
static int card_of(const Arena *a, Module m)
{
    for (int i = 0; i < RUN_CARDS && m != MOD_NONE; i++) {
        if (a->colony[SIDE_COLONY].run.offer[i] == (int)m) {
            return i + 1;
        }
    }
    return CARD_BYTES;
}

bool run_script_turn(RunScript *s, Match *m, bool once, BotProgram **colony)
{
    Arena *a = &m->arena;
    const int turn = once && a->turn >= a->round_every ? a->round_every - 1 : a->turn;
    /* how many draws a task takes depends on the map: the next ones begin
     * where they did in the run */
    if (a->round < RUN_ROUNDS && s->luck[a->round] != 0) {
        a->luck = s->luck[a->round];
    }
    if (run_offered(a, SIDE_COLONY)) {
        match_pick(m, card_of(a, (Module)s->took[a->round]));
    }
    *colony = rewind_program(&s->code, turn);
    return *colony != NULL;
}
