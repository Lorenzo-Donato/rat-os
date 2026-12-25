#include "scenes/arena/run_keep.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/match_save.h"
#include "battle/conquest.h"
#include "core/files.h"
#include "core/saves.h"

#define FILE_NAME "run.dat"
#define HEAD "desk %d %d %d %d %d %d\n"

enum { MOST = 4 * 1024 * 1024 };

static bool in_progress(const ArenaSession *s)
{
    const Arena *now = s->replaying || s->desk.trying > 0 || s->desk.tried ? &s->present.arena : &s->match.arena;
    return now->run && now->turn > 0 && now->outcome == OUTCOME_RUNNING;
}

/* Which battle it is: -1 for a run on its own, or the sector. */
static int which(const Battles *b)
{
    return b->conquest ? conquest_sector(conquest()) : -1;
}

void run_forget(void)
{
    char path[SAVE_PATH_BYTES];
    if (save_file_path(FILE_NAME, path, sizeof path)) {
        file_remove_all(path);
    }
}

bool run_keep(const ArenaSession *s)
{
    char path[SAVE_PATH_BYTES];
    if (!in_progress(s)) return true;
    if (!save_file_path(FILE_NAME, path, sizeof path)) return false;
    const Match *m = s->replaying || s->desk.trying > 0 || s->desk.tried ? &s->present : &s->match;
    char head[120];
    const int n = snprintf(head, sizeof head, HEAD, which(&s->battle), s->battle.foe.index, s->desk.read, s->desk.rehearsed, s->retakes, s->practice);
    const size_t played = match_save(m, NULL, 0);
    const size_t lost = waste_save(&s->waste, NULL, 0);
    const size_t rest = (size_t)n + played + lost;
    size_t code = rewind_save(&s->rewind, NULL, 0);
    /* The record envelope also needs 21 bytes and a terminator. */
    if (played == 0 || rest + 22 > MOST) return false;
    code = rest + code + 22 <= MOST ? code : 0; /* without it, only what was done is known */
    const size_t size = rest + code + 1;
    char *text = malloc(size);
    if (text != NULL) {
        memcpy(text, head, (size_t)n);
        match_save(m, text + n, size - (size_t)n);
        waste_save(&s->waste, text + n + played, size - (size_t)n - played);
        if (code > 0) {
            rewind_save(&s->rewind, text + rest, code + 1);
        }
        bool ok = file_write_record(path, text);
        free(text);
        return ok;
    }
    return false;
}

static void tell_story(void *ctx, const Match *m)
{
    ArenaSession *s = ctx;
    chronicle_note(&s->story, m);
    waste_note(&s->waste, m, NULL);
}

static void tell_reactions(void *ctx, const Match *m)
{
    reactions_note(&((ArenaSession *)ctx)->told, m);
}

/* The programs of the time play it all again: what they thought, and what
 * they were told, is there as if nobody had left. */
static bool relive(ArenaSession *s, const char *lost)
{
    const Programs programs = session_programs(s);
    const char *code = lost != NULL ? strstr(lost, "\ntakes ") : NULL;
    reactions_start(&s->told);
    if (code == NULL || !rewind_load(&s->rewind, code + 1)) {
        return false;
    }
    if (rewind_relive(&s->rewind, &s->match, &programs, &s->present, tell_reactions, s)) {
        memcpy(s->bot.last, s->rewind.bot.last, sizeof s->bot.last);
        return true;
    }
    reactions_start(&s->told);
    return false;
}

static bool take(void *ctx, char *text)
{
    ArenaSession *s = ctx;
    const Battles next = battle_next();
    int sector = 0;
    int foe = 0;
    int read = 0;
    int rehearsed = 0;
    int retakes = 0;
    int practice = 0;
    const char *body = strstr(text, "match ");
    const char *head = strstr(text, "desk ");
    if (head == NULL || body == NULL || sscanf(head, HEAD, &sector, &foe, &read, &rehearsed, &retakes, &practice) != 6 ||
        next.free || sector != which(&next) || foe < 0 || foe >= BATTLE_RIVALS) {
        return false;
    }
    chronicle_start(&s->story, &s->match.arena);
    waste_start(&s->waste, &s->match.arena);
    if (!match_load(&s->match, body, tell_story, s) || !s->match.arena.run) {
        return false;
    }
    const char *lost = strstr(body, "waste ");
    waste_load(&s->waste, lost); /* without it, the causes are known and the lines are not */
    ledger_rebuild(&s->ledger, &s->match);
    const int turn = s->match.arena.turn;
    s->battle = next;
    s->battle.setup = s->match.start.setup;
    s->battle.seed = s->match.start.seed;
    s->battle.foe = (Commander){BY_RIVAL, foe};
    s->allied = s->match.start.ally > 0;
    s->battle.ally = s->allied ? (Commander){BY_RIVAL, s->match.start.ally - 1} : (Commander){BY_NOBODY, 0};
    commander_name(s->battle.foe, s->foe_name, sizeof s->foe_name);
    const bool known = relive(s, lost);
    for (int i = 0; i < ARENA_MAX_UNITS && turn > 0 && !known; i++) {
        s->bot.last[i] = s->foe.last[i] = s->ally.last[i] = s->match.inputs[turn - 1].intents[i];
    }
    s->retakes = retakes;
    s->practice = practice != 0;
    s->desk.read = read;
    s->desk.rehearsed = rehearsed;
    return true;
}

bool run_take_back(ArenaSession *s)
{
    char path[SAVE_PATH_BYTES];
    if (!save_file_path(FILE_NAME, path, sizeof path)) {
        return false;
    }
    char *text = malloc(MOST);
    int source = 0;
    const bool back = text != NULL && file_load_record_from(path, text, MOST, take, s, &source);
    if (back && source > 0) {
        saves_note_recovery();
    }
    free(text);
    return back;
}
