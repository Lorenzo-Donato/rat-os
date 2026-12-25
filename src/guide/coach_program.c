/* The same for a program that is checked on many inputs. */
#include <stdio.h>

#include "core/i18n.h"
#include "core/teaching.h"
#include "guide/coach_parts.h"

#define MANY_TRIES 3

/* What an exercise of Rat Memories asks for beyond a right answer. */
static void exercise_tasks(const ProgramCase *c, TaskList *l)
{
    const MemoryExercise *e = c->exercise;
    const bool done = c->report != NULL && c->verdict == VERDICT_DONE;
    switch (e->mode) {
    case MEM_LEARN: coach_task(l, DUTY_REQUIRED, done, "%s", tr(S_MN_T_WALK)); break;
    case MEM_PREDICT: coach_task(l, DUTY_REQUIRED, done, "%s", tr(S_MN_T_PREDICT)); break;
    case MEM_OPTIMIZE:
        coach_task(l, DUTY_REQUIRED, done, tr(e->max_steps > 0 ? S_MR_LIMIT_STEPS : S_MR_LIMIT), memories_limit(e));
        break;
    default: break;
    }
    if (e->mode == MEM_REPAIR || e->mode == MEM_BUILD) {
        coach_task(l, DUTY_REQUIRED, done, "%s", tr(S_MN_T_LEAK));
    }
}

/* The judge stops at the first failure. An untried case stays unchecked. */
static void output_tasks(const Mission *m, const MissionReport *r, TaskList *l)
{
    const bool compiled = r != NULL && r->planned > 0;
    const int correct = compiled ? r->correct_outputs : 0;
    coach_task(l, DUTY_REQUIRED, compiled, "%s", tr(S_MN_T_BUILD));
    if (m->make != NULL) {
        coach_task(l, DUTY_REQUIRED, correct > 0, "%s", tr(S_MN_T_FIRST));
    }
    if (m->empty_case > 0) {
        coach_task(l, DUTY_REQUIRED, correct >= m->empty_case, "%s", tr(S_MN_T_EMPTY));
    }
    coach_task(l, DUTY_REQUIRED, compiled && correct == r->planned, "%s", tr(S_MN_T_OUTPUT));
}

int coach_program_tasks(const ProgramCase *c, CoachTask out[COACH_TASKS])
{
    TaskList l = {out, 0};
    const Mission *m = c->mission;
    const MissionReport *r = c->report;
    const bool writes = c->exercise == NULL || c->exercise->mode >= MEM_REPAIR;
    if (writes) output_tasks(m, r, &l);
    if (m->need != NEED_NOTHING) {
        coach_task(&l, DUTY_REQUIRED, r != NULL && r->demonstrated, tr(S_MN_T_CONCEPT), tr(concept_name(m->concept)));
    }
    if (c->exercise != NULL) {
        exercise_tasks(c, &l);
    }
    if (writes) {
        if (m->concept == CONCEPT_ARRAYS && m->act == 4) {
            coach_task(&l, DUTY_ADVISED, r != NULL && r->facts.arrays > 0, "%s", tr(S_MN_T_ARRAY));
        }
        coach_task(&l, DUTY_ADVISED, c->report != NULL, "%s", tr(S_MN_T_BRIEF));
    }
    if (writes && m->par > 0 && c->exercise == NULL) {
        coach_task(&l, DUTY_OPTIONAL, r != NULL && r->status == MISSION_PASSED && r->steps <= m->par, tr(S_MN_T_PAR), m->par);
        coach_task(&l, DUTY_OPTIONAL, c->solutions > 1, tr(S_MN_T_OTHER), c->solutions);
    }
    return l.count;
}

/* --- the report ---------------------------------------------------------------------- */

static void went_well(const ProgramCase *c, FindingList *l)
{
    const MissionReport *r = c->report;
    const int cases = r->planned > 0 ? r->planned : r->cases;
    Finding *f = coach_found(l, FOUND_GOOD, tr(S_MN_F_PASSED), cases, cases);
    const Teaching *t = c->exercise == NULL ? teaching_for(c->mission) : NULL;
    coach_explain(f, "", "", NULL);
    if (t != NULL && f != NULL) {
        snprintf(f->effect, sizeof f->effect, "%s", teaching_why(t, c->mission, r, i18n_lang()));
    }
    if (c->exercise == NULL && c->mission->par > 0 && r->steps > c->mission->par) {
        coach_explain(coach_found(l, FOUND_FACT, tr(S_MN_F_STEPS), r->steps, c->mission->par), tr(S_MN_F_CORRECT), "", "quadratico");
    }
}

static void went_wrong(const ProgramCase *c, FindingList *l)
{
    const MissionReport *r = c->report;
    const char *lesson = mission_fault_lesson(r);
    Finding *f = coach_found(l, FOUND_FACT, "%s", r->feedback);
    coach_explain(f, "", lesson != NULL ? lesson : "", NULL);
    if (f == NULL) {
        return;
    }
    if (r->vm.diag.line > 0 && !r->vm.ok) {
        snprintf(f->where, sizeof f->where, tr(S_MN_F_LINE), r->vm.diag.line);
    }
    if (r->cases > 1) {
        snprintf(f->effect, sizeof f->effect, tr(S_MN_F_CASE), r->cases, r->planned);
    } else if (r->cases == 1) {
        snprintf(f->effect, sizeof f->effect, "%s", tr(S_MN_F_FIRST_CASE));
    }
    if (r->slip != NULL) { /* the output is the one that way of thinking gives */
        coach_explain(coach_found(l, FOUND_GUESS, "%s", r->slip->ask[i18n_lang()]), "", "", NULL);
    }
}

/* A prediction can be right precisely because the supplied program faults.
 * Judge the prediction before looking at the program's status. */
static bool exercise_finding(const ProgramCase *c, FindingList *l)
{
    const MemoryExercise *e = c->exercise;
    if (e == NULL) return false;
    if (c->verdict == VERDICT_EXPENSIVE) {
        const bool steps = e->max_steps > 0;
        Finding *f = coach_found(l, FOUND_FACT, tr(steps ? S_MR_EXPENSIVE_STEPS : S_MR_EXPENSIVE_TEXT),
                                 memories_cost(e, c->report), memories_limit(e));
        coach_explain(f, tr(S_MN_F_OVER), tr(steps ? S_MN_F_LOOPS : S_MN_F_ALLOC), steps ? "quadratico" : "bytes");
    } else if (c->verdict == VERDICT_WALK) {
        coach_explain(coach_found(l, FOUND_FACT, "%s", tr(S_MN_F_INSPECT)), "", tr(S_MR_WALK_TEXT), NULL);
    } else if (c->verdict == VERDICT_OTHER_GUESS) {
        static const StrId questions[] = {
            [ASK_OUTPUT] = S_MR_ASK_OUTPUT, [ASK_LINE] = S_MR_ASK_LINE,
            [ASK_PEAK_BYTES] = S_MR_ASK_PEAK, [ASK_LEAKED_BYTES] = S_MR_ASK_LEAKED
        };
        coach_explain(coach_found(l, FOUND_FACT, "%s", tr(S_MN_F_PREDICT)), "", tr(questions[e->ask]), NULL);
    } else if (e->mode == MEM_PREDICT && c->verdict == VERDICT_DONE) {
        coach_found(l, FOUND_GOOD, "%s", tr(S_MN_F_PREDICT_OK));
    } else {
        return false;
    }
    return true;
}

int coach_program_findings(const ProgramCase *c, Finding out[COACH_FINDINGS])
{
    FindingList l = {out, 0};
    if (c->report == NULL) {
        return 0;
    }
    if (exercise_finding(c, &l)) return l.count;
    if (c->report->status == MISSION_PASSED) {
        went_well(c, &l);
        return l.count;
    }
    went_wrong(c, &l);
    if (c->failures >= MANY_TRIES) {
        coach_found(&l, FOUND_FACT, tr(S_MN_F_TRIES), c->failures);
    }
    return l.count;
}

/* --- the API training ------------------------------------------------------------------ */

int coach_drill_tasks(const Drill *d, bool solved, CoachTask out[COACH_TASKS])
{
    TaskList l = {out, 0};
    coach_task(&l, DUTY_REQUIRED, solved, tr(S_MN_T_DRILL), DRILL_CASES);
    coach_task(&l, DUTY_REQUIRED, solved, tr(S_MN_T_DRILL_WORDS), d->words);
    coach_task(&l, DUTY_ADVISED, solved, "%s", tr(S_MN_T_DRILL_LOOK));
    return l.count;
}

int coach_drill_findings(const DrillResult *result, Finding out[COACH_FINDINGS])
{
    FindingList l = {out, 0};
    char effect[200];
    if (result == NULL) {
        return 0;
    }
    if (result->verdict == DRILL_PASSED) {
        coach_found(&l, FOUND_GOOD, tr(S_MN_F_DRILL_OK), DRILL_CASES);
        return l.count;
    }
    const bool stopped = result->verdict == DRILL_BROKEN || result->verdict == DRILL_CRASHED;
    Finding *f = coach_found(&l, FOUND_FACT, "%s", stopped ? result->diag.msg : result->why);
    const bool situation = result->verdict == DRILL_CRASHED || result->verdict == DRILL_WRONG;
    snprintf(effect, sizeof effect, tr(S_MN_F_DRILL), result->at + 1, DRILL_CASES);
    coach_explain(f, situation ? effect : "", situation ? tr(S_MN_F_DRILL_HOW) : "", NULL);
    if (f != NULL && stopped) {
        snprintf(f->where, sizeof f->where, tr(S_MN_F_LINE), result->diag.line);
    }
    return l.count;
}
