#include <stdio.h>
#include <string.h>

#include "core/trail.h"
#include "scenes/studio/views.h"
#include "term/utf8.h"

enum { TEXT_X = PANEL_X + 2, TEXT_W = PANEL_W - 4, FOOTER_H = 4, LAST_ROW = STUDIO_Y + STUDIO_H - 2 - FOOTER_H };

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

/* Writes sections down the panel and never past the footer. */
typedef struct {
    Grid *g;
    int y;
} Pen;

static void section(Pen *pen, int max_lines, const char *text, Style st)
{
    int room = LAST_ROW - pen->y + 1;
    if (room > 0) {
        pen->y += grid_print_wrapped(pen->g, TEXT_X, pen->y, TEXT_W, max_lines < room ? max_lines : room, text, st);
    }
}

/* Text as the program printed it, spaces kept. */
static void raw_lines(Pen *pen, int max_lines, const char *s, Style st)
{
    for (int i = 0; i < max_lines && *s != 0 && pen->y <= LAST_ROW; i++) {
        size_t len = strcspn(s, "\n");
        char line[160];
        snprintf(line, sizeof line, "%.*s", (int)(len < sizeof line ? len : sizeof line - 1), s);
        grid_print_n(pen->g, TEXT_X, pen->y++, line, TEXT_W, st);
        s += len + (s[len] == '\n');
    }
}

static const char *fault_lesson(VmFault fault)
{
    static const StrId ids[FAULT_COUNT] = {
        [FAULT_NULL] = S_FAULT_NULL,
        [FAULT_OUT_OF_BOUNDS] = S_FAULT_OUT_OF_BOUNDS,
        [FAULT_DEAD_FRAME] = S_FAULT_DEAD_FRAME,
        [FAULT_FREED] = S_FAULT_FREED,
        [FAULT_DOUBLE_FREE] = S_FAULT_DOUBLE_FREE,
        [FAULT_BAD_FREE] = S_FAULT_BAD_FREE,
        [FAULT_UNWRITTEN] = S_FAULT_UNWRITTEN,
        [FAULT_WILD] = S_FAULT_WILD,
        [FAULT_LEAK] = S_FAULT_LEAK,
    };
    return fault == FAULT_NONE ? NULL : tr(ids[fault]);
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
    section(pen, 1, line, ink(kind == MISTAKE_FORMAT || kind == MISTAKE_GOAL ? PAL_AMBER : PAL_FAULT));
}

/* One side of the comparison. The character where they part is lit, and
 * the text slides so that it can be seen. */
static void draw_side(Pen *pen, const char *label, const char *text, int col, bool spaces, Style st)
{
    if (pen->y > LAST_ROW) {
        return;
    }
    const int width = TEXT_W - 9;
    grid_print_n(pen->g, TEXT_X, pen->y, label, 8, ink(PAL_DIM));
    int skip = col >= width ? col - width / 2 : 0;
    uint32_t cp;
    size_t used;
    int i = 0;
    for (; (used = utf8_decode(text, &cp)) > 0; text += used, i++) {
        if (i >= skip && i - skip < width) {
            Style here = i == col ? style_of(PAL_BG, PAL_AMBER, ATTR_NONE) : st;
            grid_put(pen->g, TEXT_X + 9 + i - skip, pen->y, cp == ' ' && spaces ? 0xB7 : cp, here);
        }
    }
    if (col >= i && col - skip < width) { /* they part where this one ends */
        grid_put(pen->g, TEXT_X + 9 + i - skip, pen->y, ' ', style_of(PAL_BG, PAL_AMBER, ATTR_NONE));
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
        section(pen, 3, line, ink(PAL_PHOSPHOR));
    }
    snprintf(line, sizeof line, tr(S_DF_LINE), d->line);
    section(pen, 1, line, ink(PAL_PHOSPHOR));
    bool spaces = d->kind == DIFF_SPACES;
    draw_side(pen, tr(S_DF_WANT), d->want_ended ? tr(S_DF_EXTRA_LINE) : d->want, d->want_ended ? -1 : d->want_col,
              spaces, ink(PAL_SIGNAL));
    draw_side(pen, tr(S_DF_GOT), d->got_ended ? tr(S_DF_NO_LINE) : d->got, d->got_ended ? -1 : d->got_col, spaces,
              ink(PAL_FAULT));
    if (d->kind != DIFF_VALUES) {
        section(pen, 2, tr(spaces ? S_DF_SPACES : S_DF_TEXT), ink(PAL_AMBER));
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
    section(pen, 8, rep->feedback, ink(passed ? PAL_SIGNAL : stopped ? PAL_FAULT : PAL_AMBER));
    const char *lesson = fault_lesson(rep->status == MISSION_LEAKED ? FAULT_LEAK : rep->vm.diag.fault);
    if (lesson != NULL && !passed) {
        section(pen, 5, lesson, ink(PAL_AMBER));
    }
    if (passed && farm_yield(rep->steps, m->par) < farm_yield(0, m->par)) {
        char line[200];
        snprintf(line, sizeof line, tr(S_MI_ROOM), m->par);
        section(pen, 3, line, ink(PAL_PHOSPHOR));
    }
}

/* Help that grows: a question first, the mission's hint later. */
static void draw_help(Pen *pen, const PanelData *d)
{
    static const StrId questions[] = {
        [MISTAKE_SYNTAX] = S_ASK_SYNTAX, [MISTAKE_LOGIC] = S_ASK_LOGIC,     [MISTAKE_FORMAT] = S_ASK_FORMAT,
        [MISTAKE_MEMORY] = S_ASK_MEMORY, [MISTAKE_ENDLESS] = S_ASK_ENDLESS, [MISTAKE_RUNTIME] = S_ASK_RUNTIME,
    };
    char line[400];
    HelpLevel level = brain_help(d->brain, d->mission);
    Mistake kind = d->report != NULL ? mission_mistake(d->report) : MISTAKE_NONE;
    if (level == HELP_HINT) {
        snprintf(line, sizeof line, tr(S_STUDIO_HINT), mission_at(d->mission)->hint[i18n_lang()]);
        section(pen, 5, line, ink(PAL_SIGNAL));
    } else if (level == HELP_QUESTION && kind != MISTAKE_NONE && kind != MISTAKE_GOAL) {
        snprintf(line, sizeof line, tr(S_ASK), tr(questions[kind]));
        section(pen, 4, line, ink(PAL_SIGNAL));
    }
}

static void draw_warnings(Pen *pen, const VmResult *vm)
{
    if (vm->warning_count == 0) {
        return;
    }
    char line[VM_MSG_BYTES + 96];
    section(pen, 1, tr(S_STUDIO_WARNINGS), ink(PAL_DIM));
    vm_format_warning(&vm->warnings[0], "missao.c", line, sizeof line);
    section(pen, 3, line, ink(PAL_AMBER));
    if (vm->warning_count > 1) {
        snprintf(line, sizeof line, tr(S_STUDIO_MORE_WARNINGS), vm->warning_count - 1);
        section(pen, 1, line, ink(PAL_DIM));
    }
}

static void draw_footer(Grid *g, const PanelData *d)
{
    int y = LAST_ROW + 1;
    char line[160];
    memory_line(d->report, d->step, line, sizeof line);
    const VmSnapshot *snap = memory_snapshot(d->report, d->step);
    grid_print_n(g, TEXT_X, y, line, TEXT_W, ink(snap != NULL ? PAL_SIGNAL : PAL_DIM));
    if (snap != NULL) {
        line[0] = 0;
        for (int i = 0; i < snap->var_count; i++) {
            char item[48];
            snprintf(item, sizeof item, "%s=%d ", snap->names[i], (int)snap->values[i]);
            strncat(line, item, sizeof line - strlen(line) - 1);
        }
        bool any = snap->var_count > 0;
        grid_print_n(g, TEXT_X, y + 1, any ? line : tr(S_MEM_NONE), TEXT_W, ink(any ? PAL_PHOSPHOR : PAL_DIM));
    }
    snprintf(line, sizeof line, tr(S_FARM_LINE), d->farm->units, farm_auto_rate(d->farm));
    grid_print_n(g, TEXT_X, y + 3, line, TEXT_W, ink(PAL_SIGNAL));
}

void panel_draw(Grid *g, const PanelData *d)
{
    const Mission *m = mission_at(d->mission);
    Lang lang = i18n_lang();
    char line[400];
    int stage = trail_of(STAGE_MISSION, d->mission);
    Pen pen = {g, STUDIO_Y + 1};
    grid_window(g, PANEL_X, STUDIO_Y, PANEL_W, STUDIO_H, tr(S_WIN_MISSION), BOX_SINGLE, ink(PAL_PHOSPHOR));
    section(&pen, 1, m->title[lang], ink(PAL_SIGNAL));
    snprintf(line, sizeof line, tr(S_STUDIO_ACT), m->act, tr(concept_name(m->concept)), stage + 1, trail_count());
    section(&pen, 1, line, ink(PAL_DIM));
    snprintf(line, sizeof line, tr(S_STUDIO_IDEA), trail_idea(stage));
    section(&pen, 1, line, ink(PAL_AMBER));
    section(&pen, 9, m->brief[lang], ink(PAL_PHOSPHOR));
    if (d->report != NULL) {
        if (d->old_report) {
            section(&pen, 1, tr(S_STUDIO_OLD_REPORT), ink(PAL_DIM));
        } else {
            pen.y++;
        }
        draw_feedback(&pen, m, d->report);
        draw_warnings(&pen, &d->report->vm);
        if (d->report->status == MISSION_PASSED) {
            Stage next = trail_at(stage + 1); /* the trail ends in the Arena, not here */
            snprintf(line, sizeof line, tr(next.kind == STAGE_FIELD ? S_STUDIO_NEXT_FIELD : S_STUDIO_NEXT), next.title[lang]);
            section(&pen, 3, line, ink(PAL_AMBER));
        }
    }
    draw_help(&pen, d);
    if (d->report != NULL && d->report->vm.output[0] != 0) {
        section(&pen, 1, tr(S_WIN_OUTPUT), ink(PAL_DIM));
        raw_lines(&pen, 4, d->report->vm.output, ink(PAL_SIGNAL));
    }
    draw_footer(g, d);
}
