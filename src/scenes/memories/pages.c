/* What is read in Rat Memories, put together in the handbook's markup:
 * "# " starts a heading, and two spaces keep a line as it is. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "core/code_text.h"
#include "scenes/memories/state.h"
#include "scenes/mentor_view.h"

#define PAGE_BYTES 12288

typedef struct {
    char *text;
    size_t used;
} Page;

static void add(Page *p, const char *fmt, ...)
{
    if (p->used + 1 >= PAGE_BYTES) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(p->text + p->used, PAGE_BYTES - p->used, fmt, ap);
    va_end(ap);
    p->used += n > 0 ? (size_t)n : 0;
    p->used = p->used < PAGE_BYTES ? p->used : PAGE_BYTES - 1;
}

/* Every line as it is. */
static void add_raw(Page *p, const char *text)
{
    while (*text != 0) {
        const size_t len = strcspn(text, "\n");
        add(p, "  %.*s\n", (int)len, text);
        text += len + (text[len] == '\n');
    }
}

static void add_section(Page *p, StrId title, const char *text)
{
    add(p, "# %s\n%s\n\n", tr(title), text);
}

/* --- the mission, and how it went ---------------------------------------------------- */

static void add_failure(Page *p, const MissionReport *rep)
{
    add(p, "# %s\n%s\n", tr(S_MR_FAILED), rep->feedback);
    const char *lesson = mission_fault_lesson(rep);
    if (lesson != NULL) {
        add(p, "\n%s\n", lesson);
    }
    add(p, "\n");
}

static void add_done(Page *p, const MemoryExercise *e)
{
    const MemoriesView *v = &memories_view;
    add(p, "# %s\n", tr(S_MR_DONE));
    if (e->mode == MEM_PREDICT) {
        char answer[256];
        memories_answer(e, &v->report, answer, sizeof answer);
        add(p, tr(S_MR_MACHINE_SAYS), answer);
        add(p, "\n");
        if (!v->report.vm.ok) {
            add(p, "%s\n", v->report.vm.diag.msg);
        }
    } else {
        add(p, "%s\n", v->report.feedback);
    }
    add(p, "\n");
    add_section(p, S_MR_WHY, e->why[i18n_lang()]);
}

static void add_result(Page *p, const MemoryExercise *e)
{
    const MemoriesView *v = &memories_view;
    switch (v->verdict) {
    case VERDICT_DONE: add_done(p, e); break;
    case VERDICT_FAILED: add_failure(p, &v->report); break;
    case VERDICT_WALK: add_section(p, S_MR_WALK, tr(S_MR_WALK_TEXT)); break;
    case VERDICT_EXPENSIVE:
        add(p, "# %s\n", tr(S_MR_EXPENSIVE));
        add(p, tr(e->max_steps > 0 ? S_MR_EXPENSIVE_STEPS : S_MR_EXPENSIVE_TEXT), memories_cost(e, &v->report), memories_limit(e));
        add(p, "\n\n");
        break;
    case VERDICT_OTHER_GUESS:
        add(p, "# %s\n", tr(S_MR_OTHER_GUESS));
        add(p, tr(S_MR_OTHER_GUESS_TEXT), v->answered);
        add(p, "\n\n");
        break;
    }
}

/* What to do now. A result just seen says it by itself. */
static void add_now(Page *p)
{
    static MentorBrief brief; /* large */
    char now[1600];
    if (memories_view.has_report && !memories_view.edited) {
        return;
    }
    memset(&brief, 0, sizeof brief);
    memories_brief(&brief);
    coach_now_page(brief.tasks, brief.task_count, true, now, sizeof now);
    add(p, "\n%s", now);
}

static StrId question(MemoryAsk ask)
{
    switch (ask) {
    case ASK_LINE: return S_MR_ASK_LINE;
    case ASK_PEAK_BYTES: return S_MR_ASK_PEAK;
    case ASK_LEAKED_BYTES: return S_MR_ASK_LEAKED;
    default: return S_MR_ASK_OUTPUT;
    }
}

const char *memories_mission_page(void)
{
    static char text[PAGE_BYTES];
    Page p = {text, 0};
    const MemoriesView *v = &memories_view;
    const MemoryExercise *e = memories_open_one();
    const Lang lang = i18n_lang();
    text[0] = 0;
    if (v->hint != HINT_OFF) {
        char hint[LADDER_TEXT];
        ladder_text((Subject){ACTIVITY_EXERCISE, v->exercise}, v->hint, hint, sizeof hint);
        add(&p, "# %s %d/%d: %s\n%s\n\n", tr(S_MR_HINT), (int)v->hint, (int)HINT_PARTIAL, ladder_name(v->hint), hint);
    }
    if (v->has_report && !v->edited) {
        add_result(&p, e);
    }
    add(&p, "# %s\n%s\n", tr(memories_mode_name(e->mode)), e->mission.brief[lang]);
    if (e->mode == MEM_PREDICT) {
        add(&p, "\n%s\n", tr(question(e->ask)));
    }
    if (e->mode == MEM_OPTIMIZE) {
        add(&p, "\n");
        add(&p, tr(e->max_steps > 0 ? S_MR_LIMIT_STEPS : S_MR_LIMIT), memories_limit(e));
        add(&p, "\n");
    }
    add_now(&p);
    /* what a guess is about is not shown before it is right */
    const bool tells = e->mode != MEM_PREDICT || v->verdict == VERDICT_DONE;
    if (v->has_report && !v->edited && tells && v->report.vm.output[0] != 0) {
        add(&p, "\n# %s\n", tr(S_MR_OUTPUT));
        add_raw(&p, v->report.vm.output);
    }
    return text;
}

/* --- theory ---------------------------------------------------------------------------- */

const char *memories_theory_page(int exercise)
{
    static char text[PAGE_BYTES];
    Page p = {text, 0};
    const Mission *m = &memories_at(exercise)->mission;
    add(&p, "%s\n", memories_chapter(memories_chapter_of(exercise))->theory[i18n_lang()]);
    if (memories_view.place == PLACE_EXERCISE && m->file_count > 0) {
        add(&p, "\n# %s\n", tr(S_MR_TESTED));
        for (int i = 0; i < m->file_count; i++) {
            add(&p, "%s\n", m->files[i].name);
            static char code[PAGE_BYTES];
            CodeText t = code_text(code, sizeof code);
            code_put(&t, m->files[i].text);
            add_raw(&p, code);
            add(&p, "\n");
        }
    }
    return text;
}
