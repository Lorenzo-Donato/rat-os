#include "core/complete.h"

#include <stdio.h>
#include <string.h>

static const struct {
    const char *name;
    const char *body;
} blocks[] = {
    {"for", "for (int i = 0; i < $; i++) {\n    \n}"},
    {"while", "while ($) {\n    \n}"},
    {"if", "if ($) {\n    \n}"},
    {"else", "else {\n    $\n}"},
    {"printf", "printf(\"$\\n\");"},
    {"main", "int main(void) {\n    $\n    return 0;\n}"},
    {"include", "#include <$>"},
    {"switch", "switch ($) {\n    case 0:\n        break;\n    default:\n        break;\n}"},
    {"struct", "struct $ {\n    int x;\n};"},
};

static bool ident_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

static char lower(char c)
{
    return (char)(c >= 'A' && c <= 'Z' ? c + 32 : c);
}

/* Starts with the prefix, whatever the case, and goes beyond it. */
static bool extends(const char *name, const char *prefix)
{
    while (*prefix != 0 && lower(*name) == lower(*prefix)) {
        name++;
        prefix++;
    }
    return *prefix == 0 && *name != 0;
}

/* --- the list ------------------------------------------------------------------- */

typedef struct {
    Suggestions *out;
    const char *prefix;
} Search;

static bool listed(const Suggestions *s, const char *name)
{
    for (int i = 0; i < s->count; i++) {
        if (strcmp(s->at[i].name, name) == 0) {
            return true;
        }
    }
    return false;
}

static void offer(Search *s, SuggestKind kind, const char *name, const char *usage, const char *body)
{
    bool block = kind == SUGGEST_BLOCK; /* useful even with its name complete */
    bool matches = extends(name, s->prefix) || (block && strcmp(name, s->prefix) == 0);
    if (!matches || s->out->count == COMPLETE_MAX || (!block && listed(s->out, name))) {
        return;
    }
    Suggestion *n = &s->out->at[s->out->count++];
    n->kind = kind;
    snprintf(n->name, sizeof n->name, "%s", name);
    n->usage = usage;
    n->body = body;
}

static bool defines_function(const char *after)
{
    return after[strspn(after, " ")] == '(';
}

/* The names written elsewhere in the file, outside comments and strings. */
static void offer_names(Search *s, const Buffer *buf, const KnownWord *words, int word_count)
{
    bool in_comment = false;
    unsigned char kinds[BUFFER_LINE_BYTES];
    for (int r = 0; r < buf->count; r++) {
        const char *line = buffer_line(buf, r);
        highlight_line(line, kinds, &in_comment, words, word_count);
        for (size_t i = 0; line[i] != 0;) {
            size_t n = 0;
            while (ident_char(line[i + n])) {
                n++;
            }
            if (n > 1 && kinds[i] == HL_TEXT && n < sizeof s->out->at[0].name) {
                char name[sizeof s->out->at[0].name];
                snprintf(name, sizeof name, "%.*s", (int)n, line + i);
                offer(s, defines_function(line + i + n) ? SUGGEST_FUNCTION : SUGGEST_NAME, name, NULL, NULL);
            }
            i += n > 0 ? n : 1;
        }
    }
}

/* The word being written, up to the cursor. Returns its length. */
static int written_prefix(const Buffer *buf, char *out, size_t size)
{
    int n = 0;
    while (n < buf->col && (size_t)n + 1 < size) {
        uint32_t cp = buffer_char(buf, (TextPos){buf->row, buf->col - 1 - n});
        if (cp > 127 || !ident_char((char)cp)) {
            break;
        }
        n++;
    }
    for (int i = 0; i < n; i++) {
        out[i] = (char)buffer_char(buf, (TextPos){buf->row, buf->col - n + i});
    }
    out[n] = 0;
    return n;
}

void complete_find(const Buffer *buf, const KnownWord *words, int word_count, int min_prefix, Suggestions *out)
{
    char prefix[40];
    out->count = 0;
    out->prefix = written_prefix(buf, prefix, sizeof prefix);
    Highlight here = highlight_at(buf, buffer_cursor(buf));
    uint32_t next = buffer_char(buf, buffer_cursor(buf));
    bool inside_word = next < 128 && ident_char((char)next);
    bool number = prefix[0] >= '0' && prefix[0] <= '9';
    if (buf->selecting || out->prefix < min_prefix || here != HL_TEXT || inside_word || number) {
        return;
    }
    Search s = {out, prefix};
    for (int i = 0; i < word_count; i++) {
        if (words[i].usage != NULL && strchr(words[i].usage, '{') != NULL) {
            offer(&s, SUGGEST_BLOCK, words[i].name, NULL, words[i].usage);
            continue;
        }
        bool function = words[i].usage != NULL && strchr(words[i].usage, '(') != NULL;
        offer(&s, function ? SUGGEST_FUNCTION : SUGGEST_NAME, words[i].name, words[i].usage, NULL);
    }
    offer_names(&s, buf, words, word_count);
    for (size_t i = 0; i < sizeof blocks / sizeof blocks[0]; i++) {
        offer(&s, SUGGEST_BLOCK, blocks[i].name, NULL, blocks[i].body);
    }
    for (int i = 0; i < highlight_keyword_count(); i++) {
        offer(&s, SUGGEST_KEYWORD, highlight_keyword(i), NULL, NULL);
    }
}

/* --- accepting -------------------------------------------------------------------- */

/* Copies a block, each line with the indentation of the current one. */
static void indented(const char *body, int indent, char *out, size_t size)
{
    size_t n = 0;
    for (const char *p = body; *p != 0 && n + (size_t)indent + 2 < size; p++) {
        out[n++] = *p;
        if (*p == '\n') {
            memset(out + n, ' ', (size_t)indent);
            n += (size_t)indent;
        }
    }
    out[n] = 0;
}

/* A whole function after a "void " already written goes on from there. */
static const char *not_twice(const Buffer *buf, int before, const char *body)
{
    static const char type[] = "void ";
    const int n = (int)sizeof type - 1;
    bool there = before >= n && strncmp(body, type, (size_t)n) == 0;
    for (int i = 0; there && i < n; i++) {
        there = buffer_char(buf, (TextPos){buf->row, before - n + i}) == (uint32_t)type[i];
    }
    return there ? body + n : body;
}

bool complete_accept(Buffer *buf, const Suggestions *list, int chosen)
{
    if (chosen < 0 || chosen >= list->count) {
        return false;
    }
    const Suggestion *s = &list->at[chosen];
    char text[512];
    if (s->kind == SUGGEST_BLOCK) {
        indented(not_twice(buf, buf->col - list->prefix, s->body), (int)strspn(buffer_line(buf, buf->row), " "), text, sizeof text);
    } else if (s->kind == SUGGEST_FUNCTION && buffer_char(buf, buffer_cursor(buf)) != '(') {
        bool empty = s->usage != NULL && strstr(s->usage, "()") != NULL;
        snprintf(text, sizeof text, "%s%s", s->name, empty ? "()" : "($)");
    } else {
        snprintf(text, sizeof text, "%s", s->name);
    }
    /* what comes before the $ decides where the cursor ends */
    TextPos from = {buf->row, buf->col - list->prefix};
    TextPos end = from;
    char *mark = strchr(text, '$');
    for (const char *p = text; mark != NULL && p < mark; p++) {
        end = *p == '\n' ? (TextPos){end.row + 1, 0} : (TextPos){end.row, end.col + 1};
    }
    if (mark != NULL) {
        memmove(mark, mark + 1, strlen(mark));
    }
    if (!buffer_replace(buf, from, buffer_cursor(buf), text)) {
        return false;
    }
    if (mark != NULL) {
        buffer_move_to(buf, end, false);
    }
    return true;
}
