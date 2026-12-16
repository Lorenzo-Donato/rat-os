#include "core/mission.h"

#include <stdio.h>
#include <string.h>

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

/* Shows a string with its line breaks spelled out. */
static void show(const char *s, char *out, size_t size)
{
    size_t n = 0;
    for (const char *p = s; *p != 0 && n + 3 < size; p++) {
        if (*p == '\n') {
            out[n++] = '\\';
            out[n++] = 'n';
        } else {
            out[n++] = *p;
        }
    }
    out[n] = 0;
}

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

static void explain_wrong_output(const Mission *m, const char *expected, MissionReport *rep)
{
    char prefix[240];
    char want[160];
    char got[160];
    input_prefix(m, rep, prefix, sizeof prefix);
    show(expected, want, sizeof want);
    show(rep->vm.output, got, sizeof got);
    rep->status = MISSION_WRONG_OUTPUT;
    snprintf(rep->feedback, sizeof rep->feedback, tr(S_MI_WRONG), prefix, want, got[0] != 0 ? got : tr(S_MI_NOTHING));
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
        out->diag.line = 1;
        out->diag.col = 1;
        snprintf(out->diag.msg, sizeof out->diag.msg, "o programa precisa começar com 'int main(void)'");
        return 0;
    }
    return program;
}

bool mission_compiles(const Mission *m, const char *source, VmDiag *diag)
{
    static VmResult result; /* large */
    static const VmHost host = {host_funcs, 1, NULL, 0, NULL};
    if (compile(m, source, &host, &result) != 0) {
        return true;
    }
    *diag = result.diag;
    return strcmp(diag->file, "missao.c") != 0;
}

/* Rules about how the code is written. Returns false if one is broken. */
static bool check_source(const Mission *m, const char *source, MissionReport *rep)
{
    if (m->must_use != NULL && strstr(source, m->must_use) == NULL) {
        rep->status = MISSION_MISSING_CONCEPT;
        snprintf(rep->feedback, sizeof rep->feedback, tr(S_MI_MUST_USE), m->must_use);
        return false;
    }
    if (m->forbidden != NULL && strstr(source, m->forbidden) != NULL) {
        rep->status = MISSION_HARDCODED;
        snprintf(rep->feedback, sizeof rep->feedback, "%s", tr(S_MI_HARDCODED));
        return false;
    }
    return true;
}

/* The same inputs every time, so a result can be reproduced. */
static uint32_t mission_seed(const Mission *m)
{
    uint32_t h = 2166136261u;
    for (const char *p = m->id; *p != 0; p++) {
        h = (h ^ (unsigned char)*p) * 16777619u;
    }
    return h | 1u;
}

/* Runs one case into rep->vm. Returns false, explained, if it fails. */
static bool run_case(const Mission *m, int program, Feed *feed, MissionReport *rep)
{
    feed->in = &rep->input;
    feed->next = 0;
    vm_call(program, "main", NULL, 0, 0, &rep->vm);
    if (!rep->vm.ok) {
        explain_vm_error(m, rep);
        return false;
    }
    char expected[VM_OUTPUT_BYTES];
    m->expect(&rep->input, expected, sizeof expected);
    if (strcmp(rep->vm.output, expected) != 0) {
        explain_wrong_output(m, expected, rep);
        return false;
    }
    if (rep->vm.leaked_blocks > 0) {
        explain_leak(m, rep);
        return false;
    }
    return true;
}

void mission_check(const Mission *m, const char *source, MissionReport *rep)
{
    memset(rep, 0, sizeof *rep);
    Feed feed = {&rep->input, 0};
    const VmHost host = {host_funcs, 1, NULL, 0, &feed};
    int program = compile(m, source, &host, &rep->vm);
    if (program == 0) {
        explain_vm_error(m, rep);
        return;
    }
    if (m->make == NULL) {
        /* one case: run it even if a rule is broken, to show the output */
        vm_call(program, "main", NULL, 0, 0, &rep->vm);
    }
    if ((m->make != NULL || rep->vm.ok) && !check_source(m, source, rep)) {
        return;
    }
    int cases = m->make != NULL ? MISSION_CASES : 1;
    uint32_t rng = mission_seed(m);
    long long steps = 0;
    for (int i = 0; i < cases; i++) {
        memset(&rep->input, 0, sizeof rep->input);
        if (m->make != NULL) {
            m->make(i, &rng, &rep->input);
        }
        rep->cases = i + 1;
        if (!run_case(m, program, &feed, rep)) {
            return;
        }
        steps += rep->vm.steps;
    }
    /* the first case is small: the one worth watching in the memory view */
    if (m->make != NULL) {
        rng = mission_seed(m);
        memset(&rep->input, 0, sizeof rep->input);
        m->make(0, &rng, &rep->input);
        run_case(m, program, &feed, rep);
    }
    rep->status = MISSION_PASSED;
    rep->steps = (int)(steps / cases);
    snprintf(rep->feedback, sizeof rep->feedback, tr(S_MI_PASSED), rep->cases, rep->steps);
}
