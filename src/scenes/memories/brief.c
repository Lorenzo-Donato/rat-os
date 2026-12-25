/* What Rat Memories tells R-07 about the exercise that is open. */
#include <stdio.h>

#include "scenes/memories/state.h"
#include "scenes/mentor_view.h"

/* In the archive, the exercise pointed at; past them come the sandbox and
 * the laboratory, which are no exercise. */
static int exercise_shown(void)
{
    const MemoriesView *v = &memories_view;
    if (v->place == PLACE_EXERCISE) {
        return v->exercise;
    }
    return v->place == PLACE_ARCHIVE && v->selected < MEMORIES_EXERCISES ? v->selected : -1;
}

void memories_brief(MentorBrief *b)
{
    const MemoriesView *v = &memories_view;
    const int at = v->ready ? exercise_shown() : -1;
    if (at < 0) {
        return;
    }
    const MemoryExercise *e = memories_at(at);
    snprintf(b->title, sizeof b->title, "%s", e->mission.title[i18n_lang()]);
    mentor_add_subject(b, subject_of((Activity){ACTIVITY_EXERCISE, at}), b->title);
    if (v->place != PLACE_EXERCISE) {
        return;
    }
    LiveCode live;
    memories_live(&live, b->code, sizeof b->code);
    const ProgramCase c = {.mission = &e->mission, .report = v->has_report && !v->edited ? &v->report : NULL, .exercise = e,
                           .verdict = v->verdict, .before = v->has_report ? &v->report : NULL, .live = &live,
                           .answered = v->answered};
    b->task_count = coach_program_tasks(&c, b->tasks);
    b->found_count = coach_program_findings(&c, b->found);
    b->ran = c.report != NULL;
}
