/* What the Arena tells R-07 about the match on the board. */
#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "arena/round_words.h"
#include "arena/run.h"
#include "guide/now_fields.h"
#include "progress/progress.h"
#include "scenes/arena/code_parts.h"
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

/* What the compiler says of the text now. While the player types, the last
 * word stands, so that the task does not blink. */
static const VmDiag *mistake_now(const ArenaSession *s, bool stale)
{
    if (s->mistake[0] != 0 || (code_view.unchecked && code_view.broken)) {
        return &code_view.mistake;
    }
    return !s->bot.ok && !stale ? &s->bot.result.diag : NULL;
}

void session_traced(const ArenaSession *s, const char *path, bool stale, LiveCode *out)
{
    if (!stale && s->trace.revision == s->bot.revision && bot_source(&s->bot, path, &out->file) != NULL) {
        out->trace = &s->trace;
    }
}

bool arena_live(const ArenaSession *s, LiveCode *out)
{
    static char text[WT_FILE_MAX + 1];
    const char *now = session_text(s, "bot.c");
    const int chapter = story_active();
    const Outcome outcome = s->match.arena.outcome;
    if (now == NULL) {
        return false;
    }
    snprintf(text, sizeof text, "%s", now);
    const bool stale = session_stale(s);
    *out = (LiveCode){.text = text, .checked = !code_view.unchecked, .mistake = mistake_now(s, stale)};
    out->function = session_battle(s) ? NULL : "on_turn_started"; /* a battle starts from a program that plays */
    if (chapter >= 0) {
        out->starter[LANG_PT] = story_at(chapter)->starter;
        out->starter[LANG_EN] = story_at(chapter)->starter_en;
    } else if (!session_battle(s)) {
        const ArenaField *f = field_at(s->field);
        out->starter[LANG_PT] = *f->starter;
        out->starter[LANG_EN] = f->starter_en != NULL ? *f->starter_en : NULL;
    }
    session_traced(s, "bot.c", stale, out);
    const FieldNote *note = field_note(chapter >= 0 ? story_at(chapter)->id : field_at(s->field)->scenario->id);
    out->goals = note != NULL ? note->goals : NULL;
    out->proved = &s->proved;
    if (outcome == OUTCOME_WON && !stale) {
        out->proof = PROOF_PASSED;
    } else if (outcome != OUTCOME_RUNNING && !stale && !session_battle(s)) {
        out->proof = PROOF_FAILED; /* a battle is lost for many reasons */
    }
    return true;
}

bool session_prove(ArenaSession *s)
{
    LiveCode live;
    Todo todos[TODO_MOST];
    return arena_live(s, &live) && live_prove(&s->proved, todos, live_todos(&live, todos));
}

void session_tell_proved(ArenaSession *s)
{
    static MentorBrief brief; /* large */
    LiveCode live;
    Todo todos[TODO_MOST];
    char count[80] = "";
    memset(&brief, 0, sizeof brief);
    arena_brief(&brief);
    const CoachTask *next = coach_next(brief.tasks, brief.task_count);
    for (int i = arena_live(s, &live) ? live_todos(&live, todos) - 1 : -1; i >= 0; i--) {
        if (todos[i].state == TODO_DONE && todos[i].goal > 0) {
            todo_count(&todos[i], count, sizeof count);
        }
    }
    if (next != NULL) {
        session_say(s, tr(S_NW_TODO_DONE), count, next->text);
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
    LiveCode live;
    LiveCode task;
    const bool written = arena_live(s, &live);
    const bool tasked = desk_run(s) && desk_file_live(s, RUN_TASK_FILE, &task);
    const MatchCase c = {.live = written ? &live : NULL, .task = tasked ? &task : NULL,
                         .match = &s->match, .waste = &s->waste, .ledger = &s->ledger, .story = &s->story, .files = &s->project->wt,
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
