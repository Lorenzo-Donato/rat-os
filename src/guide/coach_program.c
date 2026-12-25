/* What the last run of a program shows, and the API training. */
#include <stdio.h>

#include "core/i18n.h"
#include "core/teaching.h"
#include "core/text.h"
#include "guide/coach_parts.h"

#define MANY_TRIES 3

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

/* The words of the exercise that the code does not have yet. */
static int missing_words(const DrillCase *c, char *out, size_t size)
{
    char word[32];
    int missing = 0;
    out[0] = 0;
    for (int i = 0; drill_word(c->drill, i, word, sizeof word); i++) {
        if (!live_uses(c->live->text, word)) {
            text_append(out, size, missing++ > 0 ? ", " : "");
            text_append(out, size, word);
        }
    }
    return missing;
}

static void drill_words(const DrillCase *c, TaskList *l)
{
    char words[200] = "";
    const bool known = c->live != NULL && c->live->text != NULL;
    const bool there = known && missing_words(c, words, sizeof words) == 0;
    CoachTask *t = coach_task(l, DUTY_REQUIRED, c->solved || there, tr(S_MN_T_DRILL_WORDS), c->drill->words);
    coach_reason(t, S_NW_DRILL_WHY, S_NW_WORDS_CHECK);
    if (t != NULL && known) {
        snprintf(t->seen, sizeof t->seen, there ? "%s" : tr(S_NW_WORDS_SEEN), there ? tr(S_NW_WORDS_ALL) : words);
    }
}

static void drill_cases(const DrillCase *c, TaskList *l)
{
    const DrillResult *r = c->result;
    CoachTask *t = coach_task(l, DUTY_REQUIRED, c->solved, tr(S_MN_T_DRILL), DRILL_CASES);
    coach_reason(t, S_NW_DRILL_WHY, S_NW_ALL_CHECK);
    if (t == NULL) {
        return;
    }
    snprintf(t->check, sizeof t->check, tr(S_NW_DRILL_CHECK), DRILL_CASES);
    if (r == NULL) {
        snprintf(t->seen, sizeof t->seen, "%s", tr(S_NW_NOT_RUN));
    } else if (r->verdict == DRILL_WRONG) {
        snprintf(t->seen, sizeof t->seen, tr(S_NW_DRILL_SEEN), r->at + 1, r->why);
    } else if (r->verdict == DRILL_CRASHED) {
        snprintf(t->seen, sizeof t->seen, tr(S_NW_DRILL_SEEN), r->at + 1, r->diag.msg);
        coach_where(t, NULL, r->diag.line, c->live != NULL ? c->live->text : NULL);
    } else if (r->verdict == DRILL_UNUSED) {
        snprintf(t->seen, sizeof t->seen, "%s", r->why);
    }
}

int coach_drill_tasks(const DrillCase *c, CoachTask out[COACH_TASKS])
{
    TaskList l = {out, 0};
    coach_mistake(&l, c->live, NULL);
    drill_words(c, &l);
    drill_cases(c, &l);
    coach_task(&l, DUTY_ADVISED, c->solved, "%s", tr(S_MN_T_DRILL_LOOK));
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
