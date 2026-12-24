#include "core/code_text.h"

#include <string.h>

#include "core/i18n.h"

CodeText code_text(char *out, size_t size)
{
    out[0] = 0;
    return (CodeText){out, size, 0};
}

void code_put_n(CodeText *t, const char *text, size_t n)
{
    if (t->used + n < t->size) {
        memcpy(t->out + t->used, text, n);
        t->used += n;
        t->out[t->used] = 0;
    }
}

void code_put(CodeText *t, const char *text)
{
    const char mine = i18n_lang() == LANG_EN ? '\2' : '\1';
    char part = 0; /* 0: for everybody */
    while (*text != 0) {
        const size_t n = strcspn(text, "\1\2\3");
        if (part == 0 || part == mine) {
            code_put_n(t, text, n);
        }
        text += n;
        if (*text != 0) {
            part = *text == '\3' ? 0 : *text;
            text++;
        }
    }
}
