#include <stdio.h>
#include <string.h>

#include "core/trail.h"
#include "scenes/studio/views.h"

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

static void draw_feedback(Pen *pen, const MissionReport *rep)
{
    bool passed = rep->status == MISSION_PASSED;
    bool stopped = rep->status == MISSION_VM_ERROR || rep->status == MISSION_LEAKED;
    section(pen, 8, rep->feedback, ink(passed ? PAL_SIGNAL : stopped ? PAL_FAULT : PAL_AMBER));
    const char *lesson = fault_lesson(rep->status == MISSION_LEAKED ? FAULT_LEAK : rep->vm.diag.fault);
    if (lesson != NULL && !passed) {
        section(pen, 5, lesson, ink(PAL_AMBER));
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
        draw_feedback(&pen, d->report);
        draw_warnings(&pen, &d->report->vm);
        if (d->report->status == MISSION_PASSED) {
            Stage next = trail_at(stage + 1); /* the trail ends in the Arena, not here */
            snprintf(line, sizeof line, tr(next.kind == STAGE_FIELD ? S_STUDIO_NEXT_FIELD : S_STUDIO_NEXT), next.title[lang]);
            section(&pen, 3, line, ink(PAL_AMBER));
        }
    }
    if (brain_wants_hint(d->brain, d->mission)) {
        snprintf(line, sizeof line, tr(S_STUDIO_HINT), m->hint[lang]);
        section(&pen, 5, line, ink(PAL_SIGNAL));
    }
    if (d->report != NULL && d->report->vm.output[0] != 0) {
        section(&pen, 1, tr(S_WIN_OUTPUT), ink(PAL_DIM));
        raw_lines(&pen, 4, d->report->vm.output, ink(PAL_SIGNAL));
    }
    draw_footer(g, d);
}
