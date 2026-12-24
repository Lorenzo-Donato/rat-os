#include "kernel/stamps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "core/files.h"

enum { FILE_BYTES = STAMPS * (KERNEL_NAME_BYTES + 12) };

/* FNV-1a. */
static unsigned sum_of(const char *text)
{
    uint32_t h = 2166136261u;
    for (; *text != 0; text++) {
        h = (h ^ (unsigned char)*text) * 16777619u;
    }
    return h;
}

static int find(const Stamps *s, const char *name)
{
    for (int i = 0; i < s->count; i++) {
        if (strcmp(s->list[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void put(Stamps *s, const char *name, unsigned sum)
{
    int at = find(s, name);
    if (at < 0) {
        if (s->count == STAMPS) {
            return;
        }
        at = s->count++;
        snprintf(s->list[at].name, sizeof s->list[at].name, "%s", name);
    }
    s->list[at].sum = sum;
}

static void path_in(const char *folder, char *out, size_t size)
{
    snprintf(out, size, "%s/%s", folder, STAMPS_FILE);
}

/* A line for each file: the sum, in hexadecimal, and the name. */
static bool read_all(void *ctx, char *text)
{
    Stamps *s = ctx;
    s->count = 0;
    for (char *line = text; *line != 0;) {
        char *end = strchr(line, '\n');
        if (end == NULL) {
            return false;
        }
        *end = 0;
        char name[KERNEL_NAME_BYTES];
        unsigned sum;
        if (*line != '#') { /* the first line only says that the file is sealed */
            if (strlen(line) >= 9 + sizeof name || sscanf(line, "%8x %s", &sum, name) != 2) {
                return false;
            }
            put(s, name, sum);
        }
        line = end + 1;
    }
    return true;
}

void stamps_load(Stamps *s, const char *folder)
{
    static char text[FILE_BYTES];
    char path[800];
    path_in(folder, path, sizeof path);
    if (!file_load_record(path, text, sizeof text, read_all, s)) {
        s->count = 0;
    }
}

bool stamps_save(const Stamps *s, const char *folder)
{
    static char text[FILE_BYTES];
    char path[800];
    size_t used = 0;
    text[0] = 0;
    for (int i = 0; i < s->count; i++) {
        used += (size_t)snprintf(text + used, sizeof text - used, "%08x %s\n", s->list[i].sum, s->list[i].name);
    }
    path_in(folder, path, sizeof path);
    return file_write_record(path, text);
}

bool stamps_fit(const Stamps *s, const char *name, const char *text)
{
    int at = find(s, name);
    return at >= 0 && s->list[at].sum == sum_of(text);
}

void stamps_put(Stamps *s, const char *name, const char *text)
{
    put(s, name, sum_of(text));
}
