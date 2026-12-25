#include "core/mission.h"

#include <stdio.h>
#include <string.h>

#include "core/teaching.h"
#include "vm/messages.h"

/* --- inputs ------------------------------------------------------------------- */

typedef struct {
    const MissionInput *in;
    int next;
} Feed;

static int32_t host_ler(void *ctx, const int32_t *args, int argc)
{
    Feed *feed = ctx;
    (void)args;
    (void)argc;
    if (feed->next >= feed->in->count) {
        vm_host_fail("ler(): não há mais leituras (esta rodada tinha %d)", feed->in->count);
    }
    return feed->in->v[feed->next++];
}

static const VmHostFunc host_funcs[] = {{"ler", 0, false, host_ler}};

void mission_input_text(const Mission *m, const MissionInput *in, char *out, size_t size)
{
    size_t used = 0;
    out[0] = 0;
    if (in->count == 0) {
        return;
    }
    if (m->function != NULL) {
        used = (size_t)snprintf(out, size, "%s(", m->function);
    }
    for (int i = 0; i < in->count && used + 16 < size; i++) {
        used += (size_t)snprintf(out + used, size - used, "%s%d", i > 0 ? ", " : "", (int)in->v[i]);
    }
    if (m->function != NULL && used + 1 < size) {
        snprintf(out + used, size - used, ")");
    }
}

/* --- feedback ----------------------------------------------------------------- */

static void input_prefix(const Mission *m, const MissionReport *rep, char *out, size_t size)
{
    char in[200];
    mission_input_text(m, &rep->input, in, sizeof in);
    if (in[0] == 0) {
        out[0] = 0;
    } else {
        snprintf(out, size, tr(m->function != NULL ? S_MI_CALL : S_MI_INPUTS), in);
    }
}

static void explain_vm_error(const Mission *m, MissionReport *rep)
{
    char where[VM_MSG_BYTES + 96];
    char prefix[240] = "";
    vm_format_diag(&rep->vm.diag, "missao.c", where, sizeof where);
    if (rep->vm.diag.kind != VM_ERR_COMPILE) {
        input_prefix(m, rep, prefix, sizeof prefix);
    }
    rep->status = MISSION_VM_ERROR;
    snprintf(rep->feedback, sizeof rep->feedback, "%s%s\n%s", prefix, where, tr(S_MI_FIX));
}

static void explain_wrong_output(const Mission *m, MissionReport *rep)
{
    static const StrId why[] = {
        [DIFF_SPACES] = S_MI_WRONG_SPACES, [DIFF_TEXT] = S_MI_WRONG_TEXT, [DIFF_VALUES] = S_MI_WRONG_VALUES,
    };
    const OutputDiff *d = &rep->diff;
    char prefix[240];
    input_prefix(m, rep, prefix, sizeof prefix);
    rep->status = d->kind == DIFF_VALUES ? MISSION_WRONG_OUTPUT : MISSION_FORMAT;
    snprintf(rep->feedback, sizeof rep->feedback, tr(why[d->kind]), prefix, d->line,
             d->want_ended ? tr(S_MI_NOTHING) : d->want, d->got_ended ? tr(S_MI_NOTHING) : d->got);
}

static void explain_leak(const Mission *m, MissionReport *rep)
{
    char prefix[240];
    char where[VM_MSG_BYTES + 96];
    input_prefix(m, rep, prefix, sizeof prefix);
    vm_format_diag(&rep->vm.leak, "missao.c", where, sizeof where);
    rep->status = MISSION_LEAKED;
    snprintf(rep->feedback, sizeof rep->feedback, "%s%s", prefix, where);
}

/* --- check -------------------------------------------------------------------- */

/* Compiles the player's file with the mission's. Returns 0 on error. */
static int compile(const Mission *m, const char *source, const VmHost *host, VmResult *out)
{
    VmFile files[VM_MAX_FILES];
    int count = 0;
    files[count++] = (VmFile){"missao.c", source};
    for (int i = 0; i < m->file_count; i++) {
        files[count++] = m->files[i];
    }
    int program = vm_compile(files, count, host, out);
    if (program != 0 && !vm_has_function(program, "main")) {
        out->ok = false;
        snprintf(out->diag.file, sizeof out->diag.file, "missao.c");
        out->diag.line = 1;
        out->diag.col = 1;
        snprintf(out->diag.msg, sizeof out->diag.msg, "%s", vm_text("o programa precisa começar com 'int main(void)'"));
        return 0;
    }
    return program;
}

bool mission_look(const Mission *m, const char *source, VmDiag *diag, VmFacts *facts)
{
    static VmResult result; /* large */
    static const VmHost host = {host_funcs, 1, NULL, 0, NULL, 0};
    memset(facts, 0, sizeof *facts);
    if (compile(m, source, &host, &result) != 0) {
        vm_facts(0, facts);
        return true;
    }
    *diag = result.diag;
    return strcmp(diag->file, "missao.c") != 0;
}

bool mission_compiles(const Mission *m, const char *source, VmDiag *diag)
{
    VmFacts facts;
    return mission_look(m, source, diag, &facts);
}

/* The file the mission's header is in, or -1. The player's file is 0. */
static int header_file(const Mission *m)
{
    for (int i = 0; i < m->file_count; i++) {
        const char *name = m->files[i].name;
        if (strcmp(name + strlen(name) - 2, ".h") == 0) {
            return i + 1;
        }
    }
    return -1;
}

bool mission_shows_need(const Mission *m, const VmFacts *facts)
{
    switch (m->need) {
    case NEED_SHOWN_VARIABLE: return facts->prints_variable;
    case NEED_HEADER: return (facts->includes >> header_file(m) & 1) != 0;
    case NEED_HEAP: return facts->allocations > 0;
    case NEED_BITS: return facts->bit_ops > 0;
    case NEED_CALLBACK: return facts->indirect_calls > 0;
    case NEED_NO_PUN: return facts->functions > 0 && facts->type_puns == 0;
    case NEED_FREESTANDING: return facts->functions > 0 && facts->hosted_uses == 0;
    default: return false;
    }
}

/* Looks at the program just compiled. Returns false, explained, if what
 * the mission trains is not in the player's file. */
static bool check_need(const Mission *m, const MissionReport *rep, StrId *reason)
{
    bool ok = true;
    StrId why = S_MI_NEED_VARIABLE;
    if (m->need == NEED_SHOWN_VARIABLE) {
        ok = rep->vm.printed_variable;
    } else if (m->need == NEED_HEADER) {
        ok = (rep->facts.includes >> header_file(m) & 1) != 0;
        why = S_MI_NEED_HEADER;
    } else if (m->need == NEED_HEAP) {
        ok = rep->peak_heap_bytes > 0;
        why = S_MI_NEED_HEAP;
    } else if (m->need == NEED_GROWTH) {
        ok = rep->heap_requests > 1;
        why = S_MI_NEED_GROWTH;
    } else if (m->need == NEED_THREAD || m->need == NEED_THREADS) {
        ok = rep->vm.threads >= (m->need == NEED_THREAD ? 1 : 2);
        why = m->need == NEED_THREAD ? S_MI_NEED_THREAD : S_MI_NEED_THREADS;
    } else if (m->need == NEED_BITS) {
        ok = rep->facts.bit_ops > 0;
        why = S_MI_NEED_BITS;
    } else if (m->need == NEED_CALLBACK) {
        ok = rep->facts.indirect_calls > 0;
        why = S_MI_NEED_CALLBACK;
    } else if (m->need == NEED_NO_PUN) {
        ok = rep->facts.type_puns == 0;
        why = S_MI_NEED_NO_PUN;
    } else if (m->need == NEED_FREESTANDING) {
        ok = rep->facts.hosted_uses == 0;
        why = S_MI_NEED_FREESTANDING;
    }
    *reason = why;
    return ok;
}

static uint32_t text_seed(const char *text)
{
    uint32_t h = 2166136261u;
    for (const char *p = text; *p != 0; p++) {
        h = (h ^ (unsigned char)*p) * 16777619u;
    }
    return h | 1u;
}

/* Draws case i into rep->input, with what ler() will return. */
static void draw_case(const Mission *m, int i, uint32_t *rng, Feed *feed, MissionReport *rep)
{
    memset(&rep->input, 0, sizeof rep->input);
    if (m->make != NULL) {
        m->make(i, rng, &rep->input);
    }
    *feed = (Feed){&rep->input, 0};
}

void mission_diff(const Mission *m, const char *want, const char *got, OutputDiff *out)
{
    if (m->drawing) {
        output_diff_exact(want, got, out);
    } else {
        output_diff(want, got, out);
    }
}

void mission_example(const Mission *m, int i, MissionInput *in, char *out, size_t size)
{
    char expected[VM_OUTPUT_BYTES];
    uint32_t rng = text_seed(m->id);
    memset(in, 0, sizeof *in);
    for (int n = 0; n <= i && m->make != NULL; n++) { /* each draw moves the generator on */
        memset(in, 0, sizeof *in);
        m->make(n, &rng, in);
    }
    m->expect(in, expected, sizeof expected);
    snprintf(out, size, "%s", expected);
}

/* One run on the case the feed holds. */
static void run_main(const Mission *m, int program, VmResult *out)
{
    vm_call(program, "main", NULL, 0, 0, out);
    if (out->ok && m->shows_exit) {
        size_t used = strlen(out->output);
        bool open = used > 0 && out->output[used - 1] != '\n';
        snprintf(out->output + used, sizeof out->output - used, open ? "\n" MISSION_EXIT_LINE : MISSION_EXIT_LINE,
                 (int)out->exit_code);
    }
}

/* Runs the case drawn into rep->vm. Returns false, explained, if it fails. */
static bool run_case(const Mission *m, int program, MissionReport *rep)
{
    run_main(m, program, &rep->vm);
    if (!rep->vm.ok) {
        explain_vm_error(m, rep);
        return false;
    }
    char expected[VM_OUTPUT_BYTES];
    m->expect(&rep->input, expected, sizeof expected);
    mission_diff(m, expected, rep->vm.output, &rep->diff);
    if (rep->diff.kind != DIFF_NONE && m->accepts != NULL && m->accepts(&rep->input, rep->vm.output)) {
        memset(&rep->diff, 0, sizeof rep->diff);
    }
    if (rep->diff.kind != DIFF_NONE) {
        explain_wrong_output(m, rep);
        return false;
    }
    if (rep->vm.leaked_blocks > 0) {
        explain_leak(m, rep);
        return false;
    }
    return true;
}

/* True if the program prints, on every input, what the slip would. */
static bool thinks_like(const Slip *slip, const Mission *m, int program, Feed *feed)
{
    static MissionReport trial; /* large */
    uint32_t rng = text_seed(m->id);
    int cases = m->make != NULL ? MISSION_CASES : 1;
    for (int i = 0; i < cases; i++) {
        char printed[VM_OUTPUT_BYTES];
        OutputDiff d;
        draw_case(m, i, &rng, feed, &trial);
        run_main(m, program, &trial.vm);
        slip->output(&trial.input, printed, sizeof printed);
        mission_diff(m, printed, trial.vm.output, &d);
        if (!trial.vm.ok || d.kind != DIFF_NONE) {
            return false;
        }
    }
    return true;
}

/* Names the way of thinking behind a wrong answer, if it is a usual one. */
static void find_slip(const Mission *m, int program, Feed *feed, MissionReport *rep)
{
    const Teaching *t = teaching_for(m);
    if (rep->status != MISSION_WRONG_OUTPUT || t == NULL) {
        return;
    }
    for (int i = 0; i < t->slip_count && rep->slip == NULL; i++) {
        if (thinks_like(&t->slips[i], m, program, feed)) {
            rep->slip = &t->slips[i];
        }
    }
}

static void record_case(MissionReport *rep, bool passed)
{
    if (passed || rep->status == MISSION_LEAKED) rep->correct_outputs++;
    if (rep->vm.peak_heap_bytes > rep->peak_heap_bytes) rep->peak_heap_bytes = rep->vm.peak_heap_bytes;
    if (rep->vm.heap_requests > rep->heap_requests) rep->heap_requests = rep->vm.heap_requests;
}

void mission_check(const Mission *m, const char *source, MissionReport *rep)
{
    memset(rep, 0, sizeof *rep);
    Feed feed = {&rep->input, 0};
    const VmHost host = {host_funcs, 1, NULL, 0, &feed, 0};
    int program = compile(m, source, &host, &rep->vm);
    if (program != 0) {
        vm_facts(0, &rep->facts);
    }
    rep->shape = program != 0 ? rep->facts.shape | 1u : text_seed(source); /* what does not compile is its text */
    if (program == 0) {
        explain_vm_error(m, rep);
        return;
    }
    /* first the cases everybody gets, then others that depend on the text:
     * learning the answers by heart does not pay */
    int same = m->make != NULL ? MISSION_CASES : 1;
    int cases = m->make != NULL ? same + MISSION_EXTRA_CASES : 1;
    rep->planned = cases;
    uint32_t rng = text_seed(m->id);
    long long steps = 0;
    for (int i = 0; i < cases; i++) {
        if (i == same) {
            rng = text_seed(source);
        }
        draw_case(m, i, &rng, &feed, rep);
        rep->cases = i + 1;
        const bool passed = run_case(m, program, rep);
        record_case(rep, passed);
        if (!passed) {
            StrId ignored;
            rep->demonstrated = check_need(m, rep, &ignored);
            find_slip(m, program, &feed, rep);
            return;
        }
        steps += i < same ? rep->vm.steps : 0;
    }
    StrId reason;
    rep->demonstrated = check_need(m, rep, &reason);
    if (!rep->demonstrated) {
        rep->status = MISSION_MISSING_CONCEPT;
        snprintf(rep->feedback, sizeof rep->feedback, "%s", tr(reason));
        return;
    }
    /* the first case is small: the one worth watching in the memory view */
    rng = text_seed(m->id);
    draw_case(m, 0, &rng, &feed, rep);
    if (!run_case(m, program, rep)) return;
    rep->status = MISSION_PASSED;
    rep->steps = (int)(steps / same);
    snprintf(rep->feedback, sizeof rep->feedback, tr(S_MI_PASSED), rep->cases, rep->steps);
}

Mistake mission_mistake(const MissionReport *rep)
{
    switch (rep->status) {
    case MISSION_PASSED: return MISTAKE_NONE;
    case MISSION_MISSING_CONCEPT: return MISTAKE_GOAL;
    case MISSION_WRONG_OUTPUT: return MISTAKE_LOGIC;
    case MISSION_FORMAT: return MISTAKE_FORMAT;
    case MISSION_LEAKED: return MISTAKE_MEMORY;
    default: break;
    }
    switch (rep->vm.diag.kind) {
    case VM_ERR_COMPILE: return MISTAKE_SYNTAX;
    case VM_ERR_STEPS: return MISTAKE_ENDLESS;
    case VM_ERR_MEMORY: return MISTAKE_MEMORY;
    default: return MISTAKE_RUNTIME;
    }
}

const char *mission_fault_lesson(const MissionReport *rep)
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
        [FAULT_RACE] = S_FAULT_RACE,
    };
    VmFault fault = rep->status == MISSION_LEAKED ? FAULT_LEAK : rep->vm.diag.fault;
    return fault == FAULT_NONE || fault == FAULT_READ_ONLY ? NULL : tr(ids[fault]);
}

/* --- the story of a variable -------------------------------------------------- */

static const VmSnapshot *moment(const MissionReport *rep, int i)
{
    return i < rep->vm.trace_count ? &rep->vm.trace[i] : &rep->vm.last;
}

static bool value_in(const VmSnapshot *s, const char *name, int32_t *out)
{
    for (int i = 0; s->file == 0 && i < s->var_count; i++) {
        if (strcmp(s->names[i], name) == 0) {
            *out = s->values[i];
            return true;
        }
    }
    return false;
}

static bool printed(const char *output, int32_t value)
{
    char want[16];
    int n = snprintf(want, sizeof want, "%d", (int)value);
    for (const char *p = strstr(output, want); p != NULL; p = strstr(p + 1, want)) {
        bool starts = p == output || ((p[-1] < '0' || p[-1] > '9') && p[-1] != '-');
        if (starts && (p[n] < '0' || p[n] > '9')) {
            return true;
        }
    }
    return false;
}

/* Collects the values a variable went through. Returns how many. */
static int values_of(const MissionReport *rep, const char *name, int32_t *v, int max)
{
    int n = 0;
    int32_t now;
    for (int i = 0; i <= rep->vm.trace_count; i++) {
        if (value_in(moment(rep, i), name, &now) && (n == 0 || v[n - 1] != now)) {
            if (n == max) {
                return 0;
            }
            v[n++] = now;
        }
    }
    return n;
}

bool mission_story(const MissionReport *rep, char *out, size_t size)
{
    enum { VALUES = 64, SHOWN = 7 };
    int32_t best[VALUES];
    int count = 0;
    const char *name = NULL;
    out[0] = 0;
    if (rep->vm.trace_count == 0 || rep->vm.trace_truncated) {
        return false;
    }
    for (int i = 0; i < rep->vm.trace_count; i++) {
        const VmSnapshot *s = moment(rep, i);
        for (int k = 0; s->file == 0 && k < s->var_count; k++) {
            int32_t v[VALUES];
            int n = values_of(rep, s->names[k], v, VALUES);
            if (n > count && n > 1 && printed(rep->vm.output, v[n - 1])) {
                memcpy(best, v, sizeof v[0] * (size_t)n);
                count = n;
                name = s->names[k];
            }
        }
    }
    if (name == NULL) {
        return false;
    }
    size_t used = (size_t)snprintf(out, size, "%s: ", name);
    for (int i = 0; i < count && used < size; i++) {
        if (count > SHOWN && i == SHOWN - 2) {
            used += (size_t)snprintf(out + used, size - used, " \xe2\x86\x92 ...");
            i = count - 1;
        }
        used += (size_t)snprintf(out + used, size - used, "%s%d", i > 0 ? " \xe2\x86\x92 " : "", (int)best[i]);
    }
    return true;
}
