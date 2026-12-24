#include "arena/rewind.h"

#include "arena/run.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { EVERY = 20 };        /* turns between states kept, besides the start of each round */

struct Checkpoint {
    int turn;
    Arena arena;
    ArenaLog log, before;
    int rival_back;
    int steps;
    Intent last[3][ARENA_MAX_UNITS]; /* of the colony's program, the ally's and the rival's */
};

void rewind_init(Rewind *r)
{
    memset(r, 0, sizeof *r);
    bot_init(&r->bot);
    r->running = -1;
}

static void forget(Rewind *r, int checkpoints, int takes)
{
    while (r->count > checkpoints) {
        free(r->at[--r->count]);
    }
    while (r->take_count > takes) {
        wt_free(&r->takes[--r->take_count].code);
    }
}

void rewind_free(Rewind *r)
{
    forget(r, 0, 0);
    free(r->at);
    free(r->takes);
    bot_free(&r->bot);
    rewind_init(r);
}

/* --- keeping ----------------------------------------------------------------------- */

static bool copy_code(Worktree *dst, const Worktree *code)
{
    size_t need = wt_serialize(code, NULL, 0) + 1;
    char *data = malloc(need);
    wt_init(dst);
    bool ok = data != NULL;
    if (ok) {
        wt_serialize(code, data, need);
        ok = wt_deserialize(dst, data, need - 1);
    }
    free(data);
    return ok;
}

/* Room for one more take; NULL if there is no memory. */
static Take *next_take(Rewind *r)
{
    if (r->take_count == r->take_room) {
        int room = r->take_room * 2 + 8;
        Take *more = realloc(r->takes, (size_t)room * sizeof *more);
        if (more == NULL) {
            return NULL;
        }
        r->takes = more;
        r->take_room = room;
    }
    return &r->takes[r->take_count];
}

static void note_code(Rewind *r, int turn, const BotProgram *bot)
{
    if (bot == NULL || (r->take_count > 0 && r->takes[r->take_count - 1].revision == bot->revision)) {
        return;
    }
    Take *t = next_take(r);
    if (t == NULL) {
        return;
    }
    t->turn = turn;
    t->revision = bot->revision;
    r->take_count += copy_code(&t->code, &bot->build);
}

static void keep_last(Intent *out, const BotProgram *bot)
{
    if (bot != NULL) {
        memcpy(out, bot->last, sizeof bot->last);
    }
}

static void keep_state(Rewind *r, const Match *m, const Programs *p)
{
    const Arena *a = &m->arena;
    const bool round = a->round_every > 0 && a->turn % a->round_every == 0;
    if ((a->turn % EVERY != 0 && !round) || (r->count > 0 && r->at[r->count - 1]->turn >= a->turn)) {
        return;
    }
    if (r->count == r->room) {
        int room = r->room * 2 + 16;
        Checkpoint **more = realloc(r->at, (size_t)room * sizeof *more);
        if (more == NULL) {
            return;
        }
        r->at = more;
        r->room = room;
    }
    Checkpoint *c = calloc(1, sizeof *c);
    if (c == NULL) {
        return;
    }
    c->turn = a->turn;
    c->arena = *a;
    c->log = m->log;
    c->before = m->before;
    c->rival_back = m->rival_back;
    c->steps = m->steps;
    keep_last(c->last[0], p->colony);
    keep_last(c->last[1], p->ally);
    keep_last(c->last[2], p->rival);
    r->at[r->count++] = c;
}

void rewind_note(Rewind *r, const Match *m, const Programs *p)
{
    note_code(r, m->arena.turn, p->colony);
    keep_state(r, m, p);
}

void rewind_cut(Rewind *r, int turn)
{
    int checkpoints = r->count;
    int takes = r->take_count;
    while (checkpoints > 0 && r->at[checkpoints - 1]->turn > turn) {
        checkpoints--;
    }
    while (takes > 0 && r->takes[takes - 1].turn >= turn) {
        takes--;
    }
    forget(r, checkpoints, takes);
    r->running = -1;
}

/* --- going back ---------------------------------------------------------------------- */

static void set_last(BotProgram *bot, const Intent *last)
{
    if (bot != NULL) {
        memcpy(bot->last, last, sizeof bot->last);
    }
}

void rewind_enter(Rewind *r, const Programs *p)
{
    keep_last(r->foe_last, p->rival);
    keep_last(r->ally_last, p->ally);
    r->running = -1;
}

void rewind_leave(Rewind *r, const Programs *p)
{
    set_last(p->rival, r->foe_last);
    set_last(p->ally, r->ally_last);
}

/* The program that ran in the turn about to be played. */
static bool run_take_of(Rewind *r, int turn)
{
    int k = r->take_count - 1;
    while (k > 0 && r->takes[k].turn > turn) {
        k--;
    }
    if (k < 0 || r->takes[k].turn > turn) {
        return false; /* played in another sitting: only what it did is known */
    }
    if (k != r->running) {
        Intent last[ARENA_MAX_UNITS];
        memcpy(last, r->bot.last, sizeof last);
        bool ok = bot_build(&r->bot, &r->takes[k].code);
        memcpy(r->bot.last, last, sizeof last);
        r->running = ok ? k : -1;
    }
    return r->running == k;
}

BotProgram *rewind_program(Rewind *r, int turn)
{
    return run_take_of(r, turn) ? &r->bot : NULL;
}

static void restore(Rewind *r, const Checkpoint *c, const Match *real, const Programs *p, Match *m)
{
    *m = *real;
    match_forget_after(m, c->turn);
    m->arena = c->arena;
    m->log = c->log;
    m->before = c->before;
    m->rival_back = c->rival_back;
    m->steps = c->steps;
    memset(m->reports, 0, sizeof m->reports);
    memset(m->minds, 0, sizeof m->minds);
    memcpy(r->bot.last, c->last[0], sizeof r->bot.last);
    set_last(p->ally, c->last[1]);
    set_last(p->rival, c->last[2]);
}

/* The nearest state from which the turn itself is still to be played. */
static const Checkpoint *before(const Rewind *r, int turn)
{
    const Checkpoint *best = NULL;
    for (int i = 0; i < r->count; i++) {
        if (r->at[i]->turn < turn || r->at[i]->turn == 0) {
            best = r->at[i];
        }
    }
    return best;
}

/* What was recorded, without running any program: no reports. */
static void play_recorded(const Match *real, int turn, Match *m)
{
    *m = *real;
    match_forget_after(m, turn);
    memset(m->reports, 0, sizeof m->reports);
    memset(m->minds, 0, sizeof m->minds);
    if (turn > 0) {
        match_state_at(real, turn - 1, &m->arena);
        match_remember_positions(m);
    }
    match_state_at(real, turn, &m->arena);
}

void rewind_to(Rewind *r, const Match *real, int turn, const Programs *p, Match *m)
{
    const Checkpoint *c = before(r, turn);
    if (real->by_hand || c == NULL || r->take_count == 0) {
        play_recorded(real, turn, m);
        return;
    }
    const bool near = r->running >= 0 && m->arena.turn < turn && m->arena.turn >= c->turn;
    if (!near) {
        restore(r, c, real, p, m);
    }
    while (m->arena.turn < turn && m->arena.outcome == OUTCOME_RUNNING) {
        if (!run_take_of(r, m->arena.turn)) {
            play_recorded(real, turn, m);
            return;
        }
        match_play_turn(m, &(Programs){&r->bot, p->ally, p->rival});
    }
}

/* --- left in the middle ---------------------------------------------------------------- */

#define HEAD "takes %d\n"
#define TAKE "take %d %llu %zu\n"

size_t rewind_save(const Rewind *r, char *out, size_t size)
{
    char line[80];
    size_t used = 0;
    for (int i = -1; i < r->take_count; i++) {
        const Take *t = i >= 0 ? &r->takes[i] : NULL;
        const size_t code = t != NULL ? wt_serialize(&t->code, NULL, 0) : 0;
        const size_t n = (size_t)(t != NULL ? snprintf(line, sizeof line, TAKE, t->turn, (unsigned long long)t->revision, code)
                                            : snprintf(line, sizeof line, HEAD, r->take_count));
        if (used + n + code + 1 <= size) {
            memcpy(out + used, line, n + 1);
            if (t != NULL) {
                wt_serialize(&t->code, out + used + n, size - used - n);
            }
        }
        used += n + code;
    }
    return used;
}

/* One take into r; where the next begins, or NULL. */
static const char *get_take(Rewind *r, const char *s)
{
    int turn = 0;
    unsigned long long revision = 0;
    size_t code = 0;
    const char *body = strchr(s, '\n');
    const int before = r->take_count > 0 ? r->takes[r->take_count - 1].turn : 0;
    if (body == NULL || sscanf(s, TAKE, &turn, &revision, &code) != 3 || turn < before || turn >= MATCH_MAX_TURNS || code > strlen(body + 1)) {
        return NULL;
    }
    Take *t = next_take(r);
    if (t == NULL) {
        return NULL;
    }
    t->turn = turn;
    t->revision = revision;
    wt_init(&t->code);
    if (!wt_deserialize(&t->code, body + 1, code)) {
        wt_free(&t->code);
        return NULL;
    }
    r->take_count++;
    return body + 1 + code;
}

bool rewind_load(Rewind *r, const char *text)
{
    int count = 0;
    rewind_free(r);
    const char *at = text != NULL && sscanf(text, HEAD, &count) == 1 ? strchr(text, '\n') : NULL;
    at = at != NULL ? at + 1 : NULL;
    for (int i = 0; i < count && at != NULL; i++) {
        at = get_take(r, at);
    }
    if (at == NULL || r->take_count == 0) {
        rewind_free(r);
        return false;
    }
    return true;
}

bool rewind_relive(Rewind *r, Match *m, const Programs *p, Match *scratch, RewindTurnFn each, void *ctx)
{
    const Programs programs = {&r->bot, p->ally, p->rival};
    const int turns = m->arena.turn;
    static const Intent nothing[ARENA_MAX_UNITS] = {0};
    set_last(p->ally, nothing);
    set_last(p->rival, nothing);
    match_restart(scratch, &m->start, 0);
    memcpy(scratch->inputs, m->inputs, sizeof scratch->inputs); /* the cards that were taken */
    bool same = true;
    while (same && scratch->arena.turn < turns) {
        same = scratch->arena.outcome == OUTCOME_RUNNING && run_take_of(r, scratch->arena.turn);
        if (same) {
            keep_state(r, scratch, &programs);
            match_play_turn(scratch, &programs);
            if (each != NULL) {
                each(ctx, scratch);
            }
        }
    }
    for (int c = 0; c < COLONIES; c++) {
        run_pick(&scratch->arena, (Side)c, m->inputs[turns].pick[c]);
    }
    if (!same || arena_hash(&scratch->arena) != arena_hash(&m->arena)) {
        rewind_free(r);
        return false;
    }
    m->log = scratch->log;
    m->before = scratch->before;
    memcpy(m->reports, scratch->reports, sizeof m->reports);
    memcpy(m->minds, scratch->minds, sizeof m->minds);
    return true;
}
