/* What the API training tells R-07 about the exercise chosen. */
#include <stdio.h>

#include "scenes/drill/state.h"
#include "scenes/mentor_view.h"

void drill_brief(MentorBrief *b)
{
    const DrillDesk *d = &drill_desk;
    if (!d->ready) {
        return;
    }
    const DrillResult *result = d->practicing && d->has_result ? &d->result : NULL;
    snprintf(b->title, sizeof b->title, "%s", desk_drill()->words);
    mentor_add_subject(b, (Subject){SUBJECT_DRILL, d->at}, b->title);
    LiveCode live;
    if (d->practicing) {
        desk_live(&live, b->code, sizeof b->code);
    }
    const DrillCase c = {.drill = desk_drill(), .solved = drill_solved(d->at) && (result == NULL || result->verdict == DRILL_PASSED),
                         .result = result, .live = d->practicing ? &live : NULL};
    b->task_count = coach_drill_tasks(&c, b->tasks);
    b->found_count = coach_drill_findings(result, b->found);
    b->ran = result != NULL;
}
