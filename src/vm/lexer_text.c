/* The lexer: numbers, characters and strings. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vm/lexer.h"
#include "vm/lexer_parts.h"

/* "\0" and "\101": one to three octal digits, as many as there are. */
static int take_octal(int first)
{
    int value = first - '0';
    for (int digits = 1; digits < 3 && lex_peek() >= '0' && lex_peek() <= '7'; digits++) {
        value = value * 8 + lex_take() - '0';
    }
    if (value > UINT8_MAX) {
        vm_fail_at(lex_line, lex_col - 1, "um char guarda um byte: em octal, ele vai até \\377");
    }
    return value;
}

/* After a backslash. */
static int take_escape(void)
{
    int e = lex_take();
    switch (e) {
    case 'n': return '\n';
    case 't': return '\t';
    case 'r': return '\r';
    case '\\': return '\\';
    case '"': return '"';
    case '\'': return '\'';
    default: break;
    }
    if (e < '0' || e > '7') {
        vm_fail_at(lex_line, lex_col - 1, "sequência de escape desconhecida: \\%c", e ? e : '?');
    }
    return take_octal(e);
}

void lex_character(void)
{
    lex_take(); /* opening quote */
    int c = lex_take();
    if (c == 0 || c == '\n' || c == '\'') {
        vm_fail_at(vm_tok.line, vm_tok.col, "caractere sem fechamento: escreva como 'a'");
    }
    if (c >= 0x80) {
        vm_fail_at(vm_tok.line, vm_tok.col, "um char guarda um byte, e esta letra usa mais de um");
    }
    c = c == '\\' ? (int8_t)take_escape() : c;
    if (lex_take() != '\'') {
        vm_fail_at(vm_tok.line, vm_tok.col, "entre aspas simples cabe um caractere; um texto usa aspas duplas");
    }
    snprintf(vm_tok.text, sizeof vm_tok.text, "'%c'", c >= ' ' ? c : '?');
    vm_tok.num = c;
    vm_tok.kind = TK_NUM;
}

static int hex_digit(int c)
{
    return lex_is_digit(c) ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

/* The RatVM accepts decimal fractions and scientific notation. Only the
 * delimited numeric token reaches strtod. Keep the C locale of the VM. */
bool lex_decimal(void)
{
    const char *start = lex_src + lex_pos;
    const char *p = start;
    while (lex_is_digit(*p)) p++;
    if (*p != '.' && *p != 'e' && *p != 'E') return false;
    if (*p == '.') {
        p++;
        while (lex_is_digit(*p)) p++;
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-') p++;
        while (lex_is_digit(*p)) p++;
    }
    size_t len = (size_t)(p - start);
    if (len >= sizeof vm_tok.text) vm_fail_at(vm_tok.line, vm_tok.col, "número decimal inválido ou fora do intervalo");
    memcpy(vm_tok.text, start, len);
    vm_tok.text[len] = 0;
    vm_tok.single = *p == 'f' || *p == 'F';
    if (vm_tok.single) p++;
    char *end;
    vm_tok.real = vm_tok.single ? (double)strtof(vm_tok.text, &end) : strtod(vm_tok.text, &end);
    if (*end || lex_is_alpha(*p) || *p == '.' || lex_is_digit(*p) || !isfinite(vm_tok.real))
        vm_fail_at(vm_tok.line, vm_tok.col, "número decimal inválido ou fora do intervalo");
    while (lex_src + lex_pos < p) lex_take();
    vm_tok.kind = TK_NUM;
    vm_tok.decimal = true;
    vm_tok.num = 0;
    return true;
}

void lex_number(void)
{
    int64_t v = 0;
    int base = lex_peek() == '0' ? 8 : 10;
    if (lex_peek() == '0' && (lex_src[lex_pos + 1] == 'x' || lex_src[lex_pos + 1] == 'X') &&
        hex_digit((unsigned char)lex_src[lex_pos + 2]) >= 0) {
        base = 16;
        lex_take();
        lex_take();
    }
    while (base == 16 ? hex_digit(lex_peek()) >= 0 : lex_is_digit(lex_peek())) {
        int digit = hex_digit(lex_take());
        if (digit >= base) {
            vm_fail_at(vm_tok.line, vm_tok.col, "um número iniciado por 0 é octal: use dígitos de 0 a 7");
        }
        v = v * base + digit;
        if (v > UINT32_MAX) {
            vm_fail_at(vm_tok.line, vm_tok.col, "número grande demais para um int de 32 bits");
        }
    }
    for (;;) {
        int c = lex_peek();
        if (!vm_tok.unsigned_num && (c == 'u' || c == 'U')) vm_tok.unsigned_num = true;
        else if (!vm_tok.long_num && (c == 'l' || c == 'L')) vm_tok.long_num = true;
        else break;
        lex_take();
    }
    if (!vm_tok.unsigned_num && v > INT32_MAX) {
        if (base == 10) {
            vm_fail_at(vm_tok.line, vm_tok.col, "número grande demais para um int de 32 bits");
        }
        vm_tok.unsigned_num = true;
    }
    if (lex_is_alpha(lex_peek()) || lex_is_digit(lex_peek()) || lex_peek() == '.') {
        vm_fail_at(vm_tok.line, vm_tok.col, "número inválido, tente 42, 0x2A ou 0.5");
    }
    snprintf(vm_tok.text, sizeof vm_tok.text, "%lld", (long long)v);
    vm_tok.num = (int32_t)v;
    vm_tok.kind = TK_NUM;
}

void lex_string(void)
{
    lex_take(); /* opening quote */
    size_t n = 0;
    for (;;) {
        int c = lex_peek();
        if (c == 0 || c == '\n') {
            vm_fail_at(vm_tok.line, vm_tok.col, "string sem fechamento: falta o \" final");
        }
        lex_take();
        if (c == '"') {
            break;
        }
        if (c == '\\') {
            c = take_escape();
        }
        if (n + 1 >= sizeof vm_tok.str) {
            vm_fail_at(vm_tok.line, vm_tok.col, "string longa demais (limite de %d bytes)", (int)sizeof vm_tok.str - 1);
        }
        vm_tok.str[n++] = (char)c;
    }
    vm_tok.str[n] = 0;
    vm_tok.str_length = (int)n;
    vm_tok.kind = TK_STR;
}
