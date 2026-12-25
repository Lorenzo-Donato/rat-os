#include "vm/pp_expr.h"

#include <stdbool.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* A recursive descent over the text, with C's precedence: ?: || && | ^ &
 * == != < <= > >= << >> + - * / %, unary ! ~ + -, parentheses and numbers.
 * Arithmetic wraps in 64 bits like the VM's int in 32, and a division by
 * zero is told apart from a malformed expression. */

static const char *p;
static PpError error;

static void skip(void)
{
    while (*p == ' ' || *p == '\t') {
        p++;
    }
}

static bool accept(const char *op)
{
    skip();
    const size_t n = strlen(op);
    if (strncmp(p, op, n) != 0) {
        return false;
    }
    p += n;
    return true;
}

/* A single & or |: not the first of && or ||, which a lower level owns. */
static bool accept_bit(char c)
{
    skip();
    if (p[0] != c || p[1] == c) {
        return false;
    }
    p++;
    return true;
}

static bool expect(const char *op)
{
    if (accept(op)) {
        return true;
    }
    error = PP_BAD;
    return false;
}

static bool expression(long long *v);

static bool is_letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static long long read_number(void)
{
    char *end;
    const unsigned long long n = strtoull(p, &end, 0);
    p = end;
    while (*p == 'u' || *p == 'U' || *p == 'l' || *p == 'L') {
        p++;
    }
    return (long long)n;
}

/* From the opening quote, with something after it. */
static long long read_character(void)
{
    int c = (unsigned char)p[1];
    p += 2;
    if (c == '\\' && *p != 0) {
        c = *p++;
        c = c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == '0' ? 0 : c;
    }
    if (*p == '\'') {
        p++;
    }
    return c;
}

static bool primary(long long *v)
{
    skip();
    if (accept("(")) {
        return expression(v) && expect(")");
    }
    if (is_digit(*p)) {
        *v = read_number();
        return true;
    }
    if (*p == '\'' && p[1] != 0) {
        *v = read_character();
        return true;
    }
    if (is_letter(*p)) {
        /* one that the macros did not take: 0, as C says */
        while (is_letter(*p) || is_digit(*p)) {
            p++;
        }
        *v = 0;
        return true;
    }
    error = PP_BAD;
    return false;
}

static bool unary(long long *v)
{
    if (accept("!")) {
        long long x;
        if (!unary(&x)) return false;
        *v = !x;
        return true;
    }
    if (accept("~")) {
        long long x;
        if (!unary(&x)) return false;
        *v = ~x;
        return true;
    }
    if (accept("-")) {
        long long x;
        if (!unary(&x)) return false;
        *v = (long long)(0ull - (unsigned long long)x);
        return true;
    }
    if (accept("+")) {
        return unary(v);
    }
    return primary(v);
}

static bool multiply(long long *v)
{
    if (!unary(v)) {
        return false;
    }
    for (;;) {
        if (accept("*")) {
            long long y;
            if (!unary(&y)) return false;
            *v = (long long)((unsigned long long)*v * (unsigned long long)y);
        } else if (accept("/")) {
            long long y;
            if (!unary(&y)) return false;
            if (y == 0) { error = PP_DIVIDE; return false; }
            if (*v == LLONG_MIN && y == -1) { error = PP_BAD; return false; }
            *v /= y;
        } else if (accept("%")) {
            long long y;
            if (!unary(&y)) return false;
            if (y == 0) { error = PP_DIVIDE; return false; }
            if (*v == LLONG_MIN && y == -1) { *v = 0; }
            else *v %= y;
        } else {
            return true;
        }
    }
}

static bool add(long long *v)
{
    if (!multiply(v)) {
        return false;
    }
    for (;;) {
        if (accept("+")) {
            long long y;
            if (!multiply(&y)) return false;
            *v = (long long)((unsigned long long)*v + (unsigned long long)y);
        } else if (accept("-")) {
            long long y;
            if (!multiply(&y)) return false;
            *v = (long long)((unsigned long long)*v - (unsigned long long)y);
        } else {
            return true;
        }
    }
}

static bool shift(long long *v)
{
    if (!add(v)) {
        return false;
    }
    for (;;) {
        if (accept("<<")) {
            long long y;
            if (!add(&y)) return false;
            *v = y < 0 || y >= 63 ? 0 : (long long)((unsigned long long)*v << y);
        } else if (accept(">>")) {
            long long y;
            if (!add(&y)) return false;
            *v = y < 0 || y >= 63 ? 0 : *v >> y;
        } else {
            return true;
        }
    }
}

static bool relation(long long *v)
{
    if (!shift(v)) {
        return false;
    }
    for (;;) {
        if (accept("<=")) {
            long long y;
            if (!shift(&y)) return false;
            *v = *v <= y;
        } else if (accept(">=")) {
            long long y;
            if (!shift(&y)) return false;
            *v = *v >= y;
        } else if (accept("<")) {
            long long y;
            if (!shift(&y)) return false;
            *v = *v < y;
        } else if (accept(">")) {
            long long y;
            if (!shift(&y)) return false;
            *v = *v > y;
        } else {
            return true;
        }
    }
}

static bool equality(long long *v)
{
    if (!relation(v)) {
        return false;
    }
    for (;;) {
        if (accept("==")) {
            long long y;
            if (!relation(&y)) return false;
            *v = *v == y;
        } else if (accept("!=")) {
            long long y;
            if (!relation(&y)) return false;
            *v = *v != y;
        } else {
            return true;
        }
    }
}

static bool bit_and(long long *v)
{
    if (!equality(v)) {
        return false;
    }
    while (accept_bit('&')) {
        long long y;
        if (!equality(&y)) return false;
        *v &= y;
    }
    return true;
}

static bool bit_xor(long long *v)
{
    if (!bit_and(v)) {
        return false;
    }
    while (accept("^")) {
        long long y;
        if (!bit_and(&y)) return false;
        *v ^= y;
    }
    return true;
}

static bool bit_or(long long *v)
{
    if (!bit_xor(v)) {
        return false;
    }
    while (accept_bit('|')) {
        long long y;
        if (!bit_xor(&y)) return false;
        *v |= y;
    }
    return true;
}

static bool logical_and(long long *v)
{
    if (!bit_or(v)) {
        return false;
    }
    while (accept("&&")) {
        long long y;
        if (!bit_or(&y)) return false;
        *v = *v != 0 && y != 0;
    }
    return true;
}

static bool logical_or(long long *v)
{
    if (!logical_and(v)) {
        return false;
    }
    while (accept("||")) {
        long long y;
        if (!logical_and(&y)) return false;
        *v = *v != 0 || y != 0;
    }
    return true;
}

static bool expression(long long *v)
{
    long long cond;
    if (!logical_or(&cond)) {
        return false;
    }
    skip();
    if (*p != '?') {
        *v = cond;
        return true;
    }
    p++;
    long long yes, no;
    if (!expression(&yes) || !expect(":") || !expression(&no)) {
        return false;
    }
    *v = cond != 0 ? yes : no;
    return true;
}

PpError pp_eval(const char *text, long long *value)
{
    p = text;
    error = PP_OK;
    long long v = 0;
    if (!expression(&v)) {
        return error != PP_OK ? error : PP_BAD;
    }
    skip();
    if (*p != 0) {
        return PP_BAD;
    }
    *value = v;
    return PP_OK;
}
