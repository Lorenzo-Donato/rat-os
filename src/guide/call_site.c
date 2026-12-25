#include "guide/call_site.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "guide/live_code.h"

enum { CALLS_DEEP = 5, LINE_BYTES = 240 };

static int count_lines(const char *text)
{
    int n = 1;
    for (; *text != 0; text++) {
        n += *text == '\n';
    }
    return n;
}

static const char *line_start(const char *text, int line)
{
    for (int n = 1; n < line && text != NULL; n++) {
        text = strchr(text, '\n');
        text = text != NULL ? text + 1 : NULL;
    }
    return text;
}

/* "int step(int d) {", from the first column: the name before the "(". */
static bool opens_function(const char *line, char *name, size_t size)
{
    const size_t whole = strcspn(line, "\r\n");
    const char *paren = memchr(line, '(', whole);
    if (!isalpha((unsigned char)line[0]) || paren == NULL || memchr(line, '{', whole) == NULL) {
        return false;
    }
    const char *from = paren;
    while (from > line && (isalnum((unsigned char)from[-1]) || from[-1] == '_')) {
        from--;
    }
    snprintf(name, size, "%.*s", (int)(paren - from), from);
    return name[0] != 0;
}

/* The function a line is in, or "". */
static void function_of(const char *text, int line, char *name, size_t size)
{
    name[0] = 0;
    for (int n = line; n >= 1 && name[0] == 0; n--) {
        const char *at = line_start(text, n);
        if (at != NULL) {
            opens_function(at, name, size);
        }
    }
}

/* The lines that use the name, but for the one that defines it. */
static int uses_of(const char *text, const char *name, int out[CALL_SITES])
{
    int count = 0;
    const int most = count_lines(text);
    for (int n = 1; n <= most && count < CALL_SITES; n++) {
        char line[LINE_BYTES], own[48];
        live_line(text, n, line, sizeof line);
        const char *at = line_start(text, n);
        const bool defines = opens_function(at, own, sizeof own) && strcmp(own, name) == 0;
        if (!defines && live_uses(line, name)) {
            out[count++] = n;
        }
    }
    return count;
}

bool call_site_of(const Worktree *files, const char *path, int line, CallSite *out)
{
    const char *bot = wt_read(files, "bot.c");
    const char *text = wt_read(files, path);
    *out = (CallSite){.count = 0};
    if (bot == NULL || text == NULL || strcmp(path, "bot.c") == 0) {
        return false;
    }
    function_of(text, line, out->function, sizeof out->function);
    for (int deep = 0; deep < CALLS_DEEP && out->function[0] != 0; deep++) {
        out->count = uses_of(bot, out->function, out->lines);
        if (out->count > 0) {
            return true;
        }
        int above[CALL_SITES];
        if (uses_of(text, out->function, above) == 0) {
            return false;
        }
        function_of(text, above[0], out->function, sizeof out->function);
    }
    return false;
}
