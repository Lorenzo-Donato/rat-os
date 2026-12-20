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

/* --- names of the program's own --------------------------------------------------- */

/* True if what comes before at on the line could be the type of a
 * declaration: names, stars and spaces, and no statement keyword first. */
static bool type_before(const char *line, size_t at)
{
    static const char *const statements[] = {"return", "if", "else", "while", "for", "do",
                                             "switch", "case", "break", "continue", "sizeof", "goto"};
    const size_t first = strspn(line, " \t");
    if (first >= at) {
        return false;
    }
    for (size_t i = first; i < at; i++) {
        const char c = line[i];
        if (!ident_char(c) && c != '*' && c != ' ' && c != '\t') {
            return false;
        }
    }
    size_t n = 0;
    while (first + n < at && ident_char(line[first + n])) {
        n++;
    }
    for (size_t i = 0; i < sizeof statements / sizeof statements[0]; i++) {
        if (strlen(statements[i]) == n && strncmp(line + first, statements[i], n) == 0) {
            return false;
        }
    }
    return true;
}

bool complete_declared(const Buffer *buf, const char *name)
{
    const size_t len = strlen(name);
    bool in_comment = false;
    unsigned char kinds[BUFFER_LINE_BYTES];
    for (int r = 0; r < buf->count; r++) {
        const char *line = buffer_line(buf, r);
        highlight_line(line, kinds, &in_comment, NULL, 0);
        for (size_t i = 0; line[i] != 0;) {
            size_t n = 0;
            while (ident_char(line[i + n])) {
                n++;
            }
            if (n == len && kinds[i] == HL_TEXT && strncmp(line + i, name, n) == 0) {
                size_t after = i + n;
                while (line[after] == ' ' || line[after] == '\t') {
                    after++;
                }
                if (line[after] != '(' || type_before(line, i)) {
                    return true;
                }
            }
            i += n > 0 ? n : 1;
        }
    }
    return false;
}

/* --- signature while typing ------------------------------------------------------- */

bool complete_signature(const KnownWord *word, char *out, size_t size)
{
    if (out == NULL || size == 0) {
        return false;
    }
    out[0] = 0;
    if (word == NULL || word->usage == NULL) {
        return false;
    }
    size_t n = 0;
    bool call = false;
    for (const char *p = word->usage; *p != 0 && *p != '\n' && *p != '{' && *p != '$'; p++) {
        if (*p == '(') {
            call = true;
        }
        if (n + 1 < size) {
            out[n++] = *p;
        }
    }
    while (n > 0 && out[n - 1] == ' ') {
        n--;
    }
    out[n] = 0;
    return call && n > 0;
}

/* The word right before the opening parenthesis at open. */
static const KnownWord *call_named(const Buffer *buf, TextPos open, const KnownWord *words, int word_count)
{
    int end = open.col;
    while (end > 0 && buffer_char(buf, (TextPos){open.row, end - 1}) == ' ') {
        end--;
    }
    int start = end;
    while (start > 0) {
        uint32_t cp = buffer_char(buf, (TextPos){open.row, start - 1});
        if (cp >= 128 || !ident_char((char)cp)) {
            break;
        }
        start--;
    }
    if (end == start || end - start >= 40) {
        return NULL;
    }
    char name[40];
    int n = 0;
    for (int c = start; c < end; c++) {
        name[n++] = (char)buffer_char(buf, (TextPos){open.row, c});
    }
    name[n] = 0;
    if (name[0] >= '0' && name[0] <= '9') {
        return NULL;
    }
    char signature[96];
    for (int i = 0; i < word_count; i++) {
        if (strcmp(words[i].name, name) == 0) {
            return complete_signature(&words[i], signature, sizeof signature) ? &words[i] : NULL;
        }
    }
    return NULL;
}

const KnownWord *complete_call_at(const Buffer *buf, const KnownWord *words, int word_count)
{
    if (buf->selecting || words == NULL || word_count <= 0 || highlight_at(buf, buffer_cursor(buf)) != HL_TEXT) {
        return NULL;
    }
    int depth = 0;
    for (int col = buf->col; col > 0; col--) {
        uint32_t cp = buffer_char(buf, (TextPos){buf->row, col - 1});
        if (cp >= 128) {
            continue;
        }
        const char c = (char)cp;
        if (c == ')') {
            depth++;
        } else if (c == '(') {
            if (depth > 0) {
                depth--;
            } else {
                return call_named(buf, (TextPos){buf->row, col - 1}, words, word_count);
            }
        } else if (depth == 0 && (c == ';' || c == '{' || c == '}')) {
            return NULL;
        }
    }
    return NULL;
}

/* --- the function of the exercise ------------------------------------------------- */

int complete_words_goal(const KnownWord *base, int base_count, const char *goal, KnownWord *out)
{
    int n = 0;
    bool found = false;
    for (int i = 0; i < base_count; i++) {
        out[n] = base[i];
        if (goal != NULL && strcmp(base[i].name, goal) == 0) {
            out[n].tone = HL_GOAL;
            found = true;
        }
        n++;
    }
    if (goal != NULL && !found) {
        out[n++] = (KnownWord){goal, NULL, HL_GOAL};
    }
    return n;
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
