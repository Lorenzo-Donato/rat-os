#include "guide/coach.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "core/i18n.h"
#include "guide/coach_parts.h"
#include "guide/whys.h"

/* --- the lists -------------------------------------------------------------------- */

CoachTask *coach_task(TaskList *l, Duty duty, bool done, const char *fmt, ...)
{
    if (l->count >= COACH_TASKS) {
        return NULL;
    }
    CoachTask *t = &l->items[l->count++];
    va_list ap;
    va_start(ap, fmt);
    *t = (CoachTask){.duty = duty, .done = done};
    vsnprintf(t->text, sizeof t->text, fmt, ap);
    va_end(ap);
    return t;
}

void coach_reason(CoachTask *t, StrId why, StrId check)
{
    if (t != NULL) {
        snprintf(t->why, sizeof t->why, "%s", tr(why));
        snprintf(t->check, sizeof t->check, "%s", tr(check));
    }
}

void coach_where(CoachTask *t, const char *file, int line, const char *code)
{
    char text[120];
    if (t == NULL || code == NULL || line <= 0) {
        return;
    }
    live_line(code, line, text, sizeof text);
    if (file != NULL) {
        snprintf(t->where, sizeof t->where, tr(S_NW_FILE_LINE), file, line, text);
    } else {
        snprintf(t->where, sizeof t->where, tr(S_NW_LINE), line, text);
    }
}

void coach_say(CoachTask *t, StrId how, StrId seen)
{
    if (t != NULL) {
        snprintf(t->how, sizeof t->how, "%s", tr(how));
        snprintf(t->seen, sizeof t->seen, "%s", tr(seen));
    }
}

/* --- the text being written ------------------------------------------------------------ */

/* The first sentence of a TODO, and no more than a few lines of a narrow
 * panel: the rest is in the code, beside it. */
static void short_todo(const char *text, char *out, size_t size)
{
    const char *stop = strstr(text, ". ");
    size_t length = stop != NULL ? (size_t)(stop - text) + 1 : strlen(text);
    if (length + 4 > size) {
        length = size - 4;
        while (length > 0 && text[length] != ' ') {
            length--;
        }
        snprintf(out, size, "%.*s...", (int)length, text);
        return;
    }
    snprintf(out, size, "%.*s", (int)length, text);
}

/* Where the TODO is. A comment that only points at the place is told too. */
static void place_todo(CoachTask *task, const LiveCode *live, const char *file, const Todo *t)
{
    if (task == NULL) {
        return;
    }
    if (t->text[0] == 0) {
        coach_where(task, file, t->line, live->text);
        return;
    }
    const char *said = t->marked ? "" : t->text;
    snprintf(task->where, sizeof task->where, tr(S_NW_LINE_AT), file != NULL ? file : "", file != NULL ? ", " : "", t->line,
             said[0] != 0 ? ": " : "", said);
}

/* The first TODO not done yet, or NULL. */
static const Todo *todo_left(const Todo *todos, int count)
{
    int i = 0;
    while (i < count && todos[i].state == TODO_DONE) {
        i++;
    }
    return i < count ? &todos[i] : NULL;
}

void coach_todo(TaskList *l, const LiveCode *live, const char *file, bool written)
{
    Todo todos[TODO_MOST];
    char asked[120];
    const int count = live != NULL ? live_todos(live, todos) : 0;
    if (count == 0) {
        return;
    }
    const Todo *open = live_open(todos, count);
    const Todo *left = open != NULL ? open : todo_left(todos, count);
    const Todo *t = left != NULL ? left : &todos[count - 1];
    const bool done = written || left == NULL;
    const bool field = file != NULL;
    const StrId format = t->step ? S_NW_STEP : t->marked ? S_NW_TODO : field ? S_NW_FIELD_WRITE : S_NW_WRITE;
    short_todo(t->text, asked, sizeof asked);
    const char *what = t->marked ? asked : live->function;
    CoachTask *task = format == S_NW_FIELD_WRITE ? coach_task(l, DUTY_REQUIRED, done, "%s", tr(format))
                                                 : coach_task(l, DUTY_REQUIRED, done, tr(format), what);
    coach_reason(task, field ? S_NW_FIELD_WHY : S_NW_WRITE_WHY, field ? S_NW_FIELD_CHECK : S_NW_RUN_CHECK);
    place_todo(task, live, file, t);
    if (task != NULL) {
        task->first = open != NULL;
        todo_count(t, task->seen, sizeof task->seen);
    }
}

/* The first TODO of that state, or NULL. */
static const Todo *todo_in(const Todo *todos, int count, TodoState state)
{
    for (int i = 0; i < count; i++) {
        if (todos[i].state == state) {
            return &todos[i];
        }
    }
    return NULL;
}

void coach_tried(TaskList *l, const LiveCode *live, const char *file)
{
    enum { ENOUGH_TURNS = 3 }; /* before a line may be missed */
    enum { SLOW_TURNS = 10 };  /* before the condition is worth another look */
    Todo todos[TODO_MOST];
    if (live == NULL || live->mistake != NULL) {
        return;
    }
    const int count = live_todos(live, todos);
    const int turns = live->trace != NULL ? live->trace->turns : 0;
    const Todo *fresh = todo_in(todos, count, TODO_WRITTEN);
    const Todo *skipped = turns >= ENOUGH_TURNS ? todo_in(todos, count, TODO_SKIPPED) : NULL;
    const Todo *partly = turns >= ENOUGH_TURNS ? todo_in(todos, count, TODO_PARTLY) : NULL;
    const Todo *ran = todo_in(todos, count, TODO_RAN);
    CoachTask *t = NULL;
    if (fresh != NULL) {
        t = coach_task(l, DUTY_ADVISED, false, "%s", tr(S_NW_TRY));
        coach_say(t, S_NW_TRY_HOW, S_NW_TRY_SEEN);
        coach_where(t, file, fresh->line, live->text);
    } else if (skipped != NULL) {
        t = coach_task(l, DUTY_ADVISED, false, "%s", tr(S_NW_MISSED));
        coach_say(t, S_NW_MISSED_HOW, S_NW_MISSED_SEEN);
        coach_where(t, file, skipped->line, live->text);
    } else if (partly != NULL) {
        t = coach_task(l, DUTY_ADVISED, false, tr(S_NW_IDLE), partly->idle);
        coach_say(t, S_NW_IDLE_HOW, S_NW_IDLE_SEEN);
        coach_where(t, file, partly->idle, live->text);
    } else if (ran != NULL && ran->goal > 0) {
        char missing[80];
        todo_count(ran, missing, sizeof missing);
        t = coach_task(l, DUTY_ADVISED, false, tr(S_NW_SHOW), missing);
        if (t != NULL) {
            t->first = true;
            snprintf(t->how, sizeof t->how, "%s", turns >= SLOW_TURNS ? tr(S_NW_SHOW_HOW) : "");
        }
        return; /* the task of the TODO tells when it is done */
    }
    if (t != NULL) {
        t->first = true;
        snprintf(t->check, sizeof t->check, "%s", tr(S_NW_TRY_CHECK));
    }
}

void coach_mistake(TaskList *l, const LiveCode *live, const char *file)
{
    if (live == NULL || live->mistake == NULL) {
        return;
    }
    const VmDiag *d = live->mistake;
    const bool here = file == NULL || strcmp(d->file, file) == 0;
    CoachTask *t = file != NULL ? coach_task(l, DUTY_REQUIRED, false, tr(S_NW_FIX_FILE), d->file, d->line, d->msg)
                                : coach_task(l, DUTY_REQUIRED, false, tr(S_NW_FIX), d->line, d->msg);
    coach_reason(t, S_NW_FIX_WHY, file != NULL ? S_NW_FIX_ARENA_CHECK : S_NW_FIX_CHECK);
    coach_where(t, NULL, here ? d->line : 0, live->text);
    if (t != NULL) {
        t->first = true;
    }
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
    for (int i = 0; i < count; i++) {
        if (tasks[i].first && !tasks[i].done) {
            return &tasks[i];
        }
    }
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

/* --- now ------------------------------------------------------------------------------ */

static const CoachTask *beyond(const CoachTask *tasks, int count)
{
    for (int i = 0; i < count; i++) {
        if (tasks[i].duty == DUTY_OPTIONAL && !tasks[i].done) {
            return &tasks[i];
        }
    }
    return NULL;
}

static int now_line(NowLine *out, int count, NowKind kind, StrId label, const char *text)
{
    if (text[0] == 0) {
        return count;
    }
    out[count].kind = kind;
    snprintf(out[count].text, sizeof out[count].text, tr(label), text);
    return count + 1;
}

int coach_now(const CoachTask *tasks, int count, NowLine out[NOW_LINES])
{
    const CoachTask *t = coach_next(tasks, count);
    if (count == 0) {
        return 0;
    }
    out[0].kind = NOW_TASK;
    if (t == NULL) {
        const CoachTask *more = beyond(tasks, count);
        snprintf(out[0].text, sizeof out[0].text, more != NULL ? tr(S_NW_ALL_NEXT) : "%s", more != NULL ? more->text : tr(S_NW_ALL));
        return 1;
    }
    snprintf(out[0].text, sizeof out[0].text, "%s", t->text);
    int n = now_line(out, 1, NOW_HOW, S_NW_HOW, t->how);
    n = now_line(out, n, NOW_SEEN, S_NW_SEEN, t->seen);
    n = now_line(out, n, NOW_WHERE, S_NW_WHERE, t->where);
    n = now_line(out, n, NOW_CHECK, S_NW_CHECK, t->check);
    return now_line(out, n, NOW_WHY, S_NW_REASON, t->why);
}

void coach_now_page(const CoachTask *tasks, int count, bool named, char *out, size_t size)
{
    NowLine lines[NOW_LINES];
    Page p = {out, 0, size};
    const int n = coach_now(tasks, count, lines);
    out[0] = 0;
    if (n > 0) {
        add(&p, "# %s\n", tr(S_NW_TITLE));
    }
    for (int i = named ? 0 : 1; i < n; i++) {
        add(&p, "%s\n", lines[i].text);
    }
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
    coach_now_page(tasks, count, coach_next(tasks, count) == NULL, out, size); /* R-07 has just said the task */
    Page p = {out, strlen(out), size};
    add(&p, "\n");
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
