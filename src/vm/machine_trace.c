/* The machine: each step, the lines that ran and what the trace shows. */
#include <stdio.h>
#include <string.h>

#include "vm/machine_parts.h"
#include "vm/memory.h"
#include "vm/messages.h"

/* Says, once per line, that a signed operation overflowed. In C that is
 * undefined behavior; the RatVM wraps on purpose, so this is a warning
 * and not an error. */
void vm_warn_overflow(const Node *n)
{
    const char *text = vm_text("estouro de int com sinal: em C isto é indefinido; a RatVM dá a volta em 32 bits");
    for (int i = 0; i < vm_prog.warning_count; i++) {
        if (vm_prog.warnings[i].line == n->line && strcmp(vm_prog.warnings[i].msg, text) == 0) {
            return;
        }
    }
    if (vm_prog.warning_count >= VM_MAX_WARNINGS) {
        return;
    }
    VmDiag *w = &vm_prog.warnings[vm_prog.warning_count++];
    snprintf(w->file, sizeof w->file, "%s", n->file >= 0 && n->file < vm_src.count ? vm_src.names[n->file] : "");
    w->line = n->line;
    w->col = n->col;
    snprintf(w->msg, sizeof w->msg, "%s", text);
}

void vm_host_fail(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (vm_host_call == NULL) {
        vm_vfail_in(-1, 0, 0, fmt, ap);
    }
    vm_vfail_in(vm_host_call->file, vm_host_call->line, vm_host_call->col, fmt, ap);
}

int vm_host_steps(void)
{
    return vm_steps;
}

int vm_host_line(void)
{
    return vm_host_call != NULL ? vm_host_call->line : 0;
}

int vm_host_file(void)
{
    return vm_host_call != NULL ? vm_host_call->file : -1;
}

/* --- trace -------------------------------------------------------------------- */

void vm_take_snapshot(VmSnapshot *snap)
{
    memset(snap, 0, sizeof *snap);
    if (vm_last_node != NULL) {
        snap->line = vm_last_node->line;
        snap->file = vm_last_node->file;
    }
    snap->step = vm_steps + 1;
    snap->depth = vm_call_depth;
    for (int i = 0; i < vm_call_depth && i < VM_TRACE_FRAMES; i++) {
        const char *name = vm_prog.funcs[vm_calls[vm_call_depth - 1 - i]].name;
        size_t len = strlen(name);
        memcpy(snap->frames[i], name, len < VM_LABEL_BYTES ? len : VM_LABEL_BYTES - 1);
    }
    mem_snapshot(snap);
}

VmCoverage *vm_coverage;

void vm_record_lines(VmCoverage *c)
{
    vm_coverage = c;
}

uint8_t *vm_host_called;

void vm_record_host(uint8_t *called)
{
    vm_host_called = called;
}

bool vm_line_ran(const VmCoverage *c, int file, int line)
{
    bool inside = file >= 0 && file < VM_COVER_FILES && line > 0 && line < VM_COVER_LINES;
    return inside && (c->ran[file][line / 8] >> (line % 8) & 1) != 0;
}

static void cover(const Node *n)
{
    if (n->file >= 0 && n->file < VM_COVER_FILES && n->line > 0 && n->line < VM_COVER_LINES) {
        vm_coverage->ran[n->file][n->line / 8] |= (uint8_t)(1 << (n->line % 8));
        uint16_t *taken = &vm_coverage->steps[n->file][n->line];
        *taken = (uint16_t)(*taken + (*taken < UINT16_MAX));
    }
}

int vm_line_turns(const VmCoverage *c, int file, int line)
{
    return vm_line_ran(c, file, line) ? c->turns[file][line] : 0;
}

void vm_host_memory(VmSnapshot *out)
{
    vm_take_snapshot(out);
}

void vm_tick(const Node *n)
{
    vm_last_node = n;
    if (vm_coverage != NULL) {
        cover(n);
    }
    if (vm_trace_count < VM_TRACE_HEAD) {
        vm_take_snapshot(&vm_trace[vm_trace_count++]);
    } else {
        /* Sample long loops without taking a full snapshot on every tick.
         * The clock is independent of the extra work charged by library calls. */
        if (vm_trace_skipped == 0) {
            vm_take_snapshot(&vm_trace[VM_TRACE_HEAD + vm_trace_next]);
            vm_trace_next = (vm_trace_next + 1) % VM_TRACE_TAIL;
            if (vm_trace_count < VM_TRACE_STEPS) vm_trace_count++;
            else vm_trace_truncated = true;
        } else {
            vm_trace_truncated = true;
        }
        vm_trace_skipped = (vm_trace_skipped + 1) % SAMPLE_PERIOD;
    }
    if (++vm_steps > vm_step_limit) {
        vm_src.phase = VM_ERR_STEPS;
        vm_fail_node(n, "o programa passou de %d passos sem terminar (laço sem fim, ou a mesma conta refeita muitas vezes?)", vm_step_limit);
    }
}
