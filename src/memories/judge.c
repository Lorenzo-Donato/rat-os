#include "memories/judge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "memories/exercises.h"

void memories_no_answer(const MissionInput *in, char *out, size_t size)
{
    (void)in;
    snprintf(out, size, "%s", "");
}

bool memories_any_output(const MissionInput *in, const char *got)
{
    (void)in;
    (void)got;
    return true;
}

int memories_cost(const MemoryExercise *e, const MissionReport *rep)
{
    return e->max_steps > 0 ? rep->steps : rep->heap_requests;
}

int memories_limit(const MemoryExercise *e)
{
    return e->max_steps > 0 ? e->max_steps : e->max_requests;
}

MemoryVerdict memories_check(const MemoryExercise *e, const char *source, MissionReport *rep)
{
    mission_check(&e->mission, source, rep);
    if (rep->status != MISSION_PASSED) {
        return VERDICT_FAILED;
    }
    if (e->mode == MEM_LEARN) {
        return VERDICT_WALK;
    }
    if (e->mode == MEM_OPTIMIZE && memories_cost(e, rep) > memories_limit(e)) {
        return VERDICT_EXPENSIVE;
    }
    return VERDICT_DONE;
}

void memories_answer(const MemoryExercise *e, const MissionReport *rep, char *out, size_t size)
{
    switch (e->ask) {
    case ASK_OUTPUT: snprintf(out, size, "%s", rep->vm.output); break;
    case ASK_LINE: snprintf(out, size, "%d", rep->vm.ok ? 0 : rep->vm.diag.line); break;
    case ASK_PEAK_BYTES: snprintf(out, size, "%d", rep->vm.peak_heap_bytes); break;
    case ASK_LEAKED_BYTES: snprintf(out, size, "%d", rep->vm.last.heap_bytes); break;
    case ASK_NOTHING: snprintf(out, size, "%s", ""); break;
    }
    size_t end = strlen(out);
    while (end > 0 && (out[end - 1] == '\n' || out[end - 1] == ' ')) {
        out[--end] = 0;
    }
}

/* The same words in the same order, whatever the spaces between them. */
static bool same_words(const char *a, const char *b)
{
    static const char *const space = " \t\r\n";
    while (true) {
        a += strspn(a, space);
        b += strspn(b, space);
        const size_t n = strcspn(a, space);
        if (n != strcspn(b, space) || strncmp(a, b, n) != 0) {
            return false;
        }
        if (n == 0) {
            return true;
        }
        a += n;
        b += n;
    }
}

/* "29", "29 B" and "29 bytes" are the same guess. */
static bool same_number(const char *guess, const char *answer)
{
    char *end = NULL;
    const long value = strtol(guess, &end, 10);
    if (end == guess || value != strtol(answer, NULL, 10)) {
        return false;
    }
    return *end == 0 || *end == ' ' || *end == 'B' || *end == 'b';
}

MemoryVerdict memories_predict(const MemoryExercise *e, const char *source, const char *guess, MissionReport *rep)
{
    char answer[VM_OUTPUT_BYTES];
    mission_check(&e->mission, source, rep);
    memories_answer(e, rep, answer, sizeof answer);
    const bool same = e->ask == ASK_OUTPUT ? same_words(guess, answer) : same_number(guess, answer);
    return same ? VERDICT_DONE : VERDICT_OTHER_GUESS;
}
