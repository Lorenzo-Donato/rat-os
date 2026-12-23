/* The panels beside the code: the heap in numbers, the memory in a
 * picture, and what each line did to the heap. */
#include <stdio.h>
#include <string.h>

#include "scenes/memories/state.h"
#include "scenes/snapshot_view.h"

static const VmSnapshot *now_shown(void)
{
    const MemoriesView *v = &memories_view;
    return memory_snapshot(v->has_report ? &v->report : NULL, v->step);
}

/* Why there is nothing to show, or false. */
static bool draw_nothing(Grid *g, int x, int y, int w, int h)
{
    const MemoriesView *v = &memories_view;
    StrId why = S_COUNT;
    if (!memories_may_look()) {
        why = S_MR_HEAP_HIDDEN;
    } else if (!v->has_report || now_shown() == NULL) {
        why = S_MR_HEAP_EMPTY;
    } else if (v->edited) {
        why = S_MR_OLD;
    }
    if (why == S_COUNT) {
        return false;
    }
    char text[200];
    i18n_key_names(tr(why), text, sizeof text);
    grid_print_wrapped(g, x + 2, y + 1, w - 4, h - 2, text, memories_ink(PAL_DIM));
    return true;
}

static void figure(Grid *g, int x, int y, int w, StrId name, const char *value, PaletteIndex color)
{
    grid_print_n(g, x, y, tr(name), 10, memories_ink(PAL_PHOSPHOR));
    grid_print_n(g, x + 10, y, value, w - 10, memories_ink(color));
}

void inspector_draw_heap(Grid *g, int x, int y, int w, int h)
{
    const MemoriesView *v = &memories_view;
    grid_window(g, x, y, w, h, tr(S_MR_WIN_HEAP), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    if (draw_nothing(g, x, y, w, h)) {
        return;
    }
    const VmSnapshot *s = now_shown();
    const int half = (w - 4) / 2;
    const int left = x + 2, right = x + 2 + half;
    const int errors = v->report.vm.ok && v->report.vm.leaked_blocks == 0 ? 0 : 1;
    const bool at_end = v->step == memories_last_step();
    char value[32];
    snprintf(value, sizeof value, "%d B", s->heap_bytes);
    figure(g, left, y + 1, half, S_MR_ALLOCATED, value, PAL_AMBER);
    snprintf(value, sizeof value, "%d", s->heap_blocks);
    figure(g, left, y + 2, half, S_MR_BLOCKS, value, PAL_AMBER);
    snprintf(value, sizeof value, "%d", at_end ? errors : 0);
    figure(g, left, y + 3, half, S_MR_ERRORS, value, at_end && errors > 0 ? PAL_FAULT : PAL_SIGNAL);
    const bool asked = memories_open_one()->ask == ASK_PEAK_BYTES && v->verdict != VERDICT_DONE;
    snprintf(value, sizeof value, "%d B", v->report.vm.peak_heap_bytes);
    figure(g, right, y + 1, half, S_MR_PEAK, asked ? "?" : value, PAL_SIGNAL);
    snprintf(value, sizeof value, "%d", v->report.vm.heap_requests);
    figure(g, right, y + 2, half, S_MR_REQUESTS, value, PAL_SIGNAL);
    if (at_end) {
        snprintf(value, sizeof value, "%s", tr(S_MR_END));
    } else {
        snprintf(value, sizeof value, "%d/%d", v->step + 1, v->report.vm.trace_count);
    }
    figure(g, right, y + 3, half, S_MR_STEP, value, PAL_SIGNAL);
}

void inspector_draw_memory(Grid *g, int x, int y, int w, int h)
{
    const MemoriesView *v = &memories_view;
    grid_window(g, x, y, w, h, tr(S_MR_WIN_MEMORY), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    if (draw_nothing(g, x, y, w, h)) {
        return;
    }
    char inputs[200];
    mission_input_text(&memories_open_one()->mission, &v->report.input, inputs, sizeof inputs);
    snapshot_view_draw(g, (SnapshotBox){x + 2, y + 1, w - 4, h - 2}, &v->report, v->step, inputs);
}

/* --- debugger ------------------------------------------------------------------------ */

/* "main > soltar": the calls, from the outermost. */
static void calls_text(const VmSnapshot *s, char *out, size_t size)
{
    const int named = s->depth < VM_TRACE_FRAMES ? s->depth : VM_TRACE_FRAMES;
    size_t used = 0;
    out[0] = 0;
    for (int i = named - 1; i >= 0 && used < size; i--) {
        used += (size_t)snprintf(out + used, size - used, "%s%s", s->frames[i], i > 0 ? " > " : "");
    }
}

/* "n=4", or "p=0x8000" for what holds an address. */
static int variable_text(const VmSnapshot *s, int i, char *out, size_t size)
{
    bool address = false;
    for (int k = s->object_count - 1; k >= 0 && !address; k--) {
        address = s->objects[k].pointers && strcmp(s->objects[k].name, s->names[i]) == 0;
    }
    if (address && s->values[i] == 0) {
        return snprintf(out, size, "%s=NULL ", s->names[i]);
    }
    return address ? snprintf(out, size, "%s=0x%X ", s->names[i], (unsigned)s->values[i])
                   : snprintf(out, size, "%s=%d ", s->names[i], (int)s->values[i]);
}

static int draw_variables(Grid *g, int x, int y, int w, int last, const VmSnapshot *s)
{
    grid_print_n(g, x, y++, tr(S_MR_VARIABLES), w, memories_ink(PAL_DIM));
    if (s->var_count == 0) {
        grid_print_n(g, x, y++, tr(S_MEM_NONE), w, memories_ink(PAL_DIM));
        return y;
    }
    char line[VM_TRACE_VARS * (VM_NAME_BYTES + 16)] = "";
    size_t used = 0;
    for (int i = 0; i < s->var_count && used < sizeof line; i++) {
        used += (size_t)variable_text(s, i, line + used, sizeof line - used);
    }
    return y + grid_print_wrapped(g, x, y, w, last - y + 1, line, memories_ink(PAL_SIGNAL));
}

static void draw_event(Grid *g, int x, int y, int w, const HeapEvent *e, bool chosen, bool past)
{
    char line[96];
    if (e->blocks == 0) {
        snprintf(line, sizeof line, tr(S_MR_EVENT_MOVE), e->line, e->bytes, e->after);
    } else {
        snprintf(line, sizeof line, tr(S_MR_EVENT), e->line, e->bytes, e->blocks, e->after);
    }
    const PaletteIndex color = !past ? PAL_DIM : e->bytes > 0 ? PAL_AMBER : PAL_SIGNAL;
    const Style ink = chosen ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : memories_ink(color);
    grid_hline(g, x, y, w, ' ', ink);
    grid_print_n(g, x, y, line, w, ink);
}

void inspector_draw_debug(Grid *g, int x, int y, int w, int h)
{
    enum { VARIABLES_H = 5 };
    const MemoriesView *v = &memories_view;
    grid_window(g, x, y, w, h, tr(S_MR_WIN_DEBUG), BOX_SINGLE, memories_ink(PAL_PHOSPHOR));
    if (draw_nothing(g, x, y, w, h)) {
        return;
    }
    const VmSnapshot *s = now_shown();
    const int tx = x + 2, tw = w - 4;
    const int bottom = y + h - 2;
    char calls[160];
    char line[200];
    int row = y + 1;
    memory_line(&v->report, v->step, line, sizeof line);
    row += grid_print_wrapped(g, tx, row, tw, 3, line, memories_ink(PAL_SIGNAL));
    calls_text(s, calls, sizeof calls);
    snprintf(line, sizeof line, tr(S_MR_CALLS), calls);
    row += grid_print_wrapped(g, tx, row, tw, 2, line, memories_ink(PAL_PHOSPHOR)) + 1;
    if (v->event_count == 0) {
        grid_print_n(g, tx, row, tr(S_MR_NO_CHANGES), tw, memories_ink(PAL_DIM));
    } else {
        snprintf(line, sizeof line, tr(S_MR_EVENTS), v->event_count);
        grid_print_n(g, tx, row++, line, tw, memories_ink(PAL_DIM));
        const int at = heap_ledger_at(v->events, v->event_count, v->step);
        const int rows = bottom - VARIABLES_H - row > 1 ? bottom - VARIABLES_H - row : 1;
        int first = at - rows / 2;
        first = first > v->event_count - rows ? v->event_count - rows : first;
        first = first < 0 ? 0 : first;
        for (int i = first; i < v->event_count && i < first + rows; i++) {
            draw_event(g, tx, row++, tw, &v->events[i], i == at, i <= at);
        }
    }
    draw_variables(g, tx, bottom - VARIABLES_H + 1, tw, bottom, s);
}
