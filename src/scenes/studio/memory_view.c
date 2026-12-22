#include <stdio.h>
#include <string.h>

#include "core/catalog.h"
#include "scenes/studio/views.h"

enum { BARS_H = 6 };

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

/* --- steps -------------------------------------------------------------------- */

int memory_steps(const MissionReport *report)
{
    if (report == NULL || report->vm.trace_count == 0) {
        return 0;
    }
    /* a program that ended well leaves nothing to see after its last step */
    bool left = report->vm.last.depth > 0 || report->vm.last.object_count > 0;
    return report->vm.trace_count + (left ? 1 : 0);
}

const VmSnapshot *memory_snapshot(const MissionReport *report, int step)
{
    if (step < 0 || step >= memory_steps(report)) {
        return NULL;
    }
    return step < report->vm.trace_count ? &report->vm.trace[step] : &report->vm.last;
}

void memory_line(const MissionReport *report, int step, char *out, size_t size)
{
    const VmSnapshot *snap = memory_snapshot(report, step);
    if (snap == NULL) {
        snprintf(out, size, "%s", tr(S_MEM_EMPTY));
    } else if (step == report->vm.trace_count) {
        snprintf(out, size, tr(S_MV_END), snap->line);
    } else if (report->vm.trace_truncated && step >= VM_TRACE_HEAD) {
        snprintf(out, size, tr(S_MV_SAMPLE), snap->step, snap->line);
    } else {
        snprintf(out, size, tr(S_MV_STEP), step + 1, report->vm.trace_count, snap->line);
    }
}

/* --- objects ------------------------------------------------------------------ */

static const VmObject *object_at(const VmSnapshot *s, int32_t addr)
{
    for (int i = 0; i < s->object_count; i++) {
        const VmObject *o = &s->objects[i];
        if (addr >= o->addr && addr <= o->addr + o->cells * o->unit) { /* one past the end counts */
            return o;
        }
    }
    return NULL;
}

/* "v[2]", "x", "0x8000[1]": what an address points to. */
static void target_text(const VmSnapshot *s, int32_t addr, char *out, size_t size)
{
    const VmObject *o = object_at(s, addr);
    if (addr == 0) {
        snprintf(out, size, "NULL");
        return;
    }
    if (o == NULL) {
        snprintf(out, size, "0x%X %s", (unsigned)addr, tr(S_MV_LOST));
        return;
    }
    char name[VM_LABEL_BYTES + 4];
    if (o->name[0] != 0) {
        snprintf(name, sizeof name, "%s", o->name);
    } else {
        snprintf(name, sizeof name, "0x%X", (unsigned)o->addr);
    }
    int index = (addr - o->addr) / o->unit;
    const char *freed = o->freed ? tr(S_MV_FREED) : "";
    if (o->cells == 1 && index == 0) {
        snprintf(out, size, "%s %s", name, freed);
    } else {
        snprintf(out, size, "%s[%d] %s", name, index, freed);
    }
}

/* True if a cell has another value than in the step before. */
static bool changed(const VmSnapshot *now, const VmSnapshot *before, const VmObject *o, int cell)
{
    if (before == NULL) {
        return false;
    }
    for (int i = 0; i < before->object_count; i++) {
        const VmObject *old = &before->objects[i];
        if (old->addr == o->addr && cell < old->shown) {
            return (o->real && before->reals[old->first + cell] != now->reals[o->first + cell]) ||
                   before->cells[old->first + cell] != now->cells[o->first + cell] ||
                   before->written[old->first + cell] != now->written[o->first + cell];
        }
    }
    return true; /* it did not exist */
}

/* A text reads as one: "rato" and the \0 that ends it. */
static void char_text(int32_t c, char *out, size_t size)
{
    if (c == 0 || c == '\n') {
        snprintf(out, size, c == 0 ? "\\0" : "\\n");
    } else {
        snprintf(out, size, "%c", c >= ' ' && c < 127 ? (int)c : '.');
    }
}

static void draw_object(Grid *g, const VmDiag *fault, int y, const VmSnapshot *s, const VmSnapshot *before, const VmObject *o)
{
    char text[80];
    snprintf(text, sizeof text, "%04X %s", (unsigned)o->addr, o->heap ? "" : o->name);
    bool failed = fault && fault->object_addr == o->addr;
    if (o->heap) snprintf(text, sizeof text, "%04X [%d]", (unsigned)o->addr, o->cells);
    grid_print_n(g, panel_x(g) + 2, y, text, 13, ink(failed ? PAL_FAULT : o->freed ? PAL_DIM : PAL_PHOSPHOR));
    int x = panel_x(g) + 16;
    int end = panel_x(g) + studio_panel_w(g) - 2;
    for (int i = 0; i < o->shown && x < end; i++) {
        int32_t v = s->cells[o->first + i];
        if (!s->written[o->first + i]) {
            snprintf(text, sizeof text, "? ");
        } else if (o->real) {
            snprintf(text, sizeof text, "%.7g ", s->reals[o->first + i]);
        } else if (o->pointers) {
            char target[60];
            target_text(s, v, target, sizeof target);
            snprintf(text, sizeof text, "\xe2\x86\x92 %s ", target);
        } else if (o->unit == 1 && o->cells > 1 && !o->unsigned_values) {
            char_text(v, text, sizeof text);
        } else if (o->unsigned_values) {
            snprintf(text, sizeof text, "%u ", (unsigned)v);
        } else {
            snprintf(text, sizeof text, "%d ", (int)v);
        }
        PaletteIndex color = o->freed ? PAL_DIM : changed(s, before, o, i) ? PAL_AMBER : PAL_SIGNAL;
        if (failed && fault->access_count == o->cells && fault->access_index == i) {
            color = PAL_FAULT;
            if (!s->written[o->first + i]) snprintf(text, sizeof text, "[?] ");
        }
        x += grid_print_n(g, x, y, text, end - x, ink(color));
    }
    if (o->freed) {
        grid_print_n(g, x, y, tr(S_MV_FREED), end - x, ink(PAL_FAULT));
    } else if (o->shown < o->cells && x < end) {
        grid_print_n(g, x, y, "...", end - x, ink(PAL_DIM));
    }
}

/* --- algorithm vision --------------------------------------------------------- */

/* The array worth drawing as bars: the longest one with numbers. */
static const VmObject *longest_array(const VmSnapshot *s)
{
    const VmObject *best = NULL;
    for (int i = 0; i < s->object_count; i++) {
        const VmObject *o = &s->objects[i];
        bool fits = o->shown >= 3 && o->unit == 4 && !o->real && !o->record && !o->pointers && !o->freed;
        if (fits && (best == NULL || o->shown > best->shown)) {
            best = o;
        }
    }
    return best;
}

static int64_t bar_value(const VmObject *o, int32_t value)
{
    return o->unsigned_values ? (int64_t)(uint32_t)value : value;
}

/* One bar per element, so a sort can be seen happening. */
static void draw_bars(Grid *g, int y, const VmSnapshot *s, const VmSnapshot *before, const VmObject *o)
{
    const int32_t *v = &s->cells[o->first];
    const bool *written = &s->written[o->first];
    int64_t min = 0; /* the scale always shows zero */
    int64_t max = 0;
    bool any = false;
    for (int i = 0; i < o->shown; i++) {
        if (written[i]) {
            int64_t value = bar_value(o, v[i]);
            min = value < min ? value : min;
            max = value > max ? value : max;
            any = true;
        }
    }
    if (!any) {
        return;
    }
    /* At least six units of range: with values 1 and 2 side by side, the
     * bars should differ by one step, not by the whole column. */
    int64_t span = max - min;
    if (span < BARS_H) {
        span = BARS_H;
    }
    int pw = studio_panel_w(g) - 4;
    int width = o->shown * 2 <= pw ? 2 : 1;
    for (int i = 0; i < o->shown && i * width < pw; i++) {
        if (!written[i]) {
            continue;
        }
        int height = 1 + (int)(((bar_value(o, v[i]) - min) * (BARS_H - 1) + span / 2) / span);
        height = height < 1 ? 1 : height > BARS_H ? BARS_H : height;
        Style st = ink(changed(s, before, o, i) ? PAL_AMBER : PAL_PHOSPHOR);
        for (int h = 0; h < height; h++) {
            grid_put(g, panel_x(g) + 2 + i * width, y + BARS_H - 1 - h, 0x2588, st);
        }
    }
}

/* --- view --------------------------------------------------------------------- */

static void frames_text(const VmSnapshot *s, char *out, size_t size)
{
    size_t used = (size_t)snprintf(out, size, "%s", tr(S_MV_STACK));
    int named = s->depth < VM_TRACE_FRAMES ? s->depth : VM_TRACE_FRAMES;
    for (int i = named - 1; i >= 0 && used < size; i--) {
        used += (size_t)snprintf(out + used, size - used, " %s%s", s->frames[i], i > 0 ? " >" : "");
    }
    if (s->depth > named && used < size) {
        snprintf(out + used, size - used, " (%d)", s->depth);
    }
}

static int draw_objects(Grid *g, const VmDiag *fault, int y, int last, const VmSnapshot *s, const VmSnapshot *before)
{
    bool in_heap = false;
    for (int i = 0; i < s->object_count && y <= last; i++) {
        const VmObject *o = &s->objects[i];
        if (o->heap && !in_heap) {
            in_heap = true;
            grid_print(g, panel_x(g) + 2, y++, tr(S_MV_HEAP), ink(PAL_DIM));
            if (y > last) {
                break;
            }
        }
        draw_object(g, fault, y++, s, before, o);
    }
    return y;
}

void memory_view_draw(Grid *g, const PanelData *d)
{
    int bottom = g->rows - 5;
    int pw = studio_panel_w(g);
    int w = pw - 4;
    grid_window(g, panel_x(g), STUDIO_Y, pw, studio_height(g), tr(S_WIN_MEMVIEW), BOX_SINGLE, ink(PAL_PHOSPHOR));
    const VmSnapshot *s = memory_snapshot(d->report, d->step);
    int y = STUDIO_Y + 1;
    if (s == NULL || d->old_report) {
        grid_print_wrapped(g, panel_x(g) + 2, y, w, 8, tr(d->old_report ? S_STUDIO_RUN_AGAIN : S_MV_EMPTY), ink(PAL_DIM));
        return;
    }
    char line[320];
    char inputs[240];
    memory_line(d->report, d->step, line, sizeof line);
    grid_print_n(g, panel_x(g) + 2, y++, line, w, ink(PAL_SIGNAL));
    const Mission *m = d->catalog_idx >= 0 ? &catalog_at(d->catalog_idx)->mission : mission_at(d->mission);
    mission_input_text(m, &d->report->input, inputs, sizeof inputs);
    if (inputs[0] != 0) {
        snprintf(line, sizeof line, tr(S_MV_INPUTS), inputs);
        y += grid_print_wrapped(g, panel_x(g) + 2, y, w, 2, line, ink(PAL_DIM));
    }
    frames_text(s, line, sizeof line);
    y += grid_print_wrapped(g, panel_x(g) + 2, y, w, 2, line, ink(PAL_PHOSPHOR)) + 1;

    const VmSnapshot *before = memory_snapshot(d->report, d->step - 1);
    const VmObject *bars = longest_array(s);
    const VmDiag *fault = s == &d->report->vm.last ? &d->report->vm.diag : NULL;
    if (fault && fault->object_addr) {
        snprintf(line, sizeof line, "%04X [%lld]  %s", (unsigned)fault->object_addr,
                 (long long)fault->access_index, tr(fault->fault == FAULT_UNWRITTEN ? S_MV_UNSET : S_MV_OUTSIDE));
        grid_print_n(g, panel_x(g) + 2, y++, line, w, ink(PAL_FAULT));
        if (fault->access_count > 0) {
            snprintf(line, sizeof line, tr(S_MV_RANGE), fault->access_count - 1);
            grid_print_n(g, panel_x(g) + 2, y++, line, w, ink(PAL_PHOSPHOR));
        }
    }
    draw_objects(g, fault, y, bars != NULL ? bottom - BARS_H - 1 : bottom, s, before);
    if (bars != NULL) {
        snprintf(line, sizeof line, "%s [0..%d]  %d x %d B", bars->heap ? tr(S_MV_HEAP) : bars->name,
                 bars->shown - 1, bars->cells, bars->unit);
        grid_print_n(g, panel_x(g) + 2, bottom - BARS_H, line, w, ink(PAL_DIM));
        draw_bars(g, bottom - BARS_H + 1, s, before, bars);
    }
}
