#include "core/highlight.h"

#include <string.h>

#include "term/utf8.h"

static const char *const keywords[] = {
    "int", "short", "long", "float", "double", "signed", "unsigned", "void", "if", "else", "while", "for", "return", "printf", "sizeof",
    "do", "break", "continue", "goto", "puts", "char", "struct", "union", "_Bool", "bool", "true", "false", "_Alignof", "_Static_assert", "enum", "typedef", "const", "static", "inline", "extern",
    "switch", "case", "default", "putchar", "strlen", "strcmp", "strcpy", "strcat", "malloc", "calloc", "realloc", "free",
    "memcpy", "memset", "offsetof", "va_list", "va_start", "va_arg", "va_end",
};

int highlight_keyword_count(void)
{
    return (int)(sizeof keywords / sizeof keywords[0]);
}

const char *highlight_keyword(int i)
{
    return keywords[i];
}

static bool ident_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

static bool is_word(const char *name, const char *w, size_t n)
{
    return strlen(name) == n && strncmp(name, w, n) == 0;
}

static Highlight word_kind(const char *w, size_t n, const KnownWord *words, int word_count)
{
    if (w[0] >= '0' && w[0] <= '9') {
        return HL_NUMBER;
    }
    for (int i = 0; i < highlight_keyword_count(); i++) {
        if (is_word(keywords[i], w, n)) {
            return HL_KEYWORD;
        }
    }
    for (int i = 0; i < word_count; i++) {
        if (is_word(words[i].name, w, n)) {
            return words[i].tone;
        }
    }
    return HL_TEXT;
}

/* The bytes from s to the end of the comment, string or word it begins. */
static size_t comment_length(const char *s, bool *open)
{
    const char *end = strstr(s, "*/");
    *open = end == NULL;
    return end == NULL ? strlen(s) : (size_t)(end - s) + 2;
}

static size_t string_length(const char *s)
{
    size_t i = 1;
    while (s[i] != 0 && s[i] != '"') {
        i += s[i] == '\\' && s[i + 1] != 0 ? 2 : 1;
    }
    return s[i] == '"' ? i + 1 : i;
}

/* 'a' or '\\n'. 0 for an apostrophe that begins no character. */
static size_t character_length(const char *s)
{
    size_t n = s[1] == '\\' && s[2] != 0 ? 3 : s[1] != 0 && s[1] != '\'' ? 2 : 0;
    return n > 0 && s[n] == '\'' ? n + 1 : 0;
}

static size_t word_length(const char *s)
{
    size_t n = 0;
    while (ident_char(s[n])) {
        n++;
    }
    return n;
}

void highlight_line(const char *line, unsigned char *out, bool *in_comment, const KnownWord *words, int word_count)
{
    size_t i = 0;
    if (*in_comment) {
        i = comment_length(line, in_comment);
        memset(out, HL_COMMENT, i);
    } else if (line[strspn(line, " ")] == '#') {
        memset(out, HL_PREPROC, strlen(line));
        return;
    }
    while (line[i] != 0) {
        const char *s = line + i;
        size_t n = 1;
        Highlight kind = HL_TEXT;
        if (s[0] == '/' && s[1] == '/') {
            n = strlen(s);
            kind = HL_COMMENT;
        } else if (s[0] == '/' && s[1] == '*') {
            n = 2 + comment_length(s + 2, in_comment);
            kind = HL_COMMENT;
        } else if (s[0] == '"') {
            n = string_length(s);
            kind = HL_STRING;
        } else if (s[0] == '\'' && character_length(s) > 0) {
            n = character_length(s);
            kind = HL_STRING;
        } else if (ident_char(s[0])) {
            n = word_length(s);
            kind = word_kind(s, n, words, word_count);
        }
        memset(out + i, (int)kind, n);
        i += n;
    }
}

/* What text still open at the end of s is: a comment, a string or code. */
static Highlight open_at_end(const char *s, bool in_comment)
{
    size_t i = in_comment ? comment_length(s, &in_comment) : 0;
    while (s[i] != 0 && !in_comment) {
        if (s[i] == '/' && s[i + 1] == '/') {
            return HL_COMMENT;
        }
        if (s[i] == '/' && s[i + 1] == '*') {
            i += 2 + comment_length(s + i + 2, &in_comment);
        } else if (s[i] == '"') {
            size_t j = i + 1;
            while (s[j] != 0 && s[j] != '"') {
                j += s[j] == '\\' && s[j + 1] != 0 ? 2 : 1;
            }
            if (s[j] == 0) {
                return HL_STRING;
            }
            i = j + 1;
        } else if (s[i] == '\'' && character_length(s + i) > 0) {
            i += character_length(s + i);
        } else {
            i++;
        }
    }
    return in_comment ? HL_COMMENT : HL_TEXT;
}

Highlight highlight_at(const Buffer *buf, TextPos at)
{
    bool in_comment = false;
    unsigned char kinds[BUFFER_LINE_BYTES];
    for (int r = 0; r < at.row; r++) {
        highlight_line(buffer_line(buf, r), kinds, &in_comment, NULL, 0);
    }
    char head[BUFFER_LINE_BYTES];
    const char *line = buffer_line(buf, at.row);
    size_t n = 0;
    uint32_t cp;
    for (int c = 0; c < at.col && line[n] != 0; c++) {
        n += utf8_decode(line + n, &cp);
    }
    memcpy(head, line, n);
    head[n] = 0;
    return open_at_end(head, in_comment);
}
