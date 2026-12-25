#include "guide/coach.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "core/i18n.h"
#include "guide/coach_parts.h"
#include "guide/whys.h"

/* --- the lists -------------------------------------------------------------------- */

void coach_task(TaskList *l, Duty duty, bool done, const char *fmt, ...)
{
    if (l->count >= COACH_TASKS) {
        return;
    }
    CoachTask *t = &l->items[l->count++];
    va_list ap;
    va_start(ap, fmt);
    t->duty = duty;
    t->done = done;
    vsnprintf(t->text, sizeof t->text, fmt, ap);
    va_end(ap);
}

Finding *coach_found(FindingList *l, FoundKind kind, const char *fmt, ...)
{
    if (l->count >= COACH_FINDINGS) {
        return NULL;
    }
    Finding *f = &l->items[l->count++];
    va_list ap;
    va_start(ap, fmt);
    memset(f, 0, sizeof *f);
    f->kind = kind;
    vsnprintf(f->what, sizeof f->what, fmt, ap);
    va_end(ap);
    return f;
}

void coach_explain(Finding *f, const char *effect, const char *how, const char *why)
{
    if (f != NULL) {
        snprintf(f->effect, sizeof f->effect, "%s", effect);
        snprintf(f->how, sizeof f->how, "%s", how);
        f->why = why;
    }
}

const CoachTask *coach_next(const CoachTask *tasks, int count)
{
    for (int duty = DUTY_REQUIRED; duty <= DUTY_ADVISED; duty++) {
        for (int i = 0; i < count; i++) {
            if ((int)tasks[i].duty == duty && !tasks[i].done) {
                return &tasks[i];
            }
        }
    }
    return NULL;
}

/* --- the pages -------------------------------------------------------------------- */

typedef struct {
    char *text;
    size_t used, size;
} Page;

static void add(Page *p, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(p->text + p->used, p->size - p->used, fmt, ap);
    va_end(ap);
    const size_t room = p->size - p->used - 1;
    p->used += n < 0 ? 0 : (size_t)n < room ? (size_t)n : room;
}

/* "[x]" is done, "[ ]" is not. */
static void add_duty(Page *p, const CoachTask *tasks, int count, Duty duty)
{
    static const StrId names[DUTY_COUNT] = {S_MN_REQUIRED, S_MN_ADVISED, S_MN_OPTIONAL};
    bool any = false;
    for (int i = 0; i < count; i++) {
        if (tasks[i].duty != duty) {
            continue;
        }
        if (!any) {
            add(p, "# %s\n", tr(names[duty]));
            any = true;
        }
        add(p, "[%c] %s\n", tasks[i].done ? 'x' : ' ', tasks[i].text);
    }
    if (any) {
        add(p, "\n");
    }
}

static int duty_left(const CoachTask *tasks, int count, Duty duty)
{
    int left = 0;
    for (int i = 0; i < count; i++) {
        left += tasks[i].duty == duty && !tasks[i].done;
    }
    return left;
}

void coach_tasks_page(const CoachTask *tasks, int count, char *out, size_t size)
{
    Page p = {out, 0, size};
    out[0] = 0;
    for (int duty = 0; duty < DUTY_COUNT; duty++) {
        add_duty(&p, tasks, count, (Duty)duty);
    }
    if (duty_left(tasks, count, DUTY_REQUIRED) == 0) {
        add(&p, "%s ", tr(S_MN_NOTHING));
    }
    add(&p, "%s\n", tr(S_MN_KEEPS));
}

static void add_line(Page *p, StrId label, const char *text)
{
    if (text != NULL && text[0] != 0) {
        add(p, tr(label), text);
        add(p, "\n");
    }
}

void coach_findings_page(const Finding *found, int count, bool ran, char *out, size_t size)
{
    static const StrId names[] = {[FOUND_GOOD] = S_MN_GOOD, [FOUND_FACT] = S_MN_FACT, [FOUND_GUESS] = S_MN_GUESS};
    Page p = {out, 0, size};
    out[0] = 0;
    if (count == 0) {
        add(&p, "%s\n", tr(ran ? S_MN_F_CLEAN : S_MN_F_NOTHING));
    }
    for (int i = 0; i < count; i++) {
        const Finding *f = &found[i];
        const int why = f->why != NULL ? whys_find(f->why) : -1;
        add(&p, "# %s\n%s\n", tr(names[f->kind]), f->what);
        add_line(&p, S_MN_WHERE, f->where);
        add_line(&p, S_MN_EFFECT, f->effect);
        add_line(&p, S_MN_HOW, f->how);
        add_line(&p, S_MN_LEARN, why >= 0 ? whys_at(why)->question[i18n_lang()] : NULL);
        add(&p, "\n");
    }
}
