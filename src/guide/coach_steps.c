/* The tasks of a program that is checked on many inputs: RatStudio, the
 * Catalog and Rat Memories. Each one is told with the player's own text
 * and with the case that failed. */
#include <stdio.h>
#include <string.h>

#include "core/i18n.h"
#include "core/teaching.h"
#include "guide/coach_parts.h"

/* --- one case, in words ------------------------------------------------------------- */

/* Many lines on one: "3 | 2 | 1", cut if long. */
static void one_line(const char *text, char *out, size_t size)
{
    size_t used = 0;
    size_t length = strlen(text);
    while (length > 0 && text[length - 1] == '\n') {
        length--;
    }
    for (size_t i = 0; i < length && used + 8 < size; i++) {
        used += (size_t)snprintf(out + used, size - used, text[i] == '\n' ? " | " : "%c", text[i]);
    }
    while (used > 0 && used + 8 >= size && ((unsigned char)out[used - 1] & 0xC0) == 0x80) {
        used--; /* never half a letter */
    }
    snprintf(out + used, size - used, "%s", used + 8 >= size ? "..." : "");
}

static int count_lines(const char *text)
{
    int lines = 0;
    for (const char *p = text; *p != 0; p++) {
        lines += *p == '\n' || p[1] == 0;
    }
    return lines;
}

/* "with 3, 5, 1, the output is "Soma: 9"." A case without inputs has its
 * answer in the brief, and to give it here would be to solve it. */
static void tell_case(const Mission *m, int i, char *out, size_t size)
{
    MissionInput in;
    char expected[VM_OUTPUT_BYTES], short_text[100], input[160];
    out[0] = 0;
    if (m->make == NULL) {
        return;
    }
    mission_example(m, i, &in, expected, sizeof expected);
    mission_input_text(m, &in, input, sizeof input);
    one_line(expected, short_text, sizeof short_text);
    if (m->drawing) {
        const int lines = count_lines(expected);
        input[0] != 0 ? snprintf(out, size, tr(S_NW_DRAWING_IN), input, lines) : snprintf(out, size, tr(S_NW_DRAWING), lines);
    } else if (input[0] == 0) {
        snprintf(out, size, tr(S_NW_CASE), short_text);
    } else if (short_text[0] == 0) {
        snprintf(out, size, tr(S_NW_EMPTY_OUT), input);
    } else {
        snprintf(out, size, tr(S_NW_CASE_IN), input, short_text);
    }
}

/* What went wrong in the run a report is about. */
static void tell_failure(const Mission *m, const MissionReport *r, char *out, size_t size)
{
    char input[160], want[80], got[80];
    out[0] = 0;
    if (r->status == MISSION_WRONG_OUTPUT || r->status == MISSION_FORMAT) {
        mission_input_text(m, &r->input, input, sizeof input);
        one_line(r->diff.want, want, sizeof want);
        one_line(r->diff.got, got, sizeof got);
        snprintf(out, size, tr(S_NW_GOT), r->cases, r->planned, input[0] != 0 ? tr(S_NW_WITH) : "", input, r->diff.line,
                 r->diff.want_ended ? tr(S_NW_NOTHING) : want, r->diff.got_ended ? tr(S_NW_NOTHING) : got);
    } else if (r->status == MISSION_VM_ERROR) {
        snprintf(out, size, tr(S_NW_STOPPED), r->vm.diag.line, r->vm.diag.msg);
    } else if (r->status == MISSION_LEAKED) {
        snprintf(out, size, tr(S_NW_STOPPED), r->vm.leak.line, r->vm.leak.msg);
    }
}

/* How a check on the output stands: this text's run, or that of the text
 * before it, and then it says so. */
static void tell_run(const ProgramCase *c, bool passed_before, CoachTask *t)
{
    const MissionReport *r = c->report != NULL ? c->report : c->before;
    if (t == NULL || t->done) {
        return;
    }
    if (c->report != NULL) {
        tell_failure(c->mission, r, t->seen, sizeof t->seen);
        coach_where(t, NULL, r->status == MISSION_VM_ERROR && r->vm.diag.kind != VM_ERR_COMPILE ? r->vm.diag.line : 0,
                    c->live != NULL ? c->live->text : NULL);
    } else {
        snprintf(t->seen, sizeof t->seen, "%s", tr(passed_before ? S_NW_PASSED_BEFORE : r != NULL ? S_NW_UNTESTED : S_NW_NOT_RUN));
    }
}

/* --- the tasks ----------------------------------------------------------------------- */

static bool passed(const ProgramCase *c)
{
    return c->report != NULL && c->report->status == MISSION_PASSED;
}

/* A program that came with a fault, or too dear, has something to find
 * and not a blank to fill. */
static void writing_task(const ProgramCase *c, TaskList *l)
{
    const int at = l->count;
    coach_todo(l, c->live, NULL, passed(c));
    if (l->count == at) {
        return;
    }
    CoachTask *t = &l->items[at];
    const bool repair = c->exercise != NULL && c->exercise->mode == MEM_REPAIR;
    if (repair || (c->exercise != NULL && c->exercise->mode == MEM_OPTIMIZE)) {
        snprintf(t->text, sizeof t->text, "%s", tr(repair ? S_NW_REPAIR : S_NW_CHEAPER));
        snprintf(t->why, sizeof t->why, "%s", tr(repair ? S_NW_REPAIR_WHY : S_NW_COST_WHY));
        t->where[0] = 0;
    }
    char example[sizeof t->check];
    tell_case(c->mission, 0, example, sizeof example);
    if (example[0] != 0 && !repair) {
        snprintf(t->check, sizeof t->check, "%s", example);
    }
    if (c->report != NULL && !t->done) {
        tell_failure(c->mission, c->report, t->seen, sizeof t->seen);
    }
}

static void reading_task(const ProgramCase *c, TaskList *l)
{
    const Mission *m = c->mission;
    if (m->make == NULL || m->function != NULL || c->live == NULL || c->live->facts == NULL || m->need == NEED_FREESTANDING) {
        return;
    }
    const bool reads = c->live->facts->ler_calls > 0;
    CoachTask *t = coach_task(l, DUTY_ADVISED, reads || passed(c), "%s", tr(S_NW_READ));
    if (t != NULL && !reads) {
        snprintf(t->seen, sizeof t->seen, "%s", tr(S_NW_READ_SEEN));
        tell_case(m, 0, t->check, sizeof t->check);
    }
}

/* How many cases a run got right; none, if it never began. */
static int right_in(const MissionReport *r)
{
    return r != NULL && r->planned > 0 ? r->correct_outputs : 0;
}

/* Case number i, from 1, that everybody gets, with its input and output. */
static void case_task(const ProgramCase *c, TaskList *l, int number, StrId text, StrId why)
{
    CoachTask *t = coach_task(l, DUTY_REQUIRED, right_in(c->report) >= number, "%s", tr(text));
    if (t != NULL) {
        coach_reason(t, why, S_NW_ALL_CHECK);
        tell_case(c->mission, number - 1, t->check, sizeof t->check);
        tell_run(c, right_in(c->before) >= number, t);
    }
}

static void build_task(const ProgramCase *c, TaskList *l)
{
    const LiveCode *live = c->live;
    if (live != NULL && live->mistake != NULL) {
        return; /* the mistake is a task by itself */
    }
    const bool looked = c->report == NULL && live != NULL && live->checked;
    const bool built = c->report != NULL && c->report->planned > 0;
    CoachTask *t = coach_task(l, DUTY_REQUIRED, looked || built, "%s", tr(S_MN_T_BUILD));
    coach_reason(t, S_NW_FIX_WHY, S_NW_RUN_CHECK);
    tell_run(c, false, t);
}

/* The judge stops at the first failure. An untried case stays unchecked. */
static void output_tasks(const ProgramCase *c, TaskList *l)
{
    const Mission *m = c->mission;
    build_task(c, l);
    if (m->make != NULL) {
        case_task(c, l, 1, S_MN_T_FIRST, S_NW_FIRST_WHY);
    }
    if (m->empty_case > 0) {
        case_task(c, l, m->empty_case, S_MN_T_EMPTY, S_NW_EMPTY_WHY);
    }
    const int right = right_in(c->report), before = right_in(c->before);
    CoachTask *all = coach_task(l, DUTY_REQUIRED, right > 0 && right == c->report->planned, "%s", tr(S_MN_T_OUTPUT));
    coach_reason(all, m->make != NULL ? S_NW_ALL_WHY : S_NW_WRITE_WHY, S_NW_ALL_CHECK);
    tell_run(c, before > 0 && before == c->before->planned, all);
}

static StrId need_text(MissionNeed need)
{
    static const StrId names[] = {
        [NEED_SHOWN_VARIABLE] = S_NW_ND_VARIABLE, [NEED_HEADER] = S_NW_ND_HEADER,     [NEED_HEAP] = S_NW_ND_HEAP,
        [NEED_GROWTH] = S_NW_ND_GROWTH,           [NEED_THREAD] = S_NW_ND_THREAD,     [NEED_THREADS] = S_NW_ND_THREADS,
        [NEED_BITS] = S_NW_ND_BITS,               [NEED_CALLBACK] = S_NW_ND_CALLBACK, [NEED_NO_PUN] = S_NW_ND_NO_PUN,
        [NEED_FREESTANDING] = S_NW_ND_FREESTANDING,
    };
    return names[need];
}

/* The technique: the text tells it before any run does. */
static void need_task(const ProgramCase *c, TaskList *l)
{
    const Mission *m = c->mission;
    if (m->need == NEED_NOTHING) {
        return;
    }
    const VmFacts *facts = c->live != NULL ? c->live->facts : NULL;
    const bool there = facts != NULL && mission_shows_need(m, facts);
    CoachTask *t = coach_task(l, DUTY_REQUIRED, c->report != NULL ? c->report->demonstrated : there, tr(S_MN_T_CONCEPT),
                              tr(concept_name(m->concept)));
    coach_reason(t, need_text(m->need), S_NW_ALL_CHECK);
    if (t != NULL && facts != NULL) {
        snprintf(t->seen, sizeof t->seen, "%s", tr(there ? S_NW_ND_THERE : S_NW_ND_MISSING));
    }
}

static StrId question_of(MemoryAsk ask)
{
    static const StrId questions[] = {[ASK_OUTPUT] = S_MR_ASK_OUTPUT, [ASK_LINE] = S_MR_ASK_LINE,
                                      [ASK_PEAK_BYTES] = S_MR_ASK_PEAK, [ASK_LEAKED_BYTES] = S_MR_ASK_LEAKED};
    return ask == ASK_NOTHING ? S_MR_ASK_OUTPUT : questions[ask];
}

static void predict_task(const ProgramCase *c, bool done, TaskList *l)
{
    CoachTask *t = coach_task(l, DUTY_REQUIRED, done, "%s", tr(S_MN_T_PREDICT));
    coach_reason(t, S_NW_PREDICT_WHY, S_NW_PREDICT_CHECK);
    if (t == NULL) {
        return;
    }
    if (c->report != NULL && !done && c->answered != NULL) {
        snprintf(t->seen, sizeof t->seen, tr(S_NW_PREDICT_SEEN), c->answered);
    } else {
        snprintf(t->seen, sizeof t->seen, "%s", tr(question_of(c->exercise->ask)));
    }
}

/* What an exercise of Rat Memories asks for beyond a right answer. */
static void exercise_tasks(const ProgramCase *c, TaskList *l)
{
    const MemoryExercise *e = c->exercise;
    const bool done = c->report != NULL && c->verdict == VERDICT_DONE;
    if (e->mode == MEM_LEARN) {
        coach_reason(coach_task(l, DUTY_REQUIRED, done, "%s", tr(S_MN_T_WALK)), S_NW_WALK_WHY, S_NW_WALK_CHECK);
    } else if (e->mode == MEM_PREDICT) {
        predict_task(c, done, l);
    } else if (e->mode == MEM_OPTIMIZE) {
        CoachTask *t = coach_task(l, DUTY_REQUIRED, done, tr(e->max_steps > 0 ? S_MR_LIMIT_STEPS : S_MR_LIMIT), memories_limit(e));
        coach_reason(t, S_NW_COST_WHY, S_NW_ALL_CHECK);
        snprintf(t->check, sizeof t->check, tr(S_NW_COST_CHECK), memories_limit(e));
        if (passed(c)) {
            snprintf(t->seen, sizeof t->seen, tr(S_NW_COST), memories_cost(e, c->report), memories_limit(e));
        }
    } else {
        CoachTask *t = coach_task(l, DUTY_REQUIRED, done, "%s", tr(S_MN_T_LEAK));
        coach_reason(t, S_NW_LEAK_WHY, S_NW_LEAK_CHECK);
        tell_run(c, false, t);
    }
}

/* Why it is worth writing: the idea the mission practices. */
static void concept_reason(const Mission *m, TaskList *l)
{
    static const StrId ideas[CONCEPT_COUNT] = {
        [CONCEPT_VARIABLES] = S_NW_C_VARIABLES,   [CONCEPT_CONDITIONS] = S_NW_C_CONDITIONS, [CONCEPT_LOOPS] = S_NW_C_LOOPS,
        [CONCEPT_FUNCTIONS] = S_NW_C_FUNCTIONS,   [CONCEPT_ARRAYS] = S_NW_C_ARRAYS,         [CONCEPT_POINTERS] = S_NW_C_POINTERS,
        [CONCEPT_HEAP] = S_NW_C_HEAP,             [CONCEPT_STRUCTURES] = S_NW_C_STRUCTURES, [CONCEPT_ALGORITHMS] = S_NW_C_ALGORITHMS,
        [CONCEPT_THREADS] = S_NW_C_THREADS,       [CONCEPT_BITS] = S_NW_C_BITS,             [CONCEPT_CALLBACKS] = S_NW_C_CALLBACKS,
        [CONCEPT_DATA] = S_NW_C_DATA,
    };
    if (l->count > 0) {
        snprintf(l->items[0].why, sizeof l->items[0].why, "%s", tr(ideas[m->concept]));
    }
}

int coach_program_tasks(const ProgramCase *c, CoachTask out[COACH_TASKS])
{
    TaskList l = {out, 0};
    const Mission *m = c->mission;
    const MissionReport *r = c->report;
    const bool writes = c->exercise == NULL || c->exercise->mode >= MEM_REPAIR;
    if (writes) {
        writing_task(c, &l);
        if (c->exercise == NULL || c->exercise->mode == MEM_BUILD) concept_reason(m, &l);
        coach_mistake(&l, c->live, NULL);
        output_tasks(c, &l);
    }
    need_task(c, &l);
    if (c->exercise != NULL) {
        exercise_tasks(c, &l);
    }
    if (writes) {
        reading_task(c, &l);
        if (m->concept == CONCEPT_ARRAYS && m->act == 4) {
            coach_task(&l, DUTY_ADVISED, r != NULL && r->facts.arrays > 0, "%s", tr(S_MN_T_ARRAY));
        }
        coach_task(&l, DUTY_ADVISED, c->report != NULL, "%s", tr(S_MN_T_BRIEF));
    }
    if (writes && m->par > 0 && c->exercise == NULL) {
        coach_task(&l, DUTY_OPTIONAL, passed(c) && r->steps <= m->par, tr(S_MN_T_PAR), m->par);
        coach_task(&l, DUTY_OPTIONAL, c->solutions > 1, tr(S_MN_T_OTHER), c->solutions);
    }
    return l.count;
}
