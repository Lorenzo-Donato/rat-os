/* Runs a program in the situations of an exercise and compares it with
 * the reference. */
#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "arena/bot_api.h"
#include "arena/bot_parts.h"
#include "arena/drills.h"
#include "arena/word_help.h"
#include "core/text.h"

/* One turn as a program played it. */
typedef struct {
    Arena arena;                         /* after it */
    ArenaLog log;
    TurnInput in;
    BotReport reports[ARENA_MAX_UNITS];
    BotReport mind;
} Played;

static BotProgram reference;
static BotProgram player;
static BotProgram probe;

static bool build(BotProgram *p, const char *source)
{
    static bool ready;
    if (!ready) {
        bot_init(&reference);
        bot_init(&player);
        bot_init(&probe);
        ready = true;
    }
    static Worktree wt;
    wt_init(&wt);
    const bool ok = wt_write(&wt, "main.c", source) == WT_OK && bot_build(p, &wt);
    wt_free(&wt);
    return ok;
}

static void play(BotProgram *p, const DrillWorld *w, Played *out)
{
    memset(out, 0, sizeof *out);
    out->arena = w->arena;
    memcpy(p->last, w->asked, sizeof p->last);
    bot_plan(p, &out->arena, w->side, EVERY_PILOT, &w->last, &out->in, out->reports, &out->mind);
    arena_resolve_turn(&out->arena, &out->in, &out->log);
    bot_turn_ended(p, &out->arena, w->side, EVERY_PILOT, out->reports);
}

static const VmDiag *crash_of(const DrillWorld *w, const Played *t)
{
    if (t->mind.failed || t->mind.craft_failed) {
        return &t->mind.error;
    }
    for (int i = 0; i < w->arena.unit_count; i++) {
        if (t->reports[i].failed) {
            return &t->reports[i].error;
        }
    }
    return NULL;
}

/* --- what differs --------------------------------------------------------------- */

static bool idle(const Intent *in)
{
    return in->kind == ACT_NONE || in->kind == ACT_STAY; /* the same turn of rest */
}

static bool same_intent(const Intent *a, const Intent *b)
{
    if (idle(a) || idle(b)) {
        return idle(a) && idle(b);
    }
    return a->kind == b->kind && (a->kind == ACT_PRESS || (a->dir == b->dir && a->what == b->what));
}

static void intent_words(const Intent *in, char *out, size_t size)
{
    if (in->kind == ACT_NONE) {
        snprintf(out, size, "%s", tr(S_DR_NOTHING));
    } else {
        arena_intent_text(in, out, size);
    }
}

/* The name of a number that a program may give to an order. */
static const char *constant(HelpKind kind, int value)
{
    int count;
    const ApiWord *words = api_words(&count);
    for (int i = 0; i < count; i++) {
        if (words[i].usage == NULL && words[i].help_kind == kind && words[i].value == value) {
            return words[i].name;
        }
    }
    return "?";
}

static const char *species_word(int species)
{
    static const char *const names[BUG_COUNT] = {"?", "SPIDER", "TERMITE", "BEETLE", "ANT", "MOTH", "CORRUPTOR"};
    return names[species > BUG_NONE && species < BUG_COUNT ? species : BUG_NONE];
}

typedef enum { ORDERS_RECRUIT, ORDERS_RESEARCH, ORDERS_CAST, ORDERS_CRAFT, ORDERS_ADOPT, ORDERS } OrderSort;

static int order_of(const ColonyOrder *o, OrderSort sort)
{
    return (const int[ORDERS]){o->recruit, o->research, o->cast, o->craft, o->adopt}[sort];
}

static void order_words(OrderSort sort, int value, char *out, size_t size)
{
    if (value == 0) {
        snprintf(out, size, "%s", tr(S_DR_NOTHING));
    } else if (sort == ORDERS_RECRUIT) {
        snprintf(out, size, "recruit(%s)", kind_word((Kind)value));
    } else if (sort == ORDERS_RESEARCH) {
        snprintf(out, size, "research(%s)", constant(HELP_TECH, value - 1));
    } else if (sort == ORDERS_CAST) {
        snprintf(out, size, "cast(%s)", constant(HELP_SPELL, value));
    } else if (sort == ORDERS_ADOPT) {
        snprintf(out, size, "adopt(%s)", constant(HELP_VOCATION, value));
    } else if (value >= RECYCLE_ORDER) {
        snprintf(out, size, "recycle(%s)", item_word((Item)(value - RECYCLE_ORDER)));
    } else if (value >= HYBRID_ORDER) {
        snprintf(out, size, "hybrid(%s)", species_word(value - HYBRID_ORDER));
    } else {
        snprintf(out, size, "craft(%s)", item_word((Item)(value < ITEM_COUNT ? value : ITEM_NONE)));
    }
}

static bool rats_differ(const Drill *d, const DrillWorld *w, const Played *right, const Played *mine, char *out, size_t size)
{
    char got[48];
    char want[48];
    for (int i = 0; i < w->arena.unit_count; i++) {
        const Unit *u = &w->arena.units[i];
        if (u->side != w->side) {
            continue;
        }
        if (!same_intent(&right->in.intents[i], &mine->in.intents[i])) {
            intent_words(&mine->in.intents[i], got, sizeof got);
            intent_words(&right->in.intents[i], want, sizeof want);
            snprintf(out, size, tr(S_DR_WHY_INTENT), u->id, got, want);
            return true;
        }
        if (right->in.takes[i] != mine->in.takes[i]) {
            snprintf(out, size, tr(S_DR_WHY_ITEM), u->id, tr(mine->in.takes[i] ? S_DR_TAKE : S_DR_LEAVE),
                     tr(right->in.takes[i] ? S_DR_TAKE : S_DR_LEAVE));
            return true;
        }
        for (int m = 0; m < d->memory; m++) {
            const int32_t has = mine->arena.units[i].memory[m];
            const int32_t should = right->arena.units[i].memory[m];
            if (has != should) {
                snprintf(out, size, tr(S_DR_WHY_MEMORY), m, u->id, (int)has, (int)should);
                return true;
            }
        }
    }
    return false;
}

static bool colonies_differ(const Drill *d, const DrillWorld *w, const Played *right, const Played *mine, char *out, size_t size)
{
    char got[48];
    char want[48];
    const ColonyOrder *asked = &mine->in.orders[w->side];
    const ColonyOrder *wanted = &right->in.orders[w->side];
    for (int s = 0; s < ORDERS; s++) {
        if (order_of(asked, (OrderSort)s) != order_of(wanted, (OrderSort)s)) {
            order_words((OrderSort)s, order_of(asked, (OrderSort)s), got, sizeof got);
            order_words((OrderSort)s, order_of(wanted, (OrderSort)s), want, sizeof want);
            snprintf(out, size, tr(S_DR_WHY_ORDER), got, want);
            return true;
        }
    }
    if (wanted->sorted && !asked->sorted) {
        snprintf(out, size, "%s", tr(S_DR_WHY_SORTED));
        return true;
    }
    const Colony *has = &mine->arena.colony[w->side];
    const Colony *should = &right->arena.colony[w->side];
    for (int i = 0; i < d->board; i++) {
        if (has->shared[i] != should->shared[i]) {
            snprintf(out, size, tr(S_DR_WHY_BOARD), i, (int)has->shared[i], (int)should->shared[i]);
            return true;
        }
    }
    if (has->held != should->held || memcmp(has->grabbed, should->grabbed, sizeof has->grabbed) != 0) {
        snprintf(out, size, tr(S_DR_WHY_ARCHIVE), has->held, should->held);
        return true;
    }
    return false;
}

/* --- the words it had to use -------------------------------------------------------- */

typedef struct {
    uint8_t called[BOT_HOST_CAPACITY];
    uint32_t heard;
    bool sorted;
} Uses;

static void note_uses(const DrillWorld *w, const Played *t, Uses *uses)
{
    uses->heard |= t->mind.heard;
    uses->sorted = uses->sorted || t->mind.craft_steps > 0;
    for (int i = 0; i < w->arena.unit_count; i++) {
        uses->heard |= t->reports[i].heard;
    }
}

static bool used(const Uses *uses, const char *word)
{
    for (int i = 0; i < bot_host.func_count; i++) {
        if (strcmp(bot_host.funcs[i].name, word) == 0) {
            return uses->called[i] != 0;
        }
    }
    for (int cb = 0; cb < CB_COUNT; cb++) {
        if (strcmp(bot_callback_name((Callback)cb), word) == 0) {
            return cb == CB_CRAFT ? uses->sorted : (uses->heard >> cb & 1u) != 0;
        }
    }
    return false;
}

/* --- the judge ---------------------------------------------------------------------- */

/* One situation. True if it went as the reference's. */
static bool judge_case(const Drill *d, int number, Uses *uses, DrillResult *out)
{
    static DrillWorld w;
    static Played right;
    static Played mine;
    drill_world(d, number, &w);
    play(&reference, &w, &right);
    vm_record_host(uses->called);
    play(&player, &w, &mine);
    vm_record_host(NULL);
    note_uses(&w, &mine, uses);
    const VmDiag *crash = crash_of(&w, &mine);
    if (crash != NULL) {
        out->verdict = DRILL_CRASHED;
        out->diag = *crash;
        return false;
    }
    if (rats_differ(d, &w, &right, &mine, out->why, sizeof out->why) ||
        colonies_differ(d, &w, &right, &mine, out->why, sizeof out->why)) {
        out->verdict = DRILL_WRONG;
        return false;
    }
    return true;
}

void drill_check(const Drill *d, const char *source, DrillResult *out)
{
    static char answer[DRILL_CODE_BYTES];
    static Uses uses;
    memset(out, 0, sizeof *out);
    memset(&uses, 0, sizeof uses);
    if (!build(&player, source)) {
        out->verdict = DRILL_BROKEN;
        out->diag = player.result.diag;
        return;
    }
    drill_answer(d, answer, sizeof answer);
    build(&reference, answer);
    for (out->at = 0; out->at < DRILL_CASES; out->at++) {
        if (!judge_case(d, out->at, &uses, out)) {
            return;
        }
    }
    out->at = 0;
    char word[32];
    for (int i = 0; drill_word(d, i, word, sizeof word); i++) {
        if (!used(&uses, word)) {
            out->verdict = DRILL_UNUSED;
            snprintf(out->why, sizeof out->why, tr(S_DR_UNUSED), word);
            return;
        }
    }
    out->verdict = DRILL_PASSED;
}

/* --- for the screen ------------------------------------------------------------------- */

bool drill_builds(const char *source, VmDiag *mistake)
{
    const bool ok = build(&player, source);
    *mistake = player.result.diag;
    return ok;
}

static void gather_output(const DrillWorld *w, const Played *t, char *out, size_t size)
{
    out[0] = 0;
    text_append(out, size, t->mind.output);
    for (int i = 0; i < w->arena.unit_count; i++) {
        text_append(out, size, t->reports[i].output);
    }
}

bool drill_play(const DrillWorld *w, const char *source, Arena *after, ArenaLog *log, char *printed, size_t size)
{
    static Played t;
    if (!build(&player, source)) {
        return false;
    }
    play(&player, w, &t);
    *after = t.arena;
    *log = t.log;
    gather_output(w, &t, printed, size);
    return true;
}

static void add_question(char *code, size_t size, const char *expression)
{
    char line[256];
    snprintf(line, sizeof line, "    printf(\"%s = %%d\\n\", %s);\n", expression, expression);
    text_append(code, size, line);
}

/* Asked by the first rat of the colony. */
void drill_facts(const Drill *d, const DrillWorld *w, char *out, size_t size)
{
    static char code[DRILL_CODE_BYTES];
    static Played t;
    char word[96];
    snprintf(code, sizeof code, "void on_turn_started(void)\n{\n");
    for (int i = 0; drill_word(d, i, word, sizeof word); i++) {
        for (int f = 0; f < bot_host.func_count; f++) {
            const VmHostFunc *fn = &bot_host.funcs[f];
            if (strcmp(fn->name, word) == 0 && fn->argc == 0 && !fn->returns_void) {
                text_append(word, sizeof word, "()");
                add_question(code, sizeof code, word);
                break;
            }
        }
    }
    for (const char *p = d->facts; p != NULL && *p != 0;) {
        const size_t n = strcspn(p, "|");
        snprintf(word, sizeof word, "%.*s", (int)n, p);
        add_question(code, sizeof code, word);
        p += n + (p[n] != 0);
    }
    text_append(code, sizeof code, "}\n");
    out[0] = 0;
    if (!build(&probe, code)) {
        snprintf(out, size, "%s", probe.result.diag.msg);
        return;
    }
    play(&probe, w, &t);
    for (int i = 0; i < w->arena.unit_count; i++) {
        if (w->arena.units[i].side == w->side) {
            snprintf(out, size, "%s", t.reports[i].output);
            return;
        }
    }
}
