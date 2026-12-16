#include "shell/line.h"

#include <stdio.h>
#include <string.h>

#include "term/utf8.h"

static bool continues(char c)
{
    return ((unsigned char)c & 0xC0) == 0x80;
}

static size_t before(const LineInput *l)
{
    size_t i = l->at;
    while (i > 0 && continues(l->text[--i])) {
    }
    return i;
}

static size_t after(const LineInput *l)
{
    size_t i = l->at;
    if (l->text[i] != 0) {
        do {
            i++;
        } while (continues(l->text[i]));
    }
    return i;
}

void line_set(LineInput *l, const char *text)
{
    snprintf(l->text, sizeof l->text, "%s", text);
    l->at = strlen(l->text);
}

void line_insert(LineInput *l, uint32_t cp)
{
    char buf[8];
    size_t n = utf8_encode(cp, buf);
    size_t len = strlen(l->text);
    if (len + n >= sizeof l->text) {
        return;
    }
    memmove(l->text + l->at + n, l->text + l->at, len - l->at + 1);
    memcpy(l->text + l->at, buf, n);
    l->at += n;
}

static void cut(LineInput *l, size_t from, size_t to)
{
    memmove(l->text + from, l->text + to, strlen(l->text + to) + 1);
    l->at = from;
}

void line_backspace(LineInput *l)
{
    cut(l, before(l), l->at);
}

void line_delete(LineInput *l)
{
    cut(l, l->at, after(l));
}

void line_move(LineInput *l, int dir)
{
    l->at = dir < 0 ? before(l) : after(l);
}

void line_home(LineInput *l)
{
    l->at = 0;
}

void line_end(LineInput *l)
{
    l->at = strlen(l->text);
}

void line_recall(LineInput *l, int older)
{
    int want = l->recalled + older;
    if (want < 0 || want > l->past_count) {
        return;
    }
    if (l->recalled == 0) {
        memcpy(l->draft, l->text, sizeof l->draft);
    }
    l->recalled = want;
    line_set(l, want == 0 ? l->draft : l->past[l->past_count - want]);
}

void line_enter(LineInput *l, char out[LINE_BYTES])
{
    memcpy(out, l->text, LINE_BYTES);
    bool blank = out[strspn(out, " ")] == 0;
    bool again = l->past_count > 0 && strcmp(l->past[l->past_count - 1], out) == 0;
    if (!blank && !again) {
        if (l->past_count == LINE_HISTORY) {
            memmove(l->past[0], l->past[1], sizeof l->past[0] * (LINE_HISTORY - 1));
            l->past_count--;
        }
        memcpy(l->past[l->past_count++], out, LINE_BYTES);
    }
    l->recalled = 0;
    line_set(l, "");
}
