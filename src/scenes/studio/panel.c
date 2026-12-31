#include <stdio.h>
#include <string.h>

#include "battle/difficulty.h"
#include "core/catalog.h"
#include "core/teaching.h"
#include "guide/ladder.h"
#include "guide/trail.h"
#include "scenes/studio/pen.h"
#include "scenes/studio/views.h"
#include "scenes/todo_notes.h"
#include "term/utf8.h"

enum { FOOTER_H = 4 };

static int last_row(const Grid *g) { return g->rows - 5 - FOOTER_H; }

/* Text as the program printed it, spaces kept. */
static void raw_lines(Pen *pen, int max_lines, const char *s, Style st)
{
    for (int i = 0; i < max_lines && *s != 0 && pen->y <= pen->last; i++) {
        size_t len = strcspn(s, "\n");
        char line[160];
        snprintf(line, sizeof line, "%.*s", (int)(len < sizeof line ? len : sizeof line - 1), s);
        grid_print_n(pen->g, panel_x(pen->g) + 2, pen->y++, line, panel_text_w(pen->g), st);
        s += len + (s[len] == '\n');
    }
}

/* "LÓGICA · caso 3 de 48": what kind of problem this is, before its details. */
static void draw_verdict(Pen *pen, const MissionReport *rep)
{
    static const StrId names[] = {
        [MISTAKE_SYNTAX] = S_MS_SYNTAX,   [MISTAKE_LOGIC] = S_MS_LOGIC,     [MISTAKE_FORMAT] = S_MS_FORMAT,
        [MISTAKE_MEMORY] = S_MS_MEMORY,   [MISTAKE_ENDLESS] = S_MS_ENDLESS, [MISTAKE_RUNTIME] = S_MS_RUNTIME,
        [MISTAKE_GOAL] = S_MS_GOAL,
    };
    Mistake kind = mission_mistake(rep);
    char line[80];
    if (kind == MISTAKE_NONE) {
        return;
    }
    snprintf(line, sizeof line, rep->planned > 1 && rep->cases > 0 ? tr(S_MS_CASE) : "%s", tr(names[kind]), rep->cases,
             rep->planned);
    pen_text(pen, 1, line, kind == MISTAKE_FORMAT || kind == MISTAKE_GOAL ? PAL_AMBER : PAL_FAULT);
}

/* One side of the comparison. The character where they part is lit, and
 * the text slides so that it can be seen. */
static void draw_side(Pen *pen, const char *label, const char *text, int col, bool spaces, Style st)
{
    if (pen->y > pen->last) {
        return;
    }
    const int width = panel_text_w(pen->g) - 9;
    grid_print_n(pen->g, panel_x(pen->g) + 2, pen->y, label, 8, pen_ink(PAL_DIM));
    int skip = col >= width ? col - width / 2 : 0;
    uint32_t cp;
    size_t used;
    int i = 0;
    for (; (used = utf8_decode(text, &cp)) > 0; text += used, i++) {
        if (i >= skip && i - skip < width) {
            Style here = i == col ? style_of(PAL_BG, PAL_AMBER, ATTR_NONE) : st;
            grid_put(pen->g, panel_x(pen->g) + 2 + 9 + i - skip, pen->y, cp == ' ' && spaces ? 0xB7 : cp, here);
        }
    }
    if (col >= i && col - skip < width) { /* they part where this one ends */
        grid_put(pen->g, panel_x(pen->g) + 2 + 9 + i - skip, pen->y, ' ', style_of(PAL_BG, PAL_AMBER, ATTR_NONE));
    }
    pen->y++;
}

static void draw_diff(Pen *pen, const Mission *m, const MissionReport *rep)
{
    const OutputDiff *d = &rep->diff;
    char line[240];
    char in[200];
    mission_input_text(m, &rep->input, in, sizeof in);
    if (in[0] != 0) {
        snprintf(line, sizeof line, tr(m->function != NULL ? S_MI_CALL : S_MI_INPUTS), in);
        pen_text(pen, 3, line, PAL_PHOSPHOR);
    }
    snprintf(line, sizeof line, tr(S_DF_LINE), d->line);
    pen_text(pen, 1, line, PAL_PHOSPHOR);
    bool spaces = d->kind == DIFF_SPACES || m->drawing;
    draw_side(pen, tr(S_DF_WANT), d->want_ended ? tr(S_DF_EXTRA_LINE) : d->want, d->want_ended ? -1 : d->want_col,
              spaces && !d->want_ended, pen_ink(PAL_SIGNAL));
    draw_side(pen, tr(S_DF_GOT), d->got_ended ? tr(S_DF_NO_LINE) : d->got, d->got_ended ? -1 : d->got_col,
              spaces && !d->got_ended, pen_ink(PAL_FAULT));
    if (d->kind == DIFF_VALUES) {
        const Teaching *t = teaching_for(m);
        if (t != NULL && t->explain != NULL) {
            char why[300];
            t->explain(&rep->input, why, sizeof why);
            snprintf(line, sizeof line, tr(S_MI_PAPER), why);
            pen_text(pen, 4, line, PAL_PHOSPHOR);
        }
    } else {
        pen_text(pen, 2, tr(d->kind == DIFF_SPACES ? S_DF_SPACES : S_DF_TEXT), PAL_AMBER);
    }
}

static void draw_feedback(Pen *pen, const Mission *m, const MissionReport *rep)
{
    draw_verdict(pen, rep);
    if (rep->status == MISSION_WRONG_OUTPUT || rep->status == MISSION_FORMAT) {
        draw_diff(pen, m, rep);
        return;
    }
    bool passed = rep->status == MISSION_PASSED;
    bool stopped = rep->status == MISSION_VM_ERROR || rep->status == MISSION_LEAKED;
    pen_text(pen, 8, rep->feedback, passed ? PAL_SIGNAL : stopped ? PAL_FAULT : PAL_AMBER);
    const char *lesson = mission_fault_lesson(rep);
    if (lesson != NULL && !passed) {
        pen_text(pen, 5, lesson, PAL_AMBER);
    }
    if (passed && farm_yield(rep->steps, m->par) < farm_yield(0, m->par)) {
        char line[200];
        snprintf(line, sizeof line, tr(S_MI_ROOM), m->par);
        pen_text(pen, 3, line, PAL_PHOSPHOR);
    }
}

static const char *now_text(const PanelData *d, int i, char *out, size_t size)
{
    snprintf(out, size, "%s%s%s", i == 0 ? tr(S_NW_TITLE) : "", i == 0 ? ": " : "", d->now[i].text);
    return out;
}

static int now_rows(const Pen *pen, const PanelData *d, int count)
{
    char text[sizeof d->now[0].text + 16];
    int rows = 0;
    for (int i = 0; i < count; i++) {
        rows += grid_print_wrapped(NULL, 0, 0, panel_text_w(pen->g), 100, now_text(d, i, text, sizeof text), pen_ink(PAL_SIGNAL));
    }
    return rows;
}

/* What to do now, from the text and the last run. What a run just showed
 * is told in full below, and then this says nothing. The reasons come last,
 * and give way to the idea of a mission not yet run, if it fits by that. */
static void draw_now(Pen *pen, const PanelData *d)
{
    if ((d->report != NULL && !d->old_report) || d->now_count == 0) {
        return;
    }
    char text[sizeof d->now[0].text + 16];
    int count = d->now_count;
    bool tight = false;
    if (d->report == NULL && d->catalog_idx < 0) {
        const char *idea = teaching_of(d->mission)->lesson[i18n_lang()];
        const int room = pen->last - pen->y - 1 - grid_print_wrapped(NULL, 0, 0, panel_text_w(pen->g), 100, idea, pen_ink(PAL_SIGNAL));
        while (count > 1 && now_rows(pen, d, count) > room && now_rows(pen, d, 1) <= room) {
            count--;
        }
        tight = now_rows(pen, d, count) >= room;
    }
    pen->y += tight ? 0 : 1;
    for (int i = 0; i < count; i++) {
        pen_text(pen, 6, now_text(d, i, text, sizeof text), now_color(d->now[i].kind));
    }
}

/* Help that grows: a question, then what is happening or the strategy,
 * then the steps. The rest of the ladder waits in F12. A mistake R-07 recognizes gets words of its own.
 * Returns true when the hint had to take the footer's rows. */
static bool draw_help(Pen *pen, const PanelData *d)
{
    static const StrId questions[] = {
        [MISTAKE_SYNTAX] = S_ASK_SYNTAX, [MISTAKE_LOGIC] = S_ASK_LOGIC,     [MISTAKE_FORMAT] = S_ASK_FORMAT,
        [MISTAKE_MEMORY] = S_ASK_MEMORY, [MISTAKE_ENDLESS] = S_ASK_ENDLESS, [MISTAKE_RUNTIME] = S_ASK_RUNTIME,
    };
    char text[LADDER_TEXT];
    char line[LADDER_TEXT + 40];
    Lang lang = i18n_lang();
    HelpLevel level = level_help(level_now(), brain_help(d->brain, d->mission));
    const Slip *slip = d->report != NULL ? d->report->slip : NULL;
    Mistake kind = d->report != NULL ? mission_mistake(d->report) : MISTAKE_NONE;
    if (level == HELP_HINT || (level == HELP_TELL && slip == NULL)) {
        ladder_text((Subject){ACTIVITY_MISSION, d->mission}, level == HELP_HINT ? HINT_PSEUDOCODE : HINT_STRATEGY, text, sizeof text);
        snprintf(line, sizeof line, tr(S_STUDIO_HINT), text);
    } else if (level == HELP_TELL) {
        snprintf(line, sizeof line, "%s", slip->tell[lang]);
    } else if (level == HELP_QUESTION && kind != MISTAKE_NONE && kind != MISTAKE_GOAL) {
        snprintf(line, sizeof line, tr(S_ASK), slip != NULL ? slip->ask[lang] : tr(questions[kind]));
    } else {
        return false;
    }
    /* Reserve the full question, explanation or hint. Reclaim the footer
     * first and only then the last lines of a long diagnostic. */
    int tw = panel_text_w(pen->g);
    int rows = grid_print_slice(NULL, 0, 0, tw, 0, 100, line, pen_ink(PAL_SIGNAL));
    bool took = rows > pen->last - pen->y + 1;
    if (took) {
        pen->last = pen->g->rows - 5;
        pen->y = pen->last - rows + 1;
        grid_fill(pen->g, panel_x(pen->g) + 2, pen->y, tw, rows, ' ', pen_ink(PAL_SIGNAL));
    }
    pen_text(pen, rows, line, PAL_SIGNAL);
    return took;
}

/* Before the first run there is room for the idea itself; otherwise, for
 * the key that explains. */
static void draw_explanation(Pen *pen, const PanelData *d)
{
    const MissionReport *rep = d->report;
    if (rep == NULL && pen_section(pen, tr(S_LS_IDEA), teaching_of(d->mission)->lesson[i18n_lang()], PAL_PHOSPHOR)) {
        return;
    }
    StrId key = rep == NULL ? S_LS_KEY_IDEA : rep->status == MISSION_PASSED ? S_LS_KEY_WHY : S_LS_KEY_PAPER;
    pen_text(pen, 1, tr(key), PAL_DIM);
}

static void draw_warnings(Pen *pen, const VmResult *vm)
{
    if (vm->warning_count == 0) {
        return;
    }
    char line[VM_MSG_BYTES + 96];
    pen_text(pen, 1, tr(S_STUDIO_WARNINGS), PAL_DIM);
    vm_format_warning(&vm->warnings[0], "missao.c", line, sizeof line);
    pen_text(pen, 3, line, PAL_AMBER);
    if (vm->warning_count > 1) {
        snprintf(line, sizeof line, tr(S_STUDIO_MORE_WARNINGS), vm->warning_count - 1);
        pen_text(pen, 1, line, PAL_DIM);
    }
}

static void draw_footer(Grid *g, const PanelData *d)
{
    int y = last_row(g) + 1;
    char line[160];
    memory_line(d->report, d->step, line, sizeof line);
    const VmSnapshot *snap = memory_snapshot(d->report, d->step);
    int tw = panel_text_w(g);
    grid_print_n(g, panel_x(g) + 2, y, line, tw, pen_ink(snap != NULL ? PAL_SIGNAL : PAL_DIM));
    if (snap != NULL) {
        line[0] = 0;
        for (int i = 0; i < snap->var_count; i++) {
            char item[48];
            snprintf(item, sizeof item, "%s=%d ", snap->names[i], (int)snap->values[i]);
            strncat(line, item, sizeof line - strlen(line) - 1);
        }
        bool any = snap->var_count > 0;
        grid_print_n(g, panel_x(g) + 2, y + 1, any ? line : tr(S_MEM_NONE), tw, pen_ink(any ? PAL_PHOSPHOR : PAL_DIM));
    }
    snprintf(line, sizeof line, tr(S_FARM_LINE), d->farm->units, farm_auto_rate(d->farm));
    grid_print_n(g, panel_x(g) + 2, y + 3, line, tw, pen_ink(PAL_SIGNAL));
}

/* Only the hints asked for, in F12. */
static void draw_problem_hint(Pen *pen, const PanelData *d)
{
    const Subject problem = {ACTIVITY_PROBLEM, d->catalog_idx};
    const HintLevel seen = ladder_seen(problem);
    char text[LADDER_TEXT], heading[80];
    if (d->report != NULL && d->report->status == MISSION_PASSED) {
        return;
    }
    if (seen == HINT_OFF) {
        pen_text(pen, 2, tr(S_MN_ASK), PAL_DIM);
        return;
    }
    ladder_text(problem, seen, text, sizeof text);
    snprintf(heading, sizeof heading, tr(S_CAT_HINT_HDR), (int)seen, (int)HINT_PARTIAL, ladder_name(seen));
    pen_section(pen, heading, text, PAL_NOTE);
}

static void draw_problem(Pen *pen, const PanelData *d)
{
    Grid *g = pen->g;
    const Lang lang = i18n_lang();
    char line[400];
    const CatalogProblem *cp = catalog_at(d->catalog_idx);
    const Mission *m = &cp->mission;
    grid_window(g, panel_x(g), STUDIO_Y, studio_panel_w(g), studio_height(g), tr(S_CAT_ACH_WIN), BOX_SINGLE, pen_ink(PAL_AMBER));
    pen_text(pen, 1, m->title[lang], PAL_SIGNAL);
    snprintf(line, sizeof line, "%s \xc2\xb7 %s \xc2\xb7 Par %d",
             catalog_diff_name(cp->diff, lang), cp->complexity, m->par);
    pen_text(pen, 1, line, PAL_AMBER);
    catalog_format_tags(cp->tags, lang, line, sizeof line);
    pen_text(pen, 1, line, PAL_NOTE);
    pen_text(pen, 9, m->brief[lang], PAL_PHOSPHOR);
    pen_text(pen, 2, cp->example[lang], PAL_DIM);
    draw_now(pen, d);
    if (d->report != NULL) {
        if (d->old_report) {
            pen_text(pen, 1, tr(S_STUDIO_OLD_REPORT), PAL_DIM);
        } else {
            pen->y++;
        }
        draw_feedback(pen, m, d->report);
        draw_warnings(pen, &d->report->vm);
    }
    draw_problem_hint(pen, d);
    if (d->report != NULL && d->report->vm.output[0] != 0) {
        pen_text(pen, 1, tr(S_WIN_OUTPUT), PAL_DIM);
        raw_lines(pen, 4, d->report->vm.output, pen_ink(PAL_SIGNAL));
    }
    draw_footer(g, d);
}

void panel_draw(Grid *g, const PanelData *d)
{
    Lang lang = i18n_lang();
    char line[400];
    Pen pen = {g, STUDIO_Y + 1, last_row(g)};
    if (d->catalog_idx >= 0) {
        draw_problem(&pen, d);
        return;
    }
    const Mission *m = mission_at(d->mission);
    int stage = trail_of(STAGE_MISSION, d->mission);
    grid_window(g, panel_x(g), STUDIO_Y, studio_panel_w(g), studio_height(g), tr(S_WIN_MISSION), BOX_SINGLE, pen_ink(PAL_PHOSPHOR));
    pen_text(&pen, 1, m->title[lang], PAL_SIGNAL);
    snprintf(line, sizeof line, tr(S_STUDIO_ACT), m->act, tr(concept_name(m->concept)), stage + 1, trail_count());
    pen_text(&pen, 1, line, PAL_DIM);
    snprintf(line, sizeof line, tr(S_STUDIO_IDEA), trail_idea(stage));
    pen_text(&pen, 1, line, PAL_AMBER);
    pen_text(&pen, 9, m->brief[lang], PAL_PHOSPHOR);
    draw_now(&pen, d);
    if (d->report != NULL) {
        if (d->old_report) {
            pen_text(&pen, 1, tr(S_STUDIO_OLD_REPORT), PAL_DIM);
        } else {
            pen.y++;
        }
        draw_feedback(&pen, m, d->report);
        draw_warnings(&pen, &d->report->vm);
        if (d->report->status == MISSION_PASSED && !d->touring) {
            if (stage + 1 < trail_count()) {
                Stage next = trail_at(stage + 1);
                snprintf(line, sizeof line, tr(next.kind == STAGE_FIELD ? S_STUDIO_NEXT_FIELD : S_STUDIO_NEXT), next.title[lang]);
            } else {
                snprintf(line, sizeof line, "%s", tr(S_KN_NEXT));
            }
            pen_text(&pen, 3, line, PAL_AMBER);
        }
    }
    bool footer_gone = draw_help(&pen, d);
    draw_explanation(&pen, d);
    if (d->report != NULL && d->report->vm.output[0] != 0) {
        pen_text(&pen, 1, tr(S_WIN_OUTPUT), PAL_DIM);
        raw_lines(&pen, 4, d->report->vm.output, pen_ink(PAL_SIGNAL));
    }
    if (!footer_gone) {
        draw_footer(g, d);
    }
}
