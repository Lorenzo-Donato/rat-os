#include "core/catalog.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "core/files.h"
#include "core/saves.h"

/* 20 Classic Competitive Programming Problems:
 *   8 Easy (40%) · 8 Medium (40%) · 4 Hard (20%)
 * Every input fits cleanly in MISSION_INPUTS (24) and runs deterministically
 * inside RatVM via ler() / printf(). */

/* --- 1. Two Sum (Easy) ------------------------------------------------------- */
static void two_sum_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {4, 9, 2, 7, 11, 15}},
        {5, {3, 6, 3, 2, 4}},
        {4, {2, 6, 3, 3}},
        {5, {3, 10, 1, 2, 3}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 3, 14);
        int32_t a[16];
        for (int k = 0; k < n; k++) a[k] = case_pick(rng, -20, 40);
        int target;
        if (i % 4 == 3) {
            target = 999;
        } else {
            int p = case_pick(rng, 0, n - 2);
            int q = case_pick(rng, p + 1, n - 1);
            target = a[p] + a[q];
        }
        case_add(in, n);
        case_add(in, target);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void two_sum_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], target = in->v[1];
    for (int a = 0; a < n; a++) {
        for (int b = a + 1; b < n; b++) {
            if (in->v[2 + a] + in->v[2 + b] == target) {
                snprintf(out, size, "%d %d\n", a, b);
                return;
            }
        }
    }
    snprintf(out, size, "-1 -1\n");
}

/* Several pairs may add up to the target; the brief asks for one of them.
 * A program that remembers what it has seen finds another than the one
 * that tries every pair in order, and both are right. */
static bool two_sum_accepts(const MissionInput *in, const char *got)
{
    int n = in->v[0], target = in->v[1];
    int a = 0, b = 0, used = 0;
    if (sscanf(got, "%d %d %n", &a, &b, &used) != 2 || got[used] != 0) return false;
    return a >= 0 && a < b && b < n && in->v[2 + a] + in->v[2 + b] == target;
}

/* --- 2. Best Time to Buy & Sell Stock (Easy) --------------------------------- */
static void stock_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 7, 1, 5, 3, 6, 4}},
        {6, {5, 7, 6, 4, 3, 1}},
        {3, {2, 1, 9}},
        {2, {1, 5}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 18), 1, 80);
    }
}

static void stock_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int best = 0, low = in->v[1];
    for (int k = 1; k < n; k++) {
        int p = in->v[1 + k];
        if (p - low > best) best = p - low;
        if (p < low) low = p;
    }
    snprintf(out, size, "%d\n", best);
}

/* --- 3. Valid Parentheses (Easy) --------------------------------------------- */
/* Tokens: 1='(', -1=')', 2='[', -2=']', 3='{', -3='}' */
static void parens_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 1, 2, -2, 3, -3, -1}},
        {5, {4, 1, 2, -1, -2}},
        {3, {2, -1, 1}},
        {1, {0}},
    };
    if (!FIXED(cases, i, in)) {
        int pairs = case_pick(rng, 1, 8);
        int32_t seq[20];
        int stk[20], top = 0, len = 0;
        if (i % 2 == 0) {
            /* generate valid balanced sequence */
            int open_left = pairs;
            while (open_left > 0 || top > 0) {
                if (top == 0 || (open_left > 0 && case_pick(rng, 0, 1) == 0)) {
                    int t = case_pick(rng, 1, 3);
                    stk[top++] = t;
                    seq[len++] = t;
                    open_left--;
                } else {
                    seq[len++] = -stk[--top];
                }
            }
        } else {
            len = pairs * 2;
            for (int k = 0; k < len; k++) {
                int t = case_pick(rng, 1, 3);
                seq[k] = case_pick(rng, 0, 1) ? t : -t;
            }
        }
        case_add(in, len);
        for (int k = 0; k < len; k++) case_add(in, seq[k]);
    }
}

static void parens_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int stk[24], top = 0;
    for (int k = 0; k < n; k++) {
        int t = in->v[1 + k];
        if (t > 0) {
            stk[top++] = t;
        } else {
            if (top == 0 || stk[top - 1] != -t) {
                snprintf(out, size, "0\n");
                return;
            }
            top--;
        }
    }
    snprintf(out, size, "%d\n", top == 0 ? 1 : 0);
}

/* --- 4. Binary Search (Easy) ------------------------------------------------- */
static void bsearch_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {6, 9, -1, 0, 3, 5, 9, 12}},
        {8, {6, 2, -1, 0, 3, 5, 9, 12}},
        {3, {1, 5, 5}},
        {3, {1, 4, 5}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 18);
        int32_t a[20];
        a[0] = case_pick(rng, -20, 0);
        for (int k = 1; k < n; k++) a[k] = a[k - 1] + case_pick(rng, 1, 7);
        int target = (i % 3 == 0) ? a[case_pick(rng, 0, n - 1)] + 1 : a[case_pick(rng, 0, n - 1)];
        case_add(in, n);
        case_add(in, target);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void bsearch_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], target = in->v[1];
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (in->v[2 + mid] == target) {
            snprintf(out, size, "%d\n", mid);
            return;
        }
        if (in->v[2 + mid] < target) lo = mid + 1;
        else hi = mid - 1;
    }
    snprintf(out, size, "-1\n");
}

/* --- 5. Maximum Subarray / Kadane (Easy) ------------------------------------- */
static void kadane_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, -2, 1, -3, 4, -1, 2}},
        {4, {3, -5, -2, -8}},
        {6, {5, 5, 4, -1, 7, 8}},
        {2, {1, -3}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 18), -20, 20);
    }
}

static void kadane_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int cur = in->v[1], best = in->v[1];
    for (int k = 1; k < n; k++) {
        int x = in->v[1 + k];
        cur = cur + x > x ? cur + x : x;
        if (cur > best) best = cur;
    }
    snprintf(out, size, "%d\n", best);
}

/* --- 6. Single Number / XOR (Easy) ------------------------------------------- */
static bool holds(const int32_t *a, int n, int32_t value)
{
    for (int k = 0; k < n; k++) {
        if (a[k] == value) return true;
    }
    return false;
}

static void single_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {3, 2, 2, 1}},
        {6, {5, 4, 1, 2, 1, 2}},
        {2, {1, 9}},
        {6, {5, -3, 7, -3, 9, 7}},
    };
    if (!FIXED(cases, i, in)) {
        int pairs = case_pick(rng, 1, 8);
        int n = pairs * 2 + 1;
        int32_t a[20];
        int unique = case_pick(rng, -50, 50);
        a[0] = unique;
        for (int k = 0; k < pairs; k++) {
            /* the brief promises exactly two of each: the next free value */
            int v = case_pick(rng, -50, 50);
            while (holds(a, 1 + 2 * k, v)) v++;
            a[1 + 2 * k] = v;
            a[2 + 2 * k] = v;
        }
        for (int k = n - 1; k > 0; k--) {
            int j = case_pick(rng, 0, k);
            int32_t t = a[k]; a[k] = a[j]; a[j] = t;
        }
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, a[k]);
    }
}

static void single_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], x = 0;
    for (int k = 0; k < n; k++) x ^= in->v[1 + k];
    snprintf(out, size, "%d\n", x);
}

/* --- 7. Climbing Stairs (Easy) ----------------------------------------------- */
static void stairs_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {1}}, {1, {2}}, {1, {3}}, {1, {5}}, {1, {10}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 30));
    }
}

static void stairs_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int a = 1, b = 1;
    for (int k = 2; k <= n; k++) {
        int c = a + b;
        a = b;
        b = c;
    }
    snprintf(out, size, "%d\n", b);
}

/* --- 8. Move Zeroes (Easy) --------------------------------------------------- */
static void move_zeros_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 0, 1, 0, 3, 12}},
        {2, {1, 0}},
        {5, {4, 0, 0, 2, 0}},
        {4, {3, 4, 5, 6}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 16);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 0, 2) == 0 ? 0 : case_pick(rng, -9, 20));
        }
    }
}

static void move_zeros_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int32_t res[24];
    int pos = 0;
    for (int k = 0; k < n; k++) {
        if (in->v[1 + k] != 0) res[pos++] = in->v[1 + k];
    }
    while (pos < n) res[pos++] = 0;
    case_print(res, n, out, size);
}

/* --- 9. Container With Most Water (Medium) ----------------------------------- */
static void water_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {7, 1, 8, 6, 2, 5, 4, 8}},
        {3, {2, 1, 1}},
        {6, {5, 4, 3, 2, 1, 4}},
        {5, {4, 1, 2, 1, 9}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 18), 0, 30);
    }
}

static void water_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int l = 0, r = n - 1, best = 0;
    while (l < r) {
        int hl = in->v[1 + l], hr = in->v[1 + r];
        int h = hl < hr ? hl : hr;
        int area = h * (r - l);
        if (area > best) best = area;
        if (hl < hr) l++; else r--;
    }
    snprintf(out, size, "%d\n", best);
}

/* --- 10. Product of Array Except Self (Medium) ------------------------------- */
static void prod_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 1, 2, 3, 4}},
        {6, {5, -1, 1, 0, -3, 3}},
        {4, {3, 0, 0, 5}},
        {3, {2, 3, -2}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 9);
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, -4, 5));
    }
}

static void prod_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int32_t res[24];
    for (int a = 0; a < n; a++) {
        int32_t p = 1;
        for (int b = 0; b < n; b++) {
            if (b != a) p *= in->v[1 + b];
        }
        res[a] = p;
    }
    case_print(res, n, out, size);
}

/* --- 11. House Robber (Medium) ----------------------------------------------- */
static void robber_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {4, 1, 2, 3, 1}},
        {6, {5, 2, 7, 9, 3, 1}},
        {5, {4, 2, 1, 1, 2}},
        {2, {1, 8}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 18), 0, 40);
    }
}

static void robber_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int prev2 = 0, prev1 = 0;
    for (int k = 0; k < n; k++) {
        int take = prev2 + in->v[1 + k];
        int cur = take > prev1 ? take : prev1;
        prev2 = prev1;
        prev1 = cur;
    }
    snprintf(out, size, "%d\n", prev1);
}

/* --- 12. Coin Change (Medium) ------------------------------------------------ */
static void coins_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {3, 11, 1, 2, 5}},
        {3, {1, 3, 2}},
        {3, {1, 0, 1}},
        {5, {3, 6, 1, 3, 4}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 5);
        int amount = case_pick(rng, 1, 45);
        case_add(in, n);
        case_add(in, amount);
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, 1, 12));
    }
}

static void coins_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], amount = in->v[1];
    int dp[64];
    for (int a = 0; a <= amount; a++) dp[a] = 999999;
    dp[0] = 0;
    for (int a = 1; a <= amount; a++) {
        for (int k = 0; k < n; k++) {
            int c = in->v[2 + k];
            if (c <= a && dp[a - c] + 1 < dp[a]) dp[a] = dp[a - c] + 1;
        }
    }
    snprintf(out, size, "%d\n", dp[amount] >= 999999 ? -1 : dp[amount]);
}

/* --- 13. Longest Increasing Subsequence (Medium) ----------------------------- */
static void lis_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 10, 9, 2, 5, 3, 7}},
        {7, {6, 0, 1, 0, 3, 2, 3}},
        {5, {4, 7, 7, 7, 7}},
        {2, {1, 4}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 2, 16), -10, 30);
    }
}

static void lis_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int dp[24], best = 0;
    for (int a = 0; a < n; a++) {
        dp[a] = 1;
        for (int b = 0; b < a; b++) {
            if (in->v[1 + b] < in->v[1 + a] && dp[b] + 1 > dp[a]) dp[a] = dp[b] + 1;
        }
        if (dp[a] > best) best = dp[a];
    }
    snprintf(out, size, "%d\n", best);
}

/* --- 14. Jump Game (Medium) -------------------------------------------------- */
static void jump_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 2, 3, 1, 1, 4}},
        {6, {5, 3, 2, 1, 0, 4}},
        {2, {1, 0}},
        {5, {4, 2, 0, 0, 1}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 16);
        case_add(in, n);
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, 0, 3));
    }
}

static void jump_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], reach = 0;
    for (int k = 0; k < n; k++) {
        if (k > reach) {
            snprintf(out, size, "0\n");
            return;
        }
        if (k + in->v[1 + k] > reach) reach = k + in->v[1 + k];
    }
    snprintf(out, size, "1\n");
}

/* --- 15. Subarray Sum Equals K (Medium) -------------------------------------- */
static void subk_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {5, {3, 2, 1, 1, 1}},
        {5, {3, 3, 1, 2, 3}},
        {6, {4, 0, 1, -1, 1, -1}},
        {4, {2, 5, 1, 2}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 16);
        int target = case_pick(rng, -5, 12);
        case_add(in, n);
        case_add(in, target);
        for (int k = 0; k < n; k++) case_add(in, case_pick(rng, -4, 6));
    }
}

static void subk_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], target = in->v[1], ans = 0;
    for (int a = 0; a < n; a++) {
        int sum = 0;
        for (int b = a; b < n; b++) {
            sum += in->v[2 + b];
            if (sum == target) ans++;
        }
    }
    snprintf(out, size, "%d\n", ans);
}

/* --- 16. Unique Paths (Medium) ----------------------------------------------- */
static void paths_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {3, 7}}, {2, {3, 2}}, {2, {1, 5}}, {2, {4, 4}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 10));
        case_add(in, case_pick(rng, 1, 10));
    }
}

static void paths_expect(const MissionInput *in, char *out, size_t size)
{
    int m = in->v[0], n = in->v[1];
    int dp[16][16];
    for (int r = 0; r < m; r++) {
        for (int c = 0; c < n; c++) {
            dp[r][c] = (r == 0 || c == 0) ? 1 : dp[r - 1][c] + dp[r][c - 1];
        }
    }
    snprintf(out, size, "%d\n", dp[m - 1][n - 1]);
}

/* --- 17. Trapping Rain Water (Hard) ------------------------------------------ */
static void trap_rain_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {6, 4, 2, 0, 3, 2, 5}},
        {8, {7, 0, 1, 0, 2, 1, 0, 1}},
        {4, {3, 2, 0, 2}},
        {4, {3, 1, 2, 3}},
    };
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 3, 18), 0, 15);
    }
}

static void trap_rain_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int l = 0, r = n - 1, lmax = 0, rmax = 0, water = 0;
    while (l < r) {
        int hl = in->v[1 + l], hr = in->v[1 + r];
        if (hl < hr) {
            if (hl >= lmax) lmax = hl; else water += lmax - hl;
            l++;
        } else {
            if (hr >= rmax) rmax = hr; else water += rmax - hr;
            r--;
        }
    }
    snprintf(out, size, "%d\n", water);
}

/* --- 18. Edit Distance / Levenshtein (Hard) ---------------------------------- */
/* Two integer sequences: lenA, lenB, A[0..lenA-1], B[0..lenB-1] */
static void edit_dist_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {7, {3, 2, 1, 2, 3, 1, 3}},
        {8, {3, 3, 1, 2, 3, 3, 2, 1}},
        {5, {0, 3, 4, 5, 6}},
        {6, {2, 2, 7, 8, 7, 8}},
    };
    if (!FIXED(cases, i, in)) {
        int la = case_pick(rng, 0, 9);
        int lb = case_pick(rng, 0, 9);
        case_add(in, la);
        case_add(in, lb);
        for (int k = 0; k < la; k++) case_add(in, case_pick(rng, 1, 5));
        for (int k = 0; k < lb; k++) case_add(in, case_pick(rng, 1, 5));
    }
}

static void edit_dist_expect(const MissionInput *in, char *out, size_t size)
{
    int la = in->v[0], lb = in->v[1];
    int dp[16][16];
    for (int a = 0; a <= la; a++) dp[a][0] = a;
    for (int b = 0; b <= lb; b++) dp[0][b] = b;
    for (int a = 1; a <= la; a++) {
        for (int b = 1; b <= lb; b++) {
            if (in->v[2 + a - 1] == in->v[2 + la + b - 1]) {
                dp[a][b] = dp[a - 1][b - 1];
            } else {
                int m = dp[a - 1][b] < dp[a][b - 1] ? dp[a - 1][b] : dp[a][b - 1];
                if (dp[a - 1][b - 1] < m) m = dp[a - 1][b - 1];
                dp[a][b] = 1 + m;
            }
        }
    }
    snprintf(out, size, "%d\n", dp[la][lb]);
}

/* --- 19. Jump Game II / Minimum Jumps (Hard) --------------------------------- */
static void min_jump_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 2, 3, 1, 1, 4}},
        {6, {5, 2, 3, 0, 1, 4}},
        {2, {1, 0}},
        {7, {6, 1, 2, 1, 1, 1, 1}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 16);
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            /* always >= 1 except last so end is guaranteed reachable */
            case_add(in, k == n - 1 ? 0 : case_pick(rng, 1, 4));
        }
    }
}

static void min_jump_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0];
    int jumps = 0, cur_end = 0, farthest = 0;
    for (int k = 0; k < n - 1; k++) {
        if (k + in->v[1 + k] > farthest) farthest = k + in->v[1 + k];
        if (k == cur_end) {
            jumps++;
            cur_end = farthest;
        }
    }
    snprintf(out, size, "%d\n", jumps);
}

/* --- 20. 0/1 Knapsack (Hard) ------------------------------------------------- */
/* Input: n, cap, w[0], v[0], w[1], v[1], ... (max n=10 -> 2 + 20 = 22 ints) */
static void knapsack_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {8, {3, 5, 1, 6, 2, 10, 3, 12}},
        {8, {3, 4, 4, 20, 2, 12, 2, 12}},
        {6, {2, 3, 5, 10, 4, 8}},
        {4, {1, 5, 3, 9}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 2, 9);
        int cap = case_pick(rng, 4, 24);
        case_add(in, n);
        case_add(in, cap);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 1, 10));
            case_add(in, case_pick(rng, 2, 30));
        }
    }
}

static void knapsack_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->v[0], cap = in->v[1];
    int dp[32] = {0};
    for (int k = 0; k < n; k++) {
        int w = in->v[2 + 2 * k];
        int val = in->v[2 + 2 * k + 1];
        for (int c = cap; c >= w; c--) {
            if (dp[c - w] + val > dp[c]) dp[c] = dp[c - w] + val;
        }
    }
    snprintf(out, size, "%d\n", dp[cap]);
}

/* --- Problem Catalog Table (8 Easy, 8 Medium, 4 Hard) ------------------------ */

static const CatalogProblem problems[CATALOG_PROBLEMS] = {
    /* 1. Two Sum */
    {
        .diff = CAT_EASY, .tags = CTAG_ARRAYS | CTAG_HASH, .complexity = "O(n) / O(n^2)",
        .example = {"Entrada: 4 9  2 7 11 15  ->  Saída: 0 1", "Input: 4 9  2 7 11 15  ->  Output: 0 1"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int alvo = ler();\n    int numeros[24];\n    for (int i = 0; i < n; i++) numeros[i] = ler();\n    // Imprima i j (i < j) com numeros[i] + numeros[j] == alvo, ou -1 -1\n    printf(\"-1 -1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int target = ler();\n    int nums[24];\n    for (int i = 0; i < n; i++) nums[i] = ler();\n    // Print i j (i < j) with nums[i] + nums[j] == target, or -1 -1\n    printf(\"-1 -1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_two_sum", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Soma de Dois", "Two Sum"},
            .brief = {
                "Leia n, alvo e n inteiros. Encontre um par de índices i < j cuja soma seja igual ao alvo e imprima 'i j' (ou '-1 -1').",
                "Read n, target, and n integers. Find a pair of indices i < j whose sum equals target and print 'i j' (or '-1 -1').",
            },
            .hint = {
                "Teste pares i < j em ordem lexicográfica (ou guarde valores vistos com deslocamento de índice).",
                "Check pairs i < j in lexicographical order (or store seen values with an index offset).",
            },
            .make = two_sum_make, .expect = two_sum_expect, .accepts = two_sum_accepts, .par = 260,
        },
    },
    /* 2. Stock */
    {
        .diff = CAT_EASY, .tags = CTAG_ARRAYS | CTAG_GREEDY, .complexity = "O(n)",
        .example = {"Entrada: 6  7 1 5 3 6 4  ->  Saída: 5", "Input: 6  7 1 5 3 6 4  ->  Output: 5"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int dias = ler();\n    int precos[24];\n    for (int i = 0; i < dias; i++) precos[i] = ler();\n    // Maior lucro comprando antes de vender (ou 0)\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int days = ler();\n    int prices[24];\n    for (int i = 0; i < days; i++) prices[i] = ler();\n    // Maximum profit buying before selling (or 0)\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_stock", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Lucro na Bolsa", "Best Time to Buy & Sell Stock"},
            .brief = {
                "Leia n e os preços de cada dia. Calcule o lucro máximo comprando em um dia e vendendo em um dia futuro (imprima 0 se não houver lucro).",
                "Read n and daily prices. Compute the maximum profit from buying on one day and selling on a later day (print 0 if no profit).",
            },
            .hint = {
                "Acompanhe o menor preço visto até agora; a cada dia teste (preco - minimo).",
                "Track the lowest price seen so far; each day test (price - min_price).",
            },
            .make = stock_make, .expect = stock_expect, .par = 220,
        },
    },
    /* 3. Valid Parentheses */
    {
        .diff = CAT_EASY, .tags = CTAG_STACK, .complexity = "O(n)",
        .example = {"Entrada: 6  1 2 -2 3 -3 -1  ->  Saída: 1", "Input: 6  1 2 -2 3 -3 -1  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    // 1/-1 = (), 2/-2 = [], 3/-3 = {}\n    int pilha[24];\n    int topo = 0;\n    for (int i = 0; i < n; i++) {\n        int simbolo = ler();\n        if (simbolo > 0) pilha[topo++] = simbolo;\n    }\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    // 1/-1 = (), 2/-2 = [], 3/-3 = {}\n    int stack[24];\n    int top = 0;\n    for (int i = 0; i < n; i++) {\n        int token = ler();\n        if (token > 0) stack[top++] = token;\n    }\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_parens", .act = 0, .concept = CONCEPT_STRUCTURES,
            .title = {"Parênteses Válidos", "Valid Parentheses"},
            .brief = {
                "Leia n símbolos: positivos abrem (1='(', 2='[', 3='{') e negativos fecham (-1=')', -2=']', -3='}'). Imprima 1 se estiver balanceado, 0 caso contrário.",
                "Read n tokens: positive opens (1='(', 2='[', 3='{') and negative closes (-1=')', -2=']', -3='}'). Print 1 if balanced, 0 otherwise.",
            },
            .hint = {
                "Empilhe positivos; ao ler um negativo t, o topo deve existir e valer -t. Ao final, topo == 0.",
                "Push positives; when reading negative t, stack top must exist and equal -t. At the end, top == 0.",
            },
            .make = parens_make, .expect = parens_expect, .par = 250,
        },
    },
    /* 4. Binary Search */
    {
        .diff = CAT_EASY, .tags = CTAG_BSEARCH | CTAG_ARRAYS, .complexity = "O(log n)",
        .example = {"Entrada: 6 9  -1 0 3 5 9 12  ->  Saída: 4", "Input: 6 9  -1 0 3 5 9 12  ->  Output: 4"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int alvo = ler();\n    int vetor[24];\n    for (int i = 0; i < n; i++) vetor[i] = ler();\n    // Use busca binária para imprimir o índice de alvo (ou -1)\n    printf(\"-1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int target = ler();\n    int arr[24];\n    for (int i = 0; i < n; i++) arr[i] = ler();\n    // Use binary search to print the index of target (or -1)\n    printf(\"-1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_bsearch", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Busca Binária", "Binary Search"},
            .brief = {
                "Leia n, alvo e n inteiros em ordem estritamente crescente. Imprima o índice do alvo ou -1 se não existir.",
                "Read n, target, and n strictly increasing integers. Print the index of target or -1 if absent.",
            },
            .hint = {
                "Mantenha esq = 0, dir = n - 1 e meio = esq + (dir - esq) / 2 enquanto esq <= dir.",
                "Keep lo = 0, hi = n - 1 and mid = lo + (hi - lo) / 2 while lo <= hi.",
            },
            .make = bsearch_make, .expect = bsearch_expect, .par = 190,
        },
    },
    /* 5. Maximum Subarray (Kadane) */
    {
        .diff = CAT_EASY, .tags = CTAG_DP | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 6  -2 1 -3 4 -1 2  ->  Saída: 5", "Input: 6  -2 1 -3 4 -1 2  ->  Output: 5"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int valores[24];\n    for (int i = 0; i < n; i++) valores[i] = ler();\n    // Maior soma de subvetor contíguo não-vazio (Kadane)\n    printf(\"%d\\n\", valores[0]);\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int nums[24];\n    for (int i = 0; i < n; i++) nums[i] = ler();\n    // Largest sum of a non-empty contiguous subarray (Kadane)\n    printf(\"%d\\n\", nums[0]);\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_kadane", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Subvetor Máximo (Kadane)", "Maximum Subarray (Kadane)"},
            .brief = {
                "Leia n e n inteiros (podem ser negativos). Imprima a maior soma possível de um subvetor contíguo com ao menos 1 elemento.",
                "Read n and n integers (may be negative). Print the largest possible sum of a contiguous non-empty subarray.",
            },
            .hint = {
                "A cada elemento x: atual = max(x, atual + x) e melhor = max(melhor, atual).",
                "At each element x: cur = max(x, cur + x) and best = max(best, cur).",
            },
            .make = kadane_make, .expect = kadane_expect, .par = 220,
        },
    },
    /* 6. Single Number (XOR) */
    {
        .diff = CAT_EASY, .tags = CTAG_BITWISE | CTAG_ARRAYS, .complexity = "O(n) / O(1) mem",
        .example = {"Entrada: 5  4 1 2 1 2  ->  Saída: 4", "Input: 5  4 1 2 1 2  ->  Output: 4"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int unico = 0;\n    for (int i = 0; i < n; i++) {\n        int numero = ler();\n        if (numero == 0) unico = 0;\n    }\n    printf(\"%d\\n\", unico);\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int unique = 0;\n    for (int i = 0; i < n; i++) {\n        int num = ler();\n        if (num == 0) unique = 0;\n    }\n    printf(\"%d\\n\", unique);\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_single", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"Número Único", "Single Number"},
            .brief = {
                "Leia n e n inteiros. Todo valor aparece exatamente duas vezes, exceto um único elemento. Imprima-o.",
                "Read n and n integers. Every value appears twice except for one single element. Print it.",
            },
            .hint = {
                "Use XOR (^): a ^ a == 0 e a ^ 0 == a. Acumule unico ^= numero!",
                "Use XOR (^): a ^ a == 0 and a ^ 0 == a. Accumulate unique ^= num!",
            },
            .make = single_make, .expect = single_expect, .par = 150,
        },
    },
    /* 7. Climbing Stairs */
    {
        .diff = CAT_EASY, .tags = CTAG_DP | CTAG_MATH, .complexity = "O(n)",
        .example = {"Entrada: 5  ->  Saída: 8", "Input: 5  ->  Output: 8"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int degraus = ler();\n    // Formas de subir 'degraus' dando passos de 1 ou 2\n    printf(\"%d\\n\", degraus);\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int stairs = ler();\n    // Distinct ways to climb 'stairs' taking 1 or 2 steps\n    printf(\"%d\\n\", stairs);\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_stairs", .act = 0, .concept = CONCEPT_LOOPS,
            .title = {"Degraus da Escada", "Climbing Stairs"},
            .brief = {
                "Leia n (1 <= n <= 30). Você sobe 1 ou 2 degraus por vez. De quantas formas distintas é possível chegar ao topo?",
                "Read n (1 <= n <= 30). You can climb 1 or 2 steps at a time. In how many distinct ways can you reach the top?",
            },
            .hint = {
                "f(1)=1, f(2)=2, f(k)=f(k-1)+f(k-2). Mantenha apenas os dois últimos valores em um laço!",
                "f(1)=1, f(2)=2, f(k)=f(k-1)+f(k-2). Keep just the last two values in a loop!",
            },
            .make = stairs_make, .expect = stairs_expect, .par = 220,
        },
    },
    /* 8. Move Zeroes */
    {
        .diff = CAT_EASY, .tags = CTAG_TWOPTR | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 5  0 1 0 3 12  ->  Saída: 1 3 12 0 0", "Input: 5  0 1 0 3 12  ->  Output: 1 3 12 0 0"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int lista[24];\n    for (int i = 0; i < n; i++) lista[i] = ler();\n    // Mova os zeros para o fim mantendo a ordem dos não-zeros\n    for (int i = 0; i < n; i++) printf(\"%d \", lista[i]);\n    printf(\"\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int nums[24];\n    for (int i = 0; i < n; i++) nums[i] = ler();\n    // Move zeroes to the end preserving non-zero order\n    for (int i = 0; i < n; i++) printf(\"%d \", nums[i]);\n    printf(\"\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_move_zeros", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Compactar Zeros", "Move Zeroes"},
            .brief = {
                "Leia n e n inteiros. Imprima o vetor com todos os zeros movidos para o final, preservando a ordem relativa dos demais elementos.",
                "Read n and n integers. Print the array with all zeroes moved to the end while keeping non-zero elements in relative order.",
            },
            .hint = {
                "Use um ponteiro de escrita 'pos = 0': copie cada elemento != 0 para lista[pos++] e depois preencha o resto com 0.",
                "Use a write pointer 'pos = 0': copy each non-zero to nums[pos++], then fill the remaining slots with 0.",
            },
            .make = move_zeros_make, .expect = move_zeros_expect, .par = 280,
        },
    },
    /* 9. Container With Most Water (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_TWOPTR | CTAG_GREEDY, .complexity = "O(n)",
        .example = {"Entrada: 7  1 8 6 2 5 4 8  ->  Saída: 40", "Input: 7  1 8 6 2 5 4 8  ->  Output: 40"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int alturas[24];\n    for (int i = 0; i < n; i++) alturas[i] = ler();\n    // Maior área min(alturas[esq], alturas[dir]) * (dir - esq)\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int heights[24];\n    for (int i = 0; i < n; i++) heights[i] = ler();\n    // Max area min(heights[left], heights[right]) * (right - left)\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_water", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Recipiente com Mais Água", "Container With Most Water"},
            .brief = {
                "Leia n e as alturas h[0..n-1] de barras verticais. Encontre duas barras que retenham a maior área de água possível.",
                "Read n and heights h[0..n-1] of vertical lines. Find two lines that together hold the largest area of water.",
            },
            .hint = {
                "Dois ponteiros nas pontas (esq=0, dir=n-1): avance sempre o lado mais baixo!",
                "Two pointers from both ends (left=0, right=n-1): always advance the shorter wall!",
            },
            .make = water_make, .expect = water_expect, .par = 260,
        },
    },
    /* 10. Product Except Self (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_PREFIX | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 4  1 2 3 4  ->  Saída: 24 12 8 6", "Input: 4  1 2 3 4  ->  Output: 24 12 8 6"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int nums[24], saida[24];\n    for (int i = 0; i < n; i++) { nums[i] = ler(); saida[i] = 1; }\n    // Produto de todos exceto nums[i] (cuidado com zeros!)\n    for (int i = 0; i < n; i++) printf(\"%d \", saida[i]);\n    printf(\"\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int nums[24], out[24];\n    for (int i = 0; i < n; i++) { nums[i] = ler(); out[i] = 1; }\n    // Product of all elements except nums[i] (watch out for zeroes!)\n    for (int i = 0; i < n; i++) printf(\"%d \", out[i]);\n    printf(\"\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_prod_except", .act = 0, .concept = CONCEPT_ARRAYS,
            .title = {"Produto Exceto Si Mesmo", "Product of Array Except Self"},
            .brief = {
                "Leia n e n inteiros. Para cada posição i, imprima o produto de todos os outros elementos sem usar divisão.",
                "Read n and n integers. For each index i, print the product of every other element without using division.",
            },
            .hint = {
                "Passe da esquerda para a direita guardando o produto prefixo, depois da direita para a esquerda multiplicando pelo sufixo.",
                "Sweep left-to-right storing prefix products, then right-to-left multiplying by suffix products.",
            },
            .make = prod_make, .expect = prod_expect, .par = 260,
        },
    },
    /* 11. House Robber (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP, .complexity = "O(n)",
        .example = {"Entrada: 5  2 7 9 3 1  ->  Saída: 12", "Input: 5  2 7 9 3 1  ->  Output: 12"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int casas[24];\n    for (int i = 0; i < n; i++) casas[i] = ler();\n    // Soma máxima sem escolher duas casas vizinhas\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int houses[24];\n    for (int i = 0; i < n; i++) houses[i] = ler();\n    // Maximum sum without picking two adjacent houses\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_robber", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Assalto às Casas", "House Robber"},
            .brief = {
                "Leia n e os valores de n casas em fila. Calcule a soma máxima sem escolher duas posições adjacentes.",
                "Read n and values of n houses in a row. Compute the maximum sum without choosing two adjacent positions.",
            },
            .hint = {
                "dp[i] = max(dp[i-1], dp[i-2] + casas[i]). Bastam duas variáveis (anterior1 e anterior2)!",
                "dp[i] = max(dp[i-1], dp[i-2] + houses[i]). Only two variables (prev1 and prev2) are needed!",
            },
            .make = robber_make, .expect = robber_expect, .par = 220,
        },
    },
    /* 12. Coin Change (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP, .complexity = "O(n * alvo)",
        .example = {"Entrada: 3 11  1 2 5  ->  Saída: 3", "Input: 3 11  1 2 5  ->  Output: 3"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int qtd = ler();\n    int valor = ler();\n    int moedas[16];\n    for (int i = 0; i < qtd; i++) moedas[i] = ler();\n    // Mínimo de moedas para formar 'valor', ou -1 se impossível\n    printf(\"-1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int count = ler();\n    int amount = ler();\n    int coins[16];\n    for (int i = 0; i < count; i++) coins[i] = ler();\n    // Fewest coins to make 'amount', or -1 if impossible\n    printf(\"-1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_coins", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Troco Mínimo", "Coin Change"},
            .brief = {
                "Leia qtd de tipos de moeda, o valor desejado (<= 50) e as moedas disponíveis (estoque infinito). Imprima o menor número de moedas ou -1.",
                "Read number of coin types, target amount (<= 50), and coin values (unlimited supply). Print the minimum coin count or -1.",
            },
            .hint = {
                "DP bottom-up: dp[0]=0, demais=9999. Para cada a de 1..valor e cada moeda c <= a: dp[a] = min(dp[a], dp[a-c]+1).",
                "Bottom-up DP: dp[0]=0, rest=9999. For each a in 1..amount and coin c <= a: dp[a] = min(dp[a], dp[a-c]+1).",
            },
            .make = coins_make, .expect = coins_expect, .par = 1200,
        },
    },
    /* 13. Longest Increasing Subsequence (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP | CTAG_BSEARCH, .complexity = "O(n^2) / O(n log n)",
        .example = {"Entrada: 6  10 9 2 5 3 7  ->  Saída: 3", "Input: 6  10 9 2 5 3 7  ->  Output: 3"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int seq[24];\n    for (int i = 0; i < n; i++) seq[i] = ler();\n    // Comprimento da maior subsequência estritamente crescente\n    printf(\"1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int seq[24];\n    for (int i = 0; i < n; i++) seq[i] = ler();\n    // Length of the longest strictly increasing subsequence\n    printf(\"1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_lis", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Maior Subsequência Crescente", "Longest Increasing Subsequence"},
            .brief = {
                "Leia n e n inteiros. Calcule o comprimento da maior subsequência (não precisa ser contígua) estritamente crescente.",
                "Read n and n integers. Compute the length of the longest strictly increasing subsequence (not necessarily contiguous).",
            },
            .hint = {
                "dp[i] = 1 + max(dp[j]) para todo j < i com seq[j] < seq[i]. Ou use vetor 'caudas' com busca binária!",
                "dp[i] = 1 + max(dp[j]) over all j < i with seq[j] < seq[i]. Or use a tails array with binary search!",
            },
            .make = lis_make, .expect = lis_expect, .par = 650,
        },
    },
    /* 14. Jump Game (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_GREEDY | CTAG_ARRAYS, .complexity = "O(n)",
        .example = {"Entrada: 5  2 3 1 1 4  ->  Saída: 1", "Input: 5  2 3 1 1 4  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int saltos[24];\n    for (int i = 0; i < n; i++) saltos[i] = ler();\n    // Imprima 1 se dá para alcançar o índice n - 1, senão 0\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int jumps[24];\n    for (int i = 0; i < n; i++) jumps[i] = ler();\n    // Print 1 if index n - 1 is reachable, otherwise 0\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_jump", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Jogo dos Saltos", "Jump Game"},
            .brief = {
                "Leia n e n inteiros onde saltos[i] é o alcance máximo a partir de i. Começando em 0, imprima 1 se é possível alcançar n-1, ou 0.",
                "Read n and n integers where jumps[i] is the max jump length from i. Starting at 0, print 1 if index n-1 is reachable, else 0.",
            },
            .hint = {
                "Mantenha o maior índice alcançável 'alcance'. Se i > alcance, pare com 0; senão atualize alcance = max(alcance, i + saltos[i]).",
                "Track the farthest reachable index 'reach'. If i > reach, return 0; else update reach = max(reach, i + jumps[i]).",
            },
            .make = jump_make, .expect = jump_expect, .par = 220,
        },
    },
    /* 15. Subarray Sum Equals K (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_PREFIX | CTAG_ARRAYS, .complexity = "O(n) / O(n^2)",
        .example = {"Entrada: 3 2  1 1 1  ->  Saída: 2", "Input: 3 2  1 1 1  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int alvo = ler();\n    int vetor[24];\n    for (int i = 0; i < n; i++) vetor[i] = ler();\n    // Quantos subvetores contíguos têm soma exatamente igual a alvo\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int target = ler();\n    int nums[24];\n    for (int i = 0; i < n; i++) nums[i] = ler();\n    // Count contiguous subarrays whose sum equals target\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_subarray_k", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Subvetores com Soma K", "Subarray Sum Equals K"},
            .brief = {
                "Leia n, alvo k e n inteiros (podem ser negativos). Conte quantos subvetores contíguos têm soma igual a k.",
                "Read n, target k, and n integers (may be negative). Count how many contiguous subarrays sum to k.",
            },
            .hint = {
                "Somas prefixas: soma(a..b) == prefixo[b+1] - prefixo[a]. Conte quantas vezes (soma_atual - alvo) já apareceu!",
                "Prefix sums: sum(a..b) == prefix[b+1] - prefix[a]. Count how many times (cur_sum - target) occurred earlier!",
            },
            .make = subk_make, .expect = subk_expect, .par = 650,
        },
    },
    /* 16. Unique Paths (Medium) */
    {
        .diff = CAT_MEDIUM, .tags = CTAG_DP | CTAG_MATH, .complexity = "O(m * n)",
        .example = {"Entrada: 3 7  ->  Saída: 28", "Input: 3 7  ->  Output: 28"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int linhas = ler();\n    int colunas = ler();\n    // Caminhos de (0,0) até (linhas-1, colunas-1) indo só para baixo ou direita\n    printf(\"1\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int rows = ler();\n    int cols = ler();\n    // Paths from (0,0) to (rows-1, cols-1) moving only down or right\n    printf(\"1\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_unique_paths", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Caminhos na Grade", "Unique Paths"},
            .brief = {
                "Leia linhas (m) e colunas (n), ambos <= 10. Quantos caminhos distintos existem de (0,0) até (m-1,n-1) movendo-se apenas para direita ou para baixo?",
                "Read rows (m) and cols (n), both <= 10. How many distinct paths exist from (0,0) to (m-1,n-1) moving only right or down?",
            },
            .hint = {
                "Na primeira linha e primeira coluna há 1 caminho; nas demais, dp[r][c] = dp[r-1][c] + dp[r][c-1].",
                "First row and column have 1 path; everywhere else dp[r][c] = dp[r-1][c] + dp[r][c-1].",
            },
            .make = paths_make, .expect = paths_expect, .par = 450,
        },
    },
    /* 17. Trapping Rain Water (Hard) */
    {
        .diff = CAT_HARD, .tags = CTAG_TWOPTR | CTAG_STACK, .complexity = "O(n)",
        .example = {"Entrada: 6  4 2 0 3 2 5  ->  Saída: 9", "Input: 6  4 2 0 3 2 5  ->  Output: 9"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int barras[24];\n    for (int i = 0; i < n; i++) barras[i] = ler();\n    // Total de unidades de água retidas entre as barras\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int height[24];\n    for (int i = 0; i < n; i++) height[i] = ler();\n    // Total units of rain water trapped between bars\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_trap_rain", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Água da Chuva", "Trapping Rain Water"},
            .brief = {
                "Leia n e n alturas não-negativas de um mapa de elevação. Calcule quanta água fica retida após a chuva.",
                "Read n and n non-negative heights of an elevation map. Compute how much rain water is trapped.",
            },
            .hint = {
                "Na posição i, a água é min(max_esq[i], max_dir[i]) - h[i]. Com dois ponteiros (esq, dir, max_esq, max_dir), resolve em O(n) e O(1) de espaço!",
                "At index i, water is min(max_left[i], max_right[i]) - h[i]. Two pointers (left, right, max_l, max_r) solve it in O(n) time and O(1) space!",
            },
            .make = trap_rain_make, .expect = trap_rain_expect, .par = 320,
        },
    },
    /* 18. Edit Distance (Hard) */
    {
        .diff = CAT_HARD, .tags = CTAG_DP, .complexity = "O(la * lb)",
        .example = {"Entrada: 3 2  1 2 3  1 3  ->  Saída: 1", "Input: 3 2  1 2 3  1 3  ->  Output: 1"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int tam_a = ler(), tam_b = ler();\n    int seq_a[16], seq_b[16];\n    for (int i = 0; i < tam_a; i++) seq_a[i] = ler();\n    for (int i = 0; i < tam_b; i++) seq_b[i] = ler();\n    // Mínimo de inserções, remoções ou substituições para transformar seq_a em seq_b\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int len_a = ler(), len_b = ler();\n    int seq_a[16], seq_b[16];\n    for (int i = 0; i < len_a; i++) seq_a[i] = ler();\n    for (int i = 0; i < len_b; i++) seq_b[i] = ler();\n    // Minimum insertions, deletions, or substitutions to turn seq_a into seq_b\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_edit_dist", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Distância de Edição", "Edit Distance (Levenshtein)"},
            .brief = {
                "Leia tam_a, tam_b (<= 10) e duas sequências de códigos. Imprima o número mínimo de inserções, remoções ou substituições para igualá-las.",
                "Read len_a, len_b (<= 10) and two code sequences. Print the minimum insertions, deletions, or substitutions to turn A into B.",
            },
            .hint = {
                "Tabela dp[a][b]: se iguais, dp[a-1][b-1]; senão 1 + min(dp[a-1][b], dp[a][b-1], dp[a-1][b-1]).",
                "Table dp[a][b]: if equal, dp[a-1][b-1]; else 1 + min(dp[a-1][b], dp[a][b-1], dp[a-1][b-1]).",
            },
            .make = edit_dist_make, .expect = edit_dist_expect, .par = 1100,
        },
    },
    /* 19. Jump Game II (Hard) */
    {
        .diff = CAT_HARD, .tags = CTAG_GREEDY | CTAG_DP, .complexity = "O(n)",
        .example = {"Entrada: 5  2 3 1 1 4  ->  Saída: 2", "Input: 5  2 3 1 1 4  ->  Output: 2"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int saltos[24];\n    for (int i = 0; i < n; i++) saltos[i] = ler();\n    // Menor número de saltos para chegar ao índice n - 1\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int jumps[24];\n    for (int i = 0; i < n; i++) jumps[i] = ler();\n    // Minimum number of jumps to reach index n - 1\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_min_jump", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Saltos Mínimos", "Jump Game II"},
            .brief = {
                "Leia n e n alcances de salto (o final é sempre alcançável). Imprima o número mínimo de saltos para ir do índice 0 até n - 1.",
                "Read n and n jump lengths (the end is always reachable). Print the minimum number of jumps from index 0 to n - 1.",
            },
            .hint = {
                "BFS implícita / Guloso: acompanhe 'fim_atual' e 'mais_longe'. Quando i == fim_atual (i < n-1), incremente saltos e defina fim_atual = mais_longe.",
                "Implicit BFS / Greedy: track 'cur_end' and 'farthest'. When i == cur_end (i < n-1), increment jumps and set cur_end = farthest.",
            },
            .make = min_jump_make, .expect = min_jump_expect, .par = 260,
        },
    },
    /* 20. 0/1 Knapsack (Hard) */
    {
        .diff = CAT_HARD, .tags = CTAG_DP, .complexity = "O(n * W)",
        .example = {"Entrada: 3 5  (1,6) (2,10) (3,12)  ->  Saída: 22", "Input: 3 5  (1,6) (2,10) (3,12)  ->  Output: 22"},
        .starter_lang = {
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int capacidade = ler();\n    int peso[12], valor[12];\n    for (int i = 0; i < n; i++) {\n        peso[i] = ler();\n        valor[i] = ler();\n    }\n    // Valor máximo levando cada item no máximo uma vez (peso total <= capacidade)\n    printf(\"0\\n\");\n    return 0;\n}\n",
            "#include <stdio.h>\n\nint main(void) {\n    int n = ler();\n    int capacity = ler();\n    int weight[12], value[12];\n    for (int i = 0; i < n; i++) {\n        weight[i] = ler();\n        value[i] = ler();\n    }\n    // Maximum value taking each item at most once (total weight <= capacity)\n    printf(\"0\\n\");\n    return 0;\n}\n",
        },
        .mission = {
            .id = "cp_knapsack", .act = 0, .concept = CONCEPT_ALGORITHMS,
            .title = {"Mochila 0/1", "0/1 Knapsack"},
            .brief = {
                "Leia n (<= 10), capacidade W (<= 24) e n pares (peso, valor). Cada item pode ser usado 0 ou 1 vez. Imprima o valor máximo transportável.",
                "Read n (<= 10), capacity W (<= 24), and n pairs (weight, value). Each item can be used 0 or 1 times. Print the maximum value.",
            },
            .hint = {
                "DP 1D decrescente: para cada item (p, v), percorra c = capacidade até p descendo: dp[c] = max(dp[c], dp[c-p] + v).",
                "1D reverse DP: for each item (w, v), iterate c = capacity down to w: dp[c] = max(dp[c], dp[c-w] + v).",
            },
            .make = knapsack_make, .expect = knapsack_expect, .par = 950,
        },
    },
};

static const CatalogAchievement achievements[CATALOG_ACHIEVEMENTS] = {
    {"first_ac", {"Primeiro AC", "First AC"}, {"Resolveu o primeiro problema do Catálogo.", "Solved your first Catalog problem."}},
    {"warmup", {"Aquecimento Completo", "Warm-Up Complete"}, {"Completou todos os 8 problemas Fáceis.", "Cleared all 8 Easy problems."}},
    {"competitor", {"Competidor", "Competitor"}, {"Completou 4 problemas Médios.", "Cleared 4 Medium problems."}},
    {"specialist", {"Especialista", "Specialist"}, {"Completou todos os 8 problemas Médios.", "Cleared all 8 Medium problems."}},
    {"master", {"Mestre Algorítmico", "Algorithm Master"}, {"Resolveu seu primeiro problema Difícil.", "Solved your first Hard problem."}},
    {"grandmaster", {"Grão-Mestre do Setor 7", "Sector 7 Grandmaster"}, {"Completou todos os 4 problemas Difíceis.", "Cleared all 4 Hard problems."}},
    {"par_star", {"Eficiência Cirúrgica", "Surgical Efficiency"}, {"Passou 5 problemas dentro do par de passos.", "Beat the step par on 5 problems."}},
    {"full_cat", {"Catálogo 100%", "Full Catalog"}, {"Completou todos os 20 desafios clássicos!", "Completed all 20 classic challenges!"}},
};

static const char *const tag_names[CATALOG_TAG_COUNT][LANG_COUNT] = {
    {"Vetores", "Arrays"},
    {"Dois Ponteiros", "Two Pointers"},
    {"Hash/Freq", "Hash/Freq"},
    {"Pilha", "Stack"},
    {"Busca Binária", "Binary Search"},
    {"Prefixos", "Prefix Sum"},
    {"Guloso", "Greedy"},
    {"PD", "DP"},
    {"Matemática", "Math"},
    {"Bits", "Bitwise"},
};

static CatalogProgress prog;
static bool prog_loaded;

int catalog_count(void) { return CATALOG_PROBLEMS; }

const CatalogProblem *catalog_at(int i)
{
    return (i >= 0 && i < CATALOG_PROBLEMS) ? &problems[i] : &problems[0];
}

int catalog_find(const char *id)
{
    if (id == NULL) return -1;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (strcmp(problems[i].mission.id, id) == 0) return i;
    }
    return -1;
}

const char *catalog_diff_name(CatalogDiff d, Lang lang)
{
    static const char *const names[CAT_DIFF_COUNT][LANG_COUNT] = {
        {"Fácil", "Easy"},
        {"Médio", "Medium"},
        {"Difícil", "Hard"},
    };
    return (d >= 0 && d < CAT_DIFF_COUNT) ? names[d][lang] : "?";
}

const char *catalog_tag_name(int tag_index, Lang lang)
{
    return (tag_index >= 0 && tag_index < CATALOG_TAG_COUNT) ? tag_names[tag_index][lang] : "?";
}

void catalog_format_tags(unsigned tags, Lang lang, char *out, size_t size)
{
    if (out == NULL || size == 0) return;
    out[0] = 0;
    size_t used = 0;
    for (int i = 0; i < CATALOG_TAG_COUNT; i++) {
        if ((tags & (1u << i)) == 0) continue;
        int n = snprintf(out + used, size - used, "%s[%s]", used ? " " : "", tag_names[i][lang]);
        if (n < 0 || (size_t)n >= size - used) break;
        used += (size_t)n;
    }
}

int catalog_achievement_count(void) { return CATALOG_ACHIEVEMENTS; }

const CatalogAchievement *catalog_achievement_at(int i)
{
    return (i >= 0 && i < CATALOG_ACHIEVEMENTS) ? &achievements[i] : &achievements[0];
}

static unsigned compute_achievements(const CatalogProgress *p)
{
    int total = 0, easy = 0, med = 0, hard = 0, par_ok = 0;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (!p->entry[i].solved) continue;
        total++;
        if (problems[i].diff == CAT_EASY) easy++;
        else if (problems[i].diff == CAT_MEDIUM) med++;
        else if (problems[i].diff == CAT_HARD) hard++;
        if (p->entry[i].under_par) par_ok++;
    }
    unsigned mask = 0;
    if (total >= 1) mask |= 1u << 0;
    if (easy >= 8) mask |= 1u << 1;
    if (med >= 4) mask |= 1u << 2;
    if (med >= 8) mask |= 1u << 3;
    if (hard >= 1) mask |= 1u << 4;
    if (hard >= 4) mask |= 1u << 5;
    if (par_ok >= 5) mask |= 1u << 6;
    if (total >= CATALOG_PROBLEMS) mask |= 1u << 7;
    return mask;
}

typedef struct {
    CatalogProgress parsed;
    bool future_version;
} CatalogParseCtx;

static bool catalog_parse_record(void *ctx_ptr, char *buf)
{
    CatalogParseCtx *ctx = ctx_ptr;
    memset(&ctx->parsed, 0, sizeof ctx->parsed);
    ctx->parsed.filter_diff = -1;
    ctx->parsed.filter_tag = -1;
    ctx->parsed.active = -1;
    bool recognized = false;

    for (char *line = buf; *line; ) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\r') line[len - 1] = 0;

        int ver = 0;
        char id[64];
        int best = 0, par_ok = 0;
        if (line[0] == 0) {
            /* skip blank */
        } else if (strcmp(line, "# RatOS catalog") == 0) {
            recognized = true;
        } else if (line[0] == '#' || strncmp(line, "end ", 4) == 0) {
            /* ignore comments and sealed trailer */
        } else if (sscanf(line, "version %d", &ver) == 1) {
            if (ver < 1 || ver > CATALOG_FORMAT) {
                if (ver > CATALOG_FORMAT) ctx->future_version = true;
                return false;
            }
            recognized = true;
        } else if (sscanf(line, "done %63s %d %d", id, &best, &par_ok) == 3) {
            if (best < 0 || best > 1000000 || (par_ok != 0 && par_ok != 1)) {
                return false;
            }
            int idx = catalog_find(id);
            if (idx >= 0) {
                ctx->parsed.entry[idx].solved = true;
                ctx->parsed.entry[idx].best_steps = best;
                ctx->parsed.entry[idx].under_par = par_ok != 0;
            }
            recognized = true;
        } else {
            return false;
        }
        if (!nl) break;
        line = nl + 1;
    }
    if (!recognized) return false;
    ctx->parsed.unlocked_mask = compute_achievements(&ctx->parsed);
    return true;
}

static void catalog_load(void)
{
    memset(&prog, 0, sizeof prog);
    prog.filter_diff = -1;
    prog.filter_tag = -1;
    prog.active = -1;
    prog_loaded = true;
    char path[SAVE_PATH_BYTES];
    char buf[4096];
    int source = 0;
    CatalogParseCtx ctx;
    memset(&ctx, 0, sizeof ctx);
    if (!save_file_path("catalogo.dat", path, sizeof path)) {
        return;
    }
    if (file_load_record_from(path, buf, sizeof buf, catalog_parse_record, &ctx, &source)) {
        if (source > 0) saves_note_recovery();
        prog = ctx.parsed;
    }
    /* A newer game wrote the file: an older .bak may show the progress,
     * but nothing may be written over the newer record. */
    prog.incompatible = ctx.future_version;
}

CatalogProgress *catalog_progress(void)
{
    if (!prog_loaded) catalog_load();
    return &prog;
}

bool catalog_save(void)
{
    if (!prog_loaded || prog.incompatible) return false;
    char path[SAVE_PATH_BYTES];
    if (!save_file_path("catalogo.dat", path, sizeof path)) return false;
    char buf[4096];
    int n = snprintf(buf, sizeof buf, "# RatOS catalog\nversion %d\n", CATALOG_FORMAT);
    if (n < 0 || (size_t)n >= sizeof buf) {
        prog.write_failed = true;
        return false;
    }
    size_t used = (size_t)n;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (!prog.entry[i].solved) continue;
        n = snprintf(buf + used, sizeof buf - used, "done %s %d %d\n",
                     problems[i].mission.id, prog.entry[i].best_steps, prog.entry[i].under_par ? 1 : 0);
        if (n < 0 || (size_t)n >= sizeof buf - used) {
            prog.write_failed = true;
            return false;
        }
        used += (size_t)n;
    }
    bool ok = file_write_record(path, buf);
    prog.write_failed = !ok;
    return ok;
}

void catalog_forget(void)
{
    memset(&prog, 0, sizeof prog);
    prog.filter_diff = -1;
    prog.filter_tag = -1;
    prog.active = -1;
    prog_loaded = false;
}

int catalog_active(void)
{
    return catalog_progress()->active;
}

void catalog_set_active(int index)
{
    CatalogProgress *p = catalog_progress();
    p->active = (index >= 0 && index < CATALOG_PROBLEMS) ? index : -1;
}

unsigned catalog_record_pass(CatalogProgress *p, int index, int steps)
{
    if (p == NULL || index < 0 || index >= CATALOG_PROBLEMS) return 0;
    unsigned before = p->unlocked_mask;
    CatalogEntry *e = &p->entry[index];
    e->solved = true;
    if (e->best_steps == 0 || steps < e->best_steps) {
        e->best_steps = steps;
    }
    if (steps <= problems[index].mission.par) {
        e->under_par = true;
    }
    p->unlocked_mask = compute_achievements(p);
    catalog_save();
    return p->unlocked_mask & ~before;
}

int catalog_solved_count(const CatalogProgress *p, int diff_filter)
{
    int n = 0;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (!p->entry[i].solved) continue;
        if (diff_filter >= 0 && (int)problems[i].diff != diff_filter) continue;
        n++;
    }
    return n;
}

int catalog_achievement_unlocked_count(const CatalogProgress *p)
{
    int n = 0;
    for (int i = 0; i < CATALOG_ACHIEVEMENTS; i++) {
        if (p->unlocked_mask & (1u << i)) n++;
    }
    return n;
}

void catalog_file_name(int index, char *out, size_t size)
{
    snprintf(out, size, "cat-%s.c", catalog_at(index)->mission.id);
}
