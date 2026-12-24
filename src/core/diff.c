#include "core/diff.h"

#include <stdio.h>
#include <string.h>

static bool is_blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static const char *skip_blanks(const char *s)
{
    while (is_blank(*s)) {
        s++;
    }
    return s;
}

static int codepoints(const char *from, const char *to)
{
    int n = 0;
    for (; from < to; from++) {
        n += ((unsigned char)*from & 0xC0) != 0x80;
    }
    return n;
}

static bool line_over(const char *s)
{
    s = skip_blanks(s);
    return *s == 0 || *s == '\n';
}

/* Compares one line of each. Returns true if they say the same;
 * otherwise a and b stop where they part. */
static bool same_line(const char **a, const char **b)
{
    *a = skip_blanks(*a);
    *b = skip_blanks(*b);
    for (;;) {
        if (line_over(*a) || line_over(*b)) {
            return line_over(*a) && line_over(*b);
        }
        if (is_blank(**a) && is_blank(**b)) {
            *a = skip_blanks(*a);
            *b = skip_blanks(*b);
        }
        if (**a != **b) {
            return false;
        }
        (*a)++;
        (*b)++;
    }
}

/* The same, with every blank counted but the ones that end the line. */
static bool same_drawing(const char **a, const char **b)
{
    while (!line_over(*a) && !line_over(*b)) {
        if (**a != **b) {
            return false;
        }
        (*a)++;
        (*b)++;
    }
    return line_over(*a) && line_over(*b);
}

static bool only_blank(const char *s)
{
    return s[strspn(s, " \t\r\n")] == 0;
}

/* Equal once every blank and line break is taken out. */
static bool same_characters(const char *a, const char *b)
{
    for (;;) {
        a += strspn(a, " \t\r\n");
        b += strspn(b, " \t\r\n");
        if (*a != *b || *a == 0) {
            return *a == *b;
        }
        a++;
        b++;
    }
}

/* The next number at or after s, or NULL. "-" counts when it is a sign. */
static const char *next_number(const char *s, int *len)
{
    for (; *s != 0; s++) {
        int sign = *s == '-';
        if (is_digit(s[sign])) {
            *len = sign;
            while (is_digit(s[*len])) {
                (*len)++;
            }
            return s;
        }
    }
    return NULL;
}

static bool same_numbers(const char *a, const char *b)
{
    int count = 0;
    for (;; count++) {
        int n = 0;
        int m = 0;
        a = next_number(a, &n);
        b = next_number(b, &m);
        if (a == NULL || b == NULL) {
            return a == b && count > 0;
        }
        if (n != m || strncmp(a, b, (size_t)n) != 0) {
            return false;
        }
        a += n;
        b += m;
    }
}

static const char *next_line(const char *s)
{
    s += strcspn(s, "\n");
    return *s == '\n' ? s + 1 : s;
}

static void keep_line(const char *s, char *out)
{
    size_t n = strcspn(s, "\r\n");
    n = n < DIFF_LINE_BYTES ? n : DIFF_LINE_BYTES - 1;
    while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) {
        n--;
    }
    memcpy(out, s, n);
    out[n] = 0;
}

static DiffKind difference(const char *want, const char *got)
{
    return same_characters(want, got) ? DIFF_SPACES : same_numbers(want, got) ? DIFF_TEXT : DIFF_VALUES;
}

static void compare(const char *want, const char *got, bool exact, OutputDiff *out)
{
    memset(out, 0, sizeof *out);
    const char *w = want;
    const char *g = got;
    for (int line = 1; !only_blank(w) || !only_blank(g); line++) {
        const char *a = w;
        const char *b = g;
        out->want_ended = only_blank(w);
        out->got_ended = only_blank(g);
        if (out->want_ended || out->got_ended || !(exact ? same_drawing(&a, &b) : same_line(&a, &b))) {
            out->kind = exact ? DIFF_VALUES : difference(want, got);
            out->line = line;
            keep_line(w, out->want);
            keep_line(g, out->got);
            out->want_col = codepoints(w, a);
            out->got_col = codepoints(g, b);
            return;
        }
        w = next_line(w);
        g = next_line(g);
    }
}

void output_diff(const char *want, const char *got, OutputDiff *out)
{
    compare(want, got, false, out);
}

void output_diff_exact(const char *want, const char *got, OutputDiff *out)
{
    compare(want, got, true, out);
}
