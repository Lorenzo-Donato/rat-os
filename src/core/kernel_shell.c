#include "core/kernel_shell.h"

#include <stdio.h>
#include <string.h>

enum { ROOM = 32, UNTOUCHED = '#' };

void kshell_edit(const MissionInput *in, EditHabit habit, char *out, size_t size)
{
    char line[ROOM];
    int max = (int)in->v[0];
    int n = 0;
    memset(line, UNTOUCHED, sizeof line);
    line[0] = 0;
    for (int i = 2; i < in->count; i++) {
        char c = (char)in->v[i];
        if (c == '\b' && habit != EDIT_STORES) {
            n -= n > 0;
            if (habit != EDIT_NO_END) {
                line[n] = 0;
            }
        } else if (n + (habit == EDIT_TOO_FAR ? 0 : 1) < max) {
            line[n++] = c == '\b' ? '?' : c;
            line[n] = 0;
        }
    }
    snprintf(out, size, "[%s]\nLetras: %d, na linha: %d\nVizinho: %d\n", line, n, (int)strlen(line), line[max]);
}

void kshell_split(const MissionInput *in, SplitHabit habit, char *out, size_t size)
{
    char line[ROOM];
    int max = (int)in->v[0], letters = (int)in->v[1];
    int starts[ROOM], ends[ROOM];
    int count = 0;
    for (int i = 0; i < letters; i++) {
        line[i] = (char)in->v[i + 2];
    }
    if (habit == SPLIT_WHOLE) {
        starts[count] = 0;
        ends[count++] = letters;
    }
    for (int i = 0; i < letters && habit != SPLIT_WHOLE;) {
        if (line[i] == ' ' && habit != SPLIT_SPACES) {
            i++;
            continue;
        }
        if (count == max && habit != SPLIT_NO_MAX) {
            break;
        }
        starts[count] = i;
        while (i < letters && line[i] != ' ') {
            i++;
        }
        ends[count++] = habit == SPLIT_NO_END ? letters : i;
        i += habit == SPLIT_SPACES;
    }
    size_t used = (size_t)snprintf(out, size, "Palavras: %d\n", count);
    for (int i = 0; i < count; i++) {
        used += (size_t)snprintf(out + used, size - used, "%d: [%.*s]\n", ends[i] - starts[i], ends[i] - starts[i], line + starts[i]);
    }
}

void kshell_run(const MissionInput *in, RunHabit habit, char *out, size_t size)
{
    static const char *const words[SHELL_WORDS] = {"ecos", "eco", "limpa", "ajuda", "ec", "limpas", "Eco"};
    int total = (int)in->v[0];
    const char *typed = words[in->v[1]];
    size_t used = 0;
    int found = -1;
    for (int i = 0; i < total && found < 0 && habit != RUN_NEVER; i++) {
        size_t length = strlen(typed);
        if (habit == RUN_PREFIX ? strncmp(words[i], typed, length) == 0 : strcmp(words[i], typed) == 0) {
            found = i;
        }
    }
    if (found >= 0) {
        used = (size_t)snprintf(out, size, "%s: %d palavras\n", words[found], (int)in->v[2]);
    }
    snprintf(out + used, size - used, "Devolveu: %d\n", found >= 0 && habit != RUN_SILENT);
}
