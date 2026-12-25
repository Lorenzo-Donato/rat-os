/* An exercise of Rat Memories: its text, its run and its end. */
#include <stdio.h>
#include <string.h>

#include "core/files.h"
#include "core/saves.h"
#include "guide/knowledge.h"
#include "scenes/memories/state.h"
#include "scenes/snapshot_view.h"

static char source[MEMORIES_SOURCE_MAX];

const MemoryExercise *memories_open_one(void)
{
    return memories_at(memories_view.exercise);
}

static bool written_by_player(void)
{
    return memories_open_one()->mode != MEM_PREDICT;
}

/* --- words ---------------------------------------------------------------------- */

static const KnownWord base_words[] = {
    {"ler", "ler()", HL_API},
    {"malloc", "malloc(bytes)", HL_API},
    {"calloc", "calloc(n, bytes)", HL_API},
    {"realloc", "realloc(p, bytes)", HL_API},
    {"free", "free(p)", HL_API},
    {"NULL", NULL, HL_API},
};
enum { BASE_WORDS = sizeof base_words / sizeof base_words[0] };
static KnownWord words[BASE_WORDS + 1]; /* and the function asked for */

/* --- the text ------------------------------------------------------------------- */

static bool source_path(char *path, size_t size)
{
    char name[64];
    memories_file_name(memories_view.exercise, name, sizeof name);
    return save_file_path(name, path, size);
}

/* False if it does not fit: half a program is neither saved nor run. */
static bool take_source(void)
{
    if (buffer_get_text(&memories_view.ed.buf, source, sizeof source) < sizeof source) {
        return true;
    }
    memories_view.unsaved = true;
    memories_say("%s", tr(S_STUDIO_TOO_BIG));
    return false;
}

bool memories_keep_source(bool quiet)
{
    char path[SAVE_PATH_BYTES];
    if (!written_by_player() || !source_path(path, sizeof path)) {
        return true;
    }
    if (!take_source()) {
        return false;
    }
    memories_view.unsaved = !file_write(path, source);
    if (memories_view.unsaved) {
        memories_say("%s", tr(S_STUDIO_SAVE_FAIL));
    } else if (!quiet) {
        char name[64];
        memories_file_name(memories_view.exercise, name, sizeof name);
        memories_say(tr(S_STUDIO_SAVED), name);
    }
    return !memories_view.unsaved;
}

bool memories_leave_exercise(int going)
{
    static int insisted = -1;
    if (memories_keep_source(true) || insisted == going) {
        insisted = -1;
        return true;
    }
    insisted = going;
    memories_say("%s", tr(S_MR_LEAVE_UNSAVED));
    return false;
}

static void forget_report(void)
{
    MemoriesView *v = &memories_view;
    v->has_report = v->edited = false;
    v->event_count = v->step = 0;
    v->mission_scroll = 0;
    v->ed.mark = v->ed.error = 0;
    v->guess[0] = v->answered[0] = 0;
}

void memories_open(int exercise)
{
    MemoriesView *v = &memories_view;
    char path[SAVE_PATH_BYTES];
    v->exercise = v->selected = exercise;
    v->place = PLACE_EXERCISE;
    v->tab = TAB_EDITOR;
    v->focus = v->unsaved = false;
    v->hint = HINT_OFF;
    v->theory_scroll = 0;
    v->lang = i18n_lang();
    v->status[0] = 0;
    forget_report();
    v->ed.words = words;
    v->ed.word_count = complete_words_goal(base_words, BASE_WORDS, memories_open_one()->mission.function, words);
    const bool saved = written_by_player() && source_path(path, sizeof path) && file_read_or_backup(path, source, sizeof source);
    buffer_set_text(&v->ed.buf, saved ? source : memories_starter(exercise, v->lang));
    v->ed.top = 0;
    v->ed.scrolled = v->ed.clicked = v->ed.dragging = v->ed.suggesting = false;
    v->unchecked = written_by_player();
    v->looked = v->broken = false;
    v->idle = 0.0;
    memories_progress()->last = exercise;
    knowledge_present(ACTIVITY_EXERCISE, exercise);
}

void memories_check_source(void)
{
    MemoriesView *v = &memories_view;
    v->unchecked = false;
    if (!written_by_player() || !memories_keep_source(true) || !take_source()) {
        return;
    }
    v->broken = !mission_look(&memories_open_one()->mission, source, &v->mistake, &v->facts);
    v->looked = true;
    v->ed.error = v->broken ? v->mistake.line : 0;
    v->ed.related_line = v->mistake.related_line;
}

void memories_live(LiveCode *out, char *text, size_t size)
{
    const MemoriesView *v = &memories_view;
    const char *function = memories_open_one()->mission.function;
    const bool ran = v->has_report && !v->edited;
    buffer_get_text(&v->ed.buf, text, size);
    *out = (LiveCode){
        .text = text,
        .starter = {memories_starter(v->exercise, LANG_PT), memories_starter(v->exercise, LANG_EN)},
        .function = function != NULL ? function : "main",
        .checked = v->looked,
        .mistake = v->broken ? &v->mistake : NULL,
        .facts = v->looked && !v->broken ? &v->facts : NULL,
        .proof = !ran ? PROOF_NONE : v->verdict == VERDICT_DONE ? PROOF_PASSED : PROOF_FAILED,
    };
}

void memories_start_over(void)
{
    MemoriesView *v = &memories_view;
    if (!written_by_player()) {
        return;
    }
    buffer_select_all(&v->ed.buf); /* Ctrl+Z brings the text back */
    if (buffer_insert_text(&v->ed.buf, memories_starter(v->exercise, i18n_lang()))) {
        buffer_move_to(&v->ed.buf, (TextPos){0, 0}, false);
        forget_report();
        v->unchecked = true;
        memories_say("%s", tr(S_STUDIO_RESET));
    }
}

/* A starting text the player has not touched follows the language. */
void memories_swap_language(void)
{
    MemoriesView *v = &memories_view;
    const Lang before = v->lang;
    v->lang = i18n_lang();
    if (take_source() && strcmp(source, memories_starter(v->exercise, before)) == 0) {
        buffer_set_text(&v->ed.buf, memories_starter(v->exercise, v->lang));
        forget_report(); /* it was about the other text */
    }
}

/* --- the run -------------------------------------------------------------------- */

int memories_last_step(void)
{
    const int steps = memory_steps(memories_view.has_report ? &memories_view.report : NULL);
    return steps > 0 ? steps - 1 : 0;
}

bool memories_may_look(void)
{
    return memories_open_one()->mode != MEM_PREDICT || memories_view.has_report;
}

static void finish(App *app)
{
    MemoriesView *v = &memories_view;
    memories_record(v->exercise, &v->report);
    beeper_play(&app->beeper, BEEP_SEAL);
    const MemoryProgress *p = memories_progress();
    if (p->incompatible) {
        memories_say("%s", tr(S_MR_NEWER));
    } else if (p->write_failed) {
        memories_say("%s", tr(S_MR_NOT_KEPT));
    } else if (memories_done(p) == MEMORIES_EXERCISES) {
        memories_say("%s", tr(S_MR_LAST));
    } else {
        v->status[0] = 0;
    }
}

void memories_run(App *app)
{
    MemoriesView *v = &memories_view;
    const MemoryExercise *e = memories_open_one();
    const bool predicting = e->mode == MEM_PREDICT;
    if (predicting && v->guess[strspn(v->guess, " ")] == 0) {
        memories_say("%s", tr(S_MR_GUESS_EMPTY));
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    if (!take_source()) {
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    v->status[0] = 0;
    memories_check_source();
    v->focus = false;
    v->verdict = predicting ? memories_predict(e, source, v->guess, &v->report) : memories_check(e, source, &v->report);
    v->has_report = true;
    v->edited = false;
    v->mission_scroll = 0;
    v->event_count = heap_ledger(&v->report.vm, v->events, LEDGER_MAX);
    memcpy(v->answered, v->guess, sizeof v->answered);
    const bool stopped = v->report.status == MISSION_VM_ERROR || v->report.status == MISSION_LEAKED;
    v->step = stopped && !predicting ? memories_last_step() : 0;
    if (v->tab == TAB_THEORY) {
        v->tab = TAB_EDITOR;
    }
    if (v->verdict == VERDICT_DONE) {
        finish(app);
    } else if (v->verdict == VERDICT_WALK) {
        v->tab = TAB_MEMORY;
        memories_say("%s", tr(S_MR_WALK_TEXT));
        beeper_play(&app->beeper, BEEP_TICK);
    } else {
        beeper_play(&app->beeper, v->verdict == VERDICT_EXPENSIVE ? BEEP_TICK : BEEP_FAULT);
    }
}

/* Reaching the last step, the one before the end of the run, is what a
 * MEM_LEARN asks for. */
void memories_go_to_step(App *app, int step)
{
    MemoriesView *v = &memories_view;
    const int last = memories_last_step();
    if (!v->has_report || v->edited) {
        memories_say("%s", tr(S_MR_RUN_FIRST));
        return;
    }
    v->step = step < 0 ? 0 : step > last ? last : step;
    if (v->verdict == VERDICT_WALK && v->step >= last - 1) {
        v->verdict = VERDICT_DONE;
        finish(app);
        if (v->status[0] == 0) {
            memories_say("%s", tr(S_MR_WALKED));
        }
    }
}
