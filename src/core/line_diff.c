#include "core/line_diff.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define MAX_LINES 2048
#define MAX_MIDDLE 512    /* compared line by line; more than this is shown as one block */

typedef struct {
    const char *at[MAX_LINES];
    int len[MAX_LINES];
    int count;
} Lines;

static void split(const char *text, Lines *out)
{
    out->count = 0;
    while (*text != 0 && out->count < MAX_LINES) {
        size_t n = strcspn(text, "\n");
        out->at[out->count] = text;
        out->len[out->count++] = (int)n;
        text += n + (text[n] == '\n');
    }
}

static bool same(const Lines *a, int i, const Lines *b, int j)
{
    return a->len[i] == b->len[j] && memcmp(a->at[i], b->at[j], (size_t)a->len[i]) == 0;
}

/* common[i][j]: the most lines a from i and b from j share, in order. */
static uint16_t common[MAX_MIDDLE + 1][MAX_MIDDLE + 1];

static void measure(const Lines *a, const Lines *b, int top, int n, int m)
{
    for (int i = n; i >= 0; i--) {
        for (int j = m; j >= 0; j--) {
            if (i == n || j == m) {
                common[i][j] = 0;
            } else if (same(a, top + i, b, top + j)) {
                common[i][j] = (uint16_t)(common[i + 1][j + 1] + 1);
            } else {
                common[i][j] = common[i + 1][j] >= common[i][j + 1] ? common[i + 1][j] : common[i][j + 1];
            }
        }
    }
}

static void tell(LineDiffFn fn, void *ctx, char sign, const Lines *l, int i)
{
    if (fn != NULL) {
        fn(ctx, sign, i + 1, l->at[i], l->len[i]);
    }
}

LineDiff line_diff(const char *before, const char *after, LineDiffFn fn, void *ctx)
{
    static Lines a;
    static Lines b;
    LineDiff d = {0, 0};
    split(before, &a);
    split(after, &b);
    int top = 0;
    while (top < a.count && top < b.count && same(&a, top, &b, top)) {
        top++;
    }
    int n = a.count - top;
    int m = b.count - top;
    while (n > 0 && m > 0 && same(&a, top + n - 1, &b, top + m - 1)) {
        n--;
        m--;
    }
    bool fits = n <= MAX_MIDDLE && m <= MAX_MIDDLE;
    if (fits) {
        measure(&a, &b, top, n, m);
    }
    for (int i = 0, j = 0; i < n || j < m;) {
        if (fits && i < n && j < m && same(&a, top + i, &b, top + j)) {
            i++;
            j++;
        } else if (i < n && (j == m || !fits || common[i + 1][j] >= common[i][j + 1])) {
            tell(fn, ctx, '-', &a, top + i++);
            d.removed++;
        } else {
            tell(fn, ctx, '+', &b, top + j++);
            d.added++;
        }
    }
    return d;
}
