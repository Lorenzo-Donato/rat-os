#include "core/teaching_parts.h"

#include <stdio.h>
#include <string.h>

bool tell_english(void)
{
    return i18n_lang() == LANG_EN;
}

void tell_text(char *out, size_t size, const char *text)
{
    size_t used = strlen(out);
    snprintf(out + used, size - used, "%s", text);
}

void tell_int(char *out, size_t size, const char *before, int v)
{
    size_t used = strlen(out);
    snprintf(out + used, size - used, "%s%d", before, v);
}

void tell_values(char *out, size_t size, const int32_t *v, int n)
{
    for (int i = 0; i < n && i < 6; i++) {
        tell_int(out, size, i > 0 ? ", " : "", (int)v[i]);
    }
    tell_text(out, size, n > 6 ? ", ..." : "");
}

void tell_spaced(const int32_t *v, int n, char *out, size_t size)
{
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        tell_int(out, size, "", (int)v[i]);
        tell_text(out, size, " ");
    }
}
