/* What RatStudio tells R-07 about the mission or problem that is open. */
#include <stdio.h>

#include "progress/progress.h"
#include "scenes/mentor_view.h"
#include "scenes/studio/state.h"

void studio_brief(MentorBrief *b)
{
    const Studio *s = &studio_state;
    if (!s->ready) {
        return;
    }
    const Mission *m = studio_active_mission();
    const bool problem = s->catalog_idx >= 0;
    const Activity a = {problem ? ACTIVITY_PROBLEM : ACTIVITY_MISSION, problem ? s->catalog_idx : s->mission};
    const MissionRecord *record = &progress()->missions[s->mission];
    const ProgramCase c = {.mission = m, .report = s->has_report && !s->edited ? &s->report : NULL,
                           .failures = problem ? 0 : record->failures_in_row, .solutions = problem ? 0 : record->solutions};
    snprintf(b->title, sizeof b->title, "%s", m->title[i18n_lang()]);
    mentor_add_subject(b, subject_of(a), b->title);
    buffer_get_text(&s->ed.buf, b->code, sizeof b->code);
    b->task_count = coach_program_tasks(&c, b->tasks);
    b->found_count = coach_program_findings(&c, b->found);
    b->ran = c.report != NULL;
}
