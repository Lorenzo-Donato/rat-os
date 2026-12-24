/* A task in words: its name, its risk and its rule. */
#include <stdio.h>

#include "arena/rules.h"
#include "core/i18n.h"

/* --- in words ------------------------------------------------------------------------ */

const char *task_name(TaskKind k)
{
    static const StrId names[TASK_KINDS] = {S_TK_NONE, S_TK_SEQUENCE, S_TK_SIEVE, S_TK_VAULT, S_TK_CLOCK, S_TK_SUPPLY, S_TK_RAIN, S_TK_PAIR, S_TK_WATCH, S_TK_MODULE};
    return tr(names[k > TASK_NONE && k < TASK_KINDS ? k : TASK_NONE]);
}

const char *task_risk(TaskKind k)
{
    static const StrId risks[TASK_KINDS] = {S_TK_NONE, S_TK_RISK, S_TK_RISK, S_TK_RISK_VAULT, S_TK_RISK, S_TK_RISK_SUPPLY, S_TK_RISK_RAIN, S_TK_RISK, S_TK_RISK_WATCH, S_TK_RISK_MODULE};
    return tr(risks[k > TASK_NONE && k < TASK_KINDS ? k : TASK_NONE]);
}

const char *task_words(TaskKind k)
{
    switch (k) {
    case TASK_RAIN: return tr(S_TK_WORDS_RAIN);
    case TASK_VAULT: return tr(S_TK_WORDS_VAULT);
    case TASK_WATCH: return tr(S_TK_WORDS_WATCH);
    case TASK_MODULE: return tr(S_TK_WORDS_MODULE);
    default: return tr(S_TK_WORDS);
    }
}

static void marks_rule(const Task *t, char *out, size_t size)
{
    static const StrId wants[WANT_COUNT] = {S_TK_ALL, S_TK_EVEN, S_TK_ODD, S_TK_THREES, S_TK_BIG, S_TK_LEANING};
    static const StrId firsts[FIRST_COUNT] = {S_TK_ANY, S_TK_SMALL, S_TK_LARGE, S_TK_LAST_DIGIT, S_TK_DIGIT_SUM};
    int n = snprintf(out, size, tr(S_TK_PRESS), tr(wants[t->want]), tr(firsts[t->first]));
    if (t->every > 0 && n > 0 && (size_t)n < size) {
        snprintf(out + n, size - (size_t)n, tr(t->rest > 0 ? S_TK_WHEN_REST : S_TK_WHEN), t->every, t->rest);
    }
}

/* "3 * x", or just "x". */
enum { TERM_BYTES = 16 };
static void times(int n, char of, char out[TERM_BYTES])
{
    if (n == 1) {
        snprintf(out, TERM_BYTES, "%c", of);
    } else {
        snprintf(out, TERM_BYTES, "%d * %c", n, of);
    }
}

void task_rule(const Arena *a, char *out, size_t size)
{
    const Task *t = &a->task;
    char across[TERM_BYTES];
    char down[TERM_BYTES];
    switch (t->kind) {
    case TASK_VAULT: snprintf(out, size, tr(S_TK_VAULT_RULE), t->marks); break;
    case TASK_SUPPLY: snprintf(out, size, tr(S_TK_SUPPLY_RULE), material_name((Matter)t->goods)); break;
    case TASK_PAIR: snprintf(out, size, tr(S_TK_PAIR_RULE), t->goods); break;
    case TASK_WATCH: snprintf(out, size, tr(S_TK_WATCH_RULE), t->marks, t->goods); break;
    case TASK_MODULE: snprintf(out, size, tr(S_TK_MODULE_RULE), t->goods, t->every, t->rest); break;
    case TASK_RAIN:
        times(t->across, 'x', across);
        times(t->down, 'y', down);
        snprintf(out, size, tr(S_TK_RAIN_RULE), t->begins, t->ends, across, down, t->every, t->rest, RAIN_SPARES);
        break;
    default: marks_rule(t, out, size); break;
    }
}
