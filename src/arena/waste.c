#include "arena/waste.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void remember_rats(Waste *w, const Arena *a)
{
    memset(w->steps, 0, sizeof w->steps);
    memset(w->recent, 0, sizeof w->recent);
    for (int i = 0; i < a->unit_count; i++) {
        w->steps[i].unit = a->units[i].id;
    }
}

void waste_start(Waste *w, const Arena *a)
{
    memset(w, 0, sizeof *w);
    remember_rats(w, a);
}

/* --- noting a turn ------------------------------------------------------------------ */

static bool same_site(const WasteSite *a, const WasteSite *b)
{
    return a->cause == b->cause && a->order == b->order && strcmp(a->path, b->path) == 0 && strcmp(a->fn, b->fn) == 0 &&
           strcmp(a->code, b->code) == 0;
}

/* With no room for another, a place with the same cause will do; -1 if
 * there is none. */
static int site_of(Waste *w, const WasteSite *s)
{
    int alike = -1;
    for (int i = 0; i < w->site_count; i++) {
        if (same_site(&w->sites[i], s)) {
            w->sites[i] = *s; /* the newest line number and variables */
            return i;
        }
        alike = w->sites[i].cause == s->cause ? i : alike;
    }
    if (w->site_count == WASTE_SITES) {
        return alike;
    }
    w->sites[w->site_count] = *s;
    return w->site_count++;
}

static void note(Waste *w, int unit, const WasteSite *s)
{
    WasteTurn *t = &w->at[w->last];
    const int i = w->note_count < WASTE_NOTES ? site_of(w, s) : -1;
    if (i < 0) {
        return;
    }
    w->notes[w->note_count++] = (WasteNote){(uint16_t)w->last, (uint16_t)unit, (uint8_t)i};
    t->lost = (uint8_t)(t->lost + waste_counts(s->cause));
    t->spare = (uint8_t)(t->spare + !waste_counts(s->cause));
}

/* Where in the player's code, if it was there. */
static void place(WasteSite *s, const BotProgram *bot, int file, int line)
{
    const char *path = "";
    if (bot == NULL || line <= 0 || file < 0 || bot_source_at(bot, file, &path) == NULL) {
        return;
    }
    snprintf(s->path, sizeof s->path, "%s", path);
    snprintf(s->fn, sizeof s->fn, "%.31s", bot_function_at(bot, file, line));
    bot_line_at(bot, file, line, s->code, sizeof s->code);
    s->line = line;
}

static void note_unit(Waste *w, const Match *m, const BotProgram *bot, int unit, int cause)
{
    const BotReport *r = &m->reports[unit];
    WasteSite s = {.cause = cause};
    if (r->ran && !r->ally && (cause == SPARE_FAULT || cause == SPARE_STEPS)) {
        int file = -1;
        bot_source(bot, r->error.file, &file);
        place(&s, bot, file, r->error.line);
    } else if (r->ran && !r->ally && r->intent.kind != ACT_NONE) {
        place(&s, bot, r->acted_in, r->intent.line);
        snprintf(s.seen, sizeof s.seen, "%.59s", r->seen);
    }
    note(w, m->arena.units[unit].id, &s);
}

static int index_of(const Arena *a, int id)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].id == id) {
            return i;
        }
    }
    return -1;
}

/* Why the cell ahead was not free. */
static int in_the_way(const Match *m, int id)
{
    const int o = index_of(&m->arena, id);
    if (o < 0 || m->arena.units[o].side != SIDE_COLONY) {
        return LOST_FOE;
    }
    const ActionKind doing = m->inputs[m->arena.turn - 1].intents[o].kind;
    return doing == ACT_MOVE ? LOST_QUEUE : doing == ACT_NONE || doing == ACT_STAY ? LOST_RESTING : LOST_WORKING;
}

/* What an event tells of a rat's turn; REFUSE_NONE if nothing was lost. */
static int cause_of(const Match *m, const ArenaEvent *ev)
{
    switch (ev->kind) {
    case EV_INVALID: return ev->value;
    case EV_BLOCKED: return in_the_way(m, ev->other);
    case EV_COLLISION: return LOST_RACE;
    case EV_SWAP: return LOST_SWAP;
    case EV_CONTESTED: return SPARE_EMPTY;
    case EV_SCRIPT_ERROR: return SPARE_FAULT;
    default: return REFUSE_NONE;
    }
}

static void note_order(Waste *w, const BotProgram *bot, const ArenaEvent *ev)
{
    WasteSite s = {.cause = ev->value, .order = true};
    place(&s, bot, bot != NULL ? bot->ordered_in : -1, ev->line);
    note(w, 0, &s);
}

/* Back where it was two turns ago, with nothing to show for it. */
static bool stepped_back(WasteStep *was, const Match *m, int i)
{
    const Unit *u = &m->arena.units[i];
    const bool walked = u->x != m->from_x[i] || u->y != m->from_y[i];
    const bool back = was->unit == u->id && was->walked && walked && was->x == u->x && was->y == u->y && was->cargo == u->cargo;
    *was = (WasteStep){u->id, m->from_x[i], m->from_y[i], u->cargo, walked && !back}; /* three in a row are one mistake, not two */
    return back;
}

static void count_version(Waste *w, const BotProgram *bot)
{
    const int before = w->at[w->last - 1].version;
    const bool same = bot == NULL || (bot->revision == w->revision && before > 0);
    w->at[w->last].version = (uint8_t)(same || before == UINT8_MAX ? before : before + 1);
    w->revision = bot != NULL ? bot->revision : w->revision;
}

static const RatTurn *ago(const RatWindow *window, int age)
{
    return &window->turns[(window->last - age) % RECENT_TURNS];
}

RatFacts waste_facts(const RatWindow *window)
{
    RatFacts facts = {.count = window->count};
    for (int i = 0; i < window->count; i++) {
        const RatTurn *t = ago(window, i);
        facts.still += i == facts.still && t->still;
        facts.idle += i == facts.idle && t->cause == SPARE_IDLE;
        facts.refused += i == facts.refused && t->cause != REFUSE_NONE && waste_counts(t->cause);
        facts.rests += t->resting;
        facts.limits += t->cause == SPARE_STEPS;
        facts.same_cargo += i == facts.same_cargo && t->cargo == ago(window, 0)->cargo;
    }
    /* Two full repetitions, and at least one distinct position. A patrol
     * is a pattern too, so this never adds a lost turn. */
    for (int p = 2; p * 2 <= window->count; p++) {
        bool repeats = true, moved = false;
        for (int i = p; i < window->count; i++) {
            const RatTurn *a = ago(window, i), *b = ago(window, i - p);
            if (a->x != b->x || a->y != b->y) {
                repeats = false;
                break;
            }
            moved |= a->x != ago(window, 0)->x || a->y != ago(window, 0)->y;
        }
        if (repeats && moved) {
            facts.period = p;
            break;
        }
    }
    return facts;
}

static void observe_turn(RatWindow *window, const Match *m, int i, int cause)
{
    const Unit *u = &m->arena.units[i];
    const BotReport *r = &m->reports[i];
    const int turn = m->arena.turn;
    if (window->unit != u->id || window->last + 1 != turn) {
        *window = (RatWindow){.unit = u->id};
    }
    window->last = turn;
    if (window->count < RECENT_TURNS) window->count++;
    window->turns[turn % RECENT_TURNS] = (RatTurn){
        u->x, u->y, u->cargo, cause, u->x == m->from_x[i] && u->y == m->from_y[i], r->intent.kind == ACT_STAY
    };
}

/* The turns the rules took: refused orders, blocked steps, faults. */
static void note_events(Waste *w, const Match *m, const BotProgram *bot, int causes[ARENA_MAX_UNITS])
{
    for (int i = 0; i < m->log.count; i++) {
        const ArenaEvent *ev = &m->log.events[i];
        const int cause = cause_of(m, ev);
        if (ev->side != SIDE_COLONY) {
            continue;
        }
        if (ev->kind == EV_ORDER_REFUSED) {
            note_order(w, bot, ev);
        } else if (cause != REFUSE_NONE) {
            const int unit = index_of(&m->arena, ev->unit);
            if (unit < 0) { /* it died, and another was born in its place */
                note(w, ev->unit, &(WasteSite){.cause = cause});
                continue;
            }
            const BotReport *r = &m->reports[unit];
            const bool exhausted = cause == SPARE_FAULT && bot != NULL && r->unit_id == ev->unit &&
                                   !r->ally && r->failed && r->error.kind == VM_ERR_STEPS;
            causes[unit] = exhausted ? SPARE_STEPS : cause;
            note_unit(w, m, bot, unit, causes[unit]);
        }
    }
}

/* The turns a rat of the colony spent for nothing, though nobody refused it. */
static void note_rat(Waste *w, const Match *m, const BotProgram *bot, int i, int cause)
{
    const int id = m->arena.units[i].id;
    const BotReport *r = &m->reports[i];
    const bool born = w->steps[i].unit != id; /* it had no turn yet */
    const bool waited = bot != NULL && !r->ran; /* no program asked anything of it */
    const bool back = stepped_back(&w->steps[i], m, i);
    const bool idle = !born && !waited && m->inputs[m->arena.turn - 1].intents[i].kind == ACT_NONE;
    if (cause == REFUSE_NONE && (back || idle)) {
        cause = back ? SPARE_BACK : SPARE_IDLE;
        note_unit(w, m, bot, i, cause);
    }
    if (bot && !born && r->ran && !r->ally && r->unit_id == id) {
        observe_turn(&w->recent[i], m, i, cause);
    }
}

void waste_note(Waste *w, const Match *m, const BotProgram *bot)
{
    const Arena *a = &m->arena;
    int causes[ARENA_MAX_UNITS] = {0};
    if (a->turn <= w->last || a->turn > MATCH_MAX_TURNS) {
        return;
    }
    w->last = a->turn;
    w->at[w->last] = (WasteTurn){0, 0, 0, 0};
    count_version(w, bot);
    note_events(w, m, bot, causes);
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == SIDE_COLONY && a->units[i].alive) {
            w->at[w->last].rats++;
            note_rat(w, m, bot, i, causes[i]);
        }
    }
}

void waste_cut(Waste *w, const Arena *a)
{
    const int turn = a->turn;
    while (w->note_count > 0 && w->notes[w->note_count - 1].turn > turn) {
        w->note_count--;
    }
    w->last = turn < w->last ? turn : w->last;
    w->revision = 0;
    w->memory = (MemoryHistory){0};
    remember_rats(w, a);
}

/* --- adding up ------------------------------------------------------------------------ */

static const Waste *sorting;

static int by_weight(const void *a, const void *b)
{
    const WasteRow *x = a;
    const WasteRow *y = b;
    const int real = waste_counts(sorting->sites[y->site].cause) - waste_counts(sorting->sites[x->site].cause);
    return real != 0 ? real : x->count != y->count ? y->count - x->count : x->site - y->site;
}

int waste_rows(const Waste *w, int from, int to, WasteRow out[WASTE_SITES])
{
    enum { IDS = 4096 }; /* more rats than any match sees */
    static uint8_t met[WASTE_SITES][IDS / 8];
    static WasteRow all[WASTE_SITES];
    memset(all, 0, sizeof all);
    memset(met, 0, sizeof met);
    for (int i = 0; i < w->note_count; i++) {
        const WasteNote *n = &w->notes[i];
        if (n->turn < from || n->turn > to) {
            continue;
        }
        WasteRow *r = &all[n->site];
        uint8_t *seen = &met[n->site][n->unit % IDS / 8];
        const uint8_t bit = (uint8_t)(1u << (n->unit % 8));
        r->count++;
        r->turn = n->turn;
        r->unit = n->unit;
        r->rats += n->unit > 0 && (*seen & bit) == 0;
        *seen = (uint8_t)(*seen | bit);
    }
    int rows = 0;
    for (int i = 0; i < w->site_count; i++) {
        if (all[i].count > 0) {
            out[rows] = all[i];
            out[rows++].site = i;
        }
    }
    sorting = w;
    qsort(out, (size_t)rows, sizeof out[0], by_weight);
    return rows;
}

WasteSum waste_sum(const Waste *w, int from, int to)
{
    WasteSum s = {0, 0, 0};
    for (int t = from < 1 ? 1 : from; t <= to && t <= w->last; t++) {
        s.rats += w->at[t].rats;
        s.lost += w->at[t].lost;
        s.spare += w->at[t].spare;
    }
    return s;
}

int waste_of_rat(const Waste *w, int unit)
{
    int lost = 0;
    for (int i = 0; i < w->note_count; i++) {
        lost += w->notes[i].unit == unit && waste_counts(w->sites[w->notes[i].site].cause);
    }
    return lost;
}

int waste_percent(WasteSum s)
{
    const int share = s.rats > 0 ? 100 * s.lost / s.rats : 0;
    return share < 100 ? share : 100;
}

int waste_versions(const Waste *w, WasteVersion *out, int max)
{
    int n = 0;
    for (int t = w->last; t >= 1; t--) {
        if (n > 0 && out[n - 1].version == w->at[t].version) {
            out[n - 1].from = t;
        } else if (n == max) {
            break;
        } else {
            out[n++] = (WasteVersion){w->at[t].version, t, t};
        }
    }
    return n;
}

int waste_line_in(const WasteSite *s, const char *text)
{
    int best = 0;
    int line = 1;
    while (text != NULL && s->code[0] != 0) {
        const char *code = text + strspn(text, " \t");
        char cut[sizeof s->code];
        snprintf(cut, sizeof cut, "%.*s", (int)strcspn(code, "\r\n"), code);
        if (strcmp(cut, s->code) == 0 && (best == 0 || abs(line - s->line) < abs(best - s->line))) {
            best = line;
        }
        text = strchr(text, '\n');
        text = text != NULL ? text + 1 : NULL;
        line++;
    }
    return best;
}

/* --- as text ---------------------------------------------------------------------------- */

#define HEAD "waste 1 %d %d %d %llx\n"

typedef struct {
    char *out;
    size_t size, used;
} Text;

static void put(Text *t, const char *s)
{
    const size_t n = strlen(s);
    if (t->used + n < t->size) {
        memcpy(t->out + t->used, s, n + 1);
    }
    t->used += n;
}

size_t waste_save(const Waste *w, char *out, size_t size)
{
    Text t = {out, size, 0};
    char line[320];
    snprintf(line, sizeof line, HEAD, w->site_count, w->note_count, w->last, (unsigned long long)w->revision);
    put(&t, line);
    for (int i = 0; i < w->site_count; i++) {
        const WasteSite *s = &w->sites[i];
        snprintf(line, sizeof line, "%d %d %d\n%s\n%s\n%s\n%s\n", s->cause, s->order, s->line, s->path, s->fn, s->code, s->seen);
        put(&t, line);
    }
    for (int i = 0; i < w->note_count; i++) {
        const WasteNote *n = &w->notes[i];
        snprintf(line, sizeof line, "%d %d %d ", n->turn, n->unit, n->site);
        put(&t, line);
    }
    for (int i = 1; i <= w->last; i++) {
        snprintf(line, sizeof line, "%d ", w->at[i].version);
        put(&t, line);
    }
    put(&t, "\n");
    return t.used;
}

/* A line into out; where the next begins, or NULL if there is none. */
static const char *get_line(const char *s, char *out, size_t size)
{
    const size_t n = s != NULL ? strcspn(s, "\n") : 0;
    if (s == NULL || s[n] == 0 || n >= size) {
        return NULL;
    }
    memcpy(out, s, n);
    out[n] = 0;
    return s + n + 1;
}

static const char *get_number(const char *s, int most, int *out)
{
    char *end = NULL;
    const long v = s != NULL ? strtol(s, &end, 10) : -1;
    *out = (int)v;
    return s != NULL && end != s && v >= 0 && v <= most ? end : NULL;
}

static const char *get_site(const char *at, WasteSite *s)
{
    int order = 0;
    at = get_number(at, WASTE_CAUSES - 1, &s->cause);
    at = get_number(at, 1, &order);
    at = get_number(at, 1000000, &s->line);
    s->order = order != 0;
    at = at != NULL && *at == '\n' ? at + 1 : NULL;
    at = get_line(at, s->path, sizeof s->path);
    at = get_line(at, s->fn, sizeof s->fn);
    at = get_line(at, s->code, sizeof s->code);
    return get_line(at, s->seen, sizeof s->seen);
}

static const char *get_note(const char *at, int last, int sites, WasteNote *n)
{
    int turn = 0;
    int unit = 0;
    int site = 0;
    at = get_number(at, last, &turn);
    at = get_number(at, UINT16_MAX, &unit);
    at = get_number(at, sites - 1, &site);
    *n = (WasteNote){(uint16_t)turn, (uint16_t)unit, (uint8_t)site};
    return at;
}

bool waste_load(Waste *w, const char *text)
{
    static Waste read;
    int sites = 0;
    int notes = 0;
    int last = 0;
    unsigned long long revision = 0;
    const char *at = text != NULL ? strchr(text, '\n') : NULL;
    if (at == NULL || sscanf(text, HEAD, &sites, &notes, &last, &revision) != 4 || last != w->last || sites < 0 || sites > WASTE_SITES ||
        notes < 0 || notes > WASTE_NOTES) {
        return false;
    }
    read = *w;
    at++;
    read.site_count = sites;
    read.note_count = notes;
    read.revision = revision;
    for (int i = 0; i < sites && at != NULL; i++) {
        at = get_site(at, &read.sites[i]);
    }
    for (int i = 0; i < notes && at != NULL; i++) {
        at = get_note(at, last, sites, &read.notes[i]);
    }
    for (int i = 1; i <= last && at != NULL; i++) {
        int version = 0;
        at = get_number(at, UINT8_MAX, &version);
        read.at[i].version = (uint8_t)version;
    }
    if (at == NULL) {
        return false;
    }
    *w = read;
    return true;
}
