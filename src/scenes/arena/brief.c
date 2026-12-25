/* What the Arena tells R-07 about the match on the board. */
#include <stdio.h>

#include "arena/fields.h"
#include "arena/round_words.h"
#include "arena/run.h"
#include "progress/progress.h"
#include "scenes/arena/scene_parts.h"
#include "scenes/mentor_view.h"
#include "scenes/scenes.h"
#include "story/story.h"

/* The hints of a battle change with its rounds, and with a run's tasks. */
static void add_rounds(const Arena *a, MentorBrief *b)
{
    char name[80];
    if (a->run && a->task.kind != TASK_NONE) {
        mentor_add_subject(b, (Subject){SUBJECT_TASK, (int)a->task.kind}, task_name(a->task.kind));
    }
    if (a->round_every > 0) {
        snprintf(name, sizeof name, tr(S_MN_HINT_ROUND), a->turn / a->round_every + 1, round_name(a->now));
        mentor_add_subject(b, (Subject){SUBJECT_ROUND, (int)a->now}, name);
    }
}

void arena_brief(MentorBrief *b)
{
    ArenaSession *s = &arena_session;
    if (!arena_has_session() || arena_viewer != NULL) {
        return;
    }
    const int chapter = story_active();
    const char *title = chapter >= 0 ? story_at(chapter)->title[i18n_lang()] : field_at(s->field)->title[i18n_lang()];
    const Activity a = {chapter >= 0 ? ACTIVITY_CHAPTER : ACTIVITY_FIELD, chapter >= 0 ? chapter : s->field};
    const MatchCase c = {.match = &s->match, .waste = &s->waste, .ledger = &s->ledger, .story = &s->story, .files = &s->project->wt,
                         .field = s->field, .chapter = chapter,
                         .best = chapter >= 0 ? story_progress()->rec[chapter].best_turns : progress()->fields[s->field].best_turns};
    const Tab *tab = tabs_current(&s->tabs);
    snprintf(b->title, sizeof b->title, "%s", title);
    mentor_add_subject(b, subject_of(a), title);
    add_rounds(&s->match.arena, b);
    if (tab != NULL) {
        buffer_get_text(&tab->ed.buf, b->code, sizeof b->code);
    }
    b->task_count = coach_match_tasks(&c, b->tasks);
    b->found_count = coach_match_findings(&c, b->found);
    b->ran = s->match.arena.turn > 0;
}
