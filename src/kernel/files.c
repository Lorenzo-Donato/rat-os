#include "kernel/files.h"

#include <stdio.h>
#include <string.h>

static const char *const codes[LANG_COUNT] = {".pt.", ".en."};
static const char *const marks[LANG_COUNT] = {"@pt ", "@en "};
static const char *const guides[LANG_COUNT] = {"LEIAME.md", "README.md"};

/* messages.pt.h is messages.h. False if the file is in another language. */
static bool plain_name(const char *from, Lang lang, char *out, size_t size)
{
    for (int l = 0; l < LANG_COUNT; l++) {
        const char *code = strstr(from, codes[l]);
        if ((code != NULL || strcmp(from, guides[l]) == 0) && l != (int)lang) {
            return false;
        }
        if (code != NULL) {
            snprintf(out, size, "%.*s%s", (int)(code - from), from, code + strlen(codes[l]) - 1);
            return true;
        }
    }
    snprintf(out, size, "%s", from);
    return true;
}

/* Where the mark of a language is in the line, or NULL. */
static const char *mark_in(const char *line, size_t len, Lang lang)
{
    for (const char *p = line; p + 4 <= line + len; p++) {
        if (strncmp(p, marks[lang], 4) == 0) {
            return p;
        }
    }
    return NULL;
}

bool kernel_file(int i, Lang lang, char *name, size_t name_size, char *text, size_t size)
{
    const KernelFile *f = &kernel_embedded[i];
    const Lang other = lang == LANG_PT ? LANG_EN : LANG_PT;
    size_t used = 0;
    if (!plain_name(f->name, lang, name, name_size)) {
        return false;
    }
    text[0] = 0;
    for (const char *line = f->text; *line != 0;) {
        const size_t len = strcspn(line, "\n") + (line[strcspn(line, "\n")] == '\n');
        if (mark_in(line, len, other) == NULL) {
            const char *mark = mark_in(line, len, lang);
            const size_t before = mark != NULL ? (size_t)(mark - line) : len;
            const size_t skip = mark != NULL ? before + strlen(marks[lang]) : len;
            if (used + len + 1 > size) {
                return false;
            }
            memcpy(text + used, line, before);
            memcpy(text + used + before, line + skip, len - skip);
            used += before + len - skip;
            text[used] = 0;
        }
        line += len;
    }
    return true;
}
