#include "guide/live_code.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* --- lines ------------------------------------------------------------------------- */

typedef struct {
    const char *at; /* past the indentation */
    int length;     /* without the spaces at the end */
} Line;

#define LINES_MOST 1024

/* The lines of a text; past the limit they are left out. */
static int split_text(const char *text, Line out[LINES_MOST])
{
    int count = 0;
    while (*text != 0 && count < LINES_MOST) {
        const size_t whole = strcspn(text, "\n");
        const size_t indent = strspn(text, " \t\r");
        const char *from = text + (indent < whole ? indent : whole);
        int length = (int)(text + whole - from);
        while (length > 0 && isspace((unsigned char)from[length - 1])) {
            length--;
        }
        out[count++] = (Line){from, length};
        text += whole + (text[whole] == '\n');
    }
    return count;
}

static bool is_comment(Line l)
{
    return l.length >= 2 && strncmp(l.at, "//", 2) == 0;
}

/* What begins a place to write: "// TODO: ..." or, where a starter lists
 * its steps, "// 2. ...". */
typedef enum { MARK_TODO, MARK_STEP, MARKS } Mark;

static bool begins(Line l, Mark mark)
{
    const int gap = is_comment(l) ? 2 + (int)strspn(l.at + 2, " ") : 0;
    if (gap == 0 || l.length < gap + 4) {
        return false;
    }
    const char *word = l.at + gap;
    return mark == MARK_TODO ? strncmp(word, "TODO", 4) == 0 : word[0] >= '1' && word[0] <= '9' && word[1] == '.';
}

static bool same_line(Line a, Line b)
{
    return a.length == b.length && strncmp(a.at, b.at, (size_t)a.length) == 0;
}

void live_line(const char *text, int line, char *out, size_t size)
{
    for (int n = 1; n < line && text != NULL; n++) {
        text = strchr(text, '\n');
        text = text != NULL ? text + 1 : NULL;
    }
    out[0] = 0;
    if (text != NULL && line > 0) {
        text += strspn(text, " \t");
        snprintf(out, size, "%.*s", (int)strcspn(text, "\r\n"), text);
    }
}

/* --- the code without its comments and spaces ------------------------------------------ */

typedef struct {
    const char *at, *end;
    char quote; /* the one still open, or 0 */
} Reader;

static void skip_comment(Reader *r)
{
    const bool block = r->at[1] == '*';
    const char *stop = strstr(r->at + 2, block ? "*/" : "\n");
    r->at = stop == NULL || stop >= r->end ? r->end : stop + (block ? 2 : 0);
}

static bool at_comment(const Reader *r)
{
    return r->quote == 0 && r->at[0] == '/' && (r->at[1] == '/' || r->at[1] == '*');
}

/* Reads one character, escaped or not, and opens or closes the quotes. */
static char take_char(Reader *r)
{
    const char c = *r->at;
    if (r->quote != 0 && c == '\\' && r->at[1] != 0) {
        r->at += 2;
        return r->at[-1];
    }
    r->at++;
    if (c == '"' || c == '\'') {
        r->quote = r->quote == 0 ? c : r->quote == c ? 0 : r->quote;
    }
    return c;
}

/* The next character that means something, or 0. */
static char next_char(Reader *r)
{
    while (r->at < r->end && *r->at != 0) {
        if (at_comment(r)) {
            skip_comment(r);
            continue;
        }
        const char c = take_char(r);
        if (r->quote != 0 || !isspace((unsigned char)c)) {
            return c;
        }
    }
    return 0;
}

static bool same_code(const char *a, const char *a_end, const char *b, const char *b_end)
{
    Reader x = {a, a_end, 0}, y = {b, b_end, 0};
    char c;
    while ((c = next_char(&x)) == next_char(&y)) {
        if (c == 0) {
            return true;
        }
    }
    return false;
}

/* FNV-1a over what means something, begun by the TODO's place. */
static uint32_t sum_code(const char *from, const char *to, int at)
{
    Reader r = {from, to, 0};
    uint32_t sum = 2166136261u + (uint32_t)at;
    for (char c = next_char(&r); c != 0; c = next_char(&r)) {
        sum = (sum ^ (unsigned char)c) * 16777619u;
    }
    return sum;
}

static bool same_text(const char *a, const char *b)
{
    return same_code(a, a + strlen(a), b, b + strlen(b));
}

bool live_untouched(const LiveCode *c)
{
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        if (c->text != NULL && c->starter[lang] != NULL && same_text(c->text, c->starter[lang])) {
            return true;
        }
    }
    return false;
}

static bool name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* The word's place in the code, or NULL. */
static const char *find_word(const char *text, const char *word)
{
    const size_t n = strlen(word);
    Reader r = {text, text + strlen(text), 0};
    while (next_char(&r) != 0) {
        const char *at = r.at - 1;
        const char before = at > text ? at[-1] : ' ';
        if (r.quote == 0 && strncmp(at, word, n) == 0 && !name_char(before) && !name_char(at[n])) {
            return at;
        }
    }
    return NULL;
}

bool live_uses(const char *text, const char *word)
{
    return find_word(text, word) != NULL;
}

/* --- the places to write ----------------------------------------------------------------- */

/* Turns were played with this very text. */
static bool was_played(const LiveCode *c)
{
    return c->trace != NULL && c->trace->turns > 0;
}

static bool in_proved(const Proved *p, uint32_t code)
{
    for (int i = 0; p != NULL && i < p->count; i++) {
        if (p->code[i] == code) {
            return true;
        }
    }
    return false;
}

static TodoState state_of(const LiveCode *c, bool changed, uint32_t code)
{
    if (c->proof == PROOF_PASSED || (changed && in_proved(c->proved, code))) {
        return TODO_DONE;
    }
    return !changed ? TODO_OPEN : c->proof == PROOF_FAILED ? TODO_FAILED : TODO_WRITTEN;
}

/* A starter shared by both languages says "reparar / repair". */
static void keep_language(char *text)
{
    char *cut = strstr(text, " / ");
    if (cut == NULL) {
        return;
    }
    if (i18n_lang() == LANG_EN) {
        memmove(text, cut + 3, strlen(cut + 3) + 1);
    } else {
        *cut = 0;
    }
}

static void read_comment(const Line *lines, int count, int first, Mark mark, char *out, size_t size)
{
    size_t used = 0;
    out[0] = 0;
    for (int i = first; i < count && is_comment(lines[i]) && used + 1 < size && (i == first || !begins(lines[i], mark)); i++) {
        const int skip = 2 + (int)strspn(lines[i].at + 2, " ");
        if (lines[i].length > skip) {
            const int n = snprintf(out + used, size - used, "%s%.*s", used > 0 ? " " : "", lines[i].length - skip, lines[i].at + skip);
            used += n > 0 ? (size_t)n : 0;
        }
    }
    if (mark == MARK_TODO) {
        const size_t tag = 4 + strspn(out + 4, ": ");
        memmove(out, out + tag, strlen(out + tag) + 1);
        keep_language(out);
    }
}

/* From the comment line before to the one after: where the answer goes. */
typedef struct {
    int before, after; /* -1 and the count at the ends of the text */
} Region;

static Region region_of(const Line *lines, int count, int todo, Mark mark)
{
    Region r = {todo - 1, todo};
    while (r.before >= 0 && !is_comment(lines[r.before])) {
        r.before--;
    }
    while (r.after < count && is_comment(lines[r.after]) && (r.after == todo || !begins(lines[r.after], mark))) {
        r.after++;
    }
    while (r.after < count && !is_comment(lines[r.after])) {
        r.after++;
    }
    return r;
}

static int find_line(const Line *lines, int count, int from, int step, Line wanted)
{
    int i = from;
    while (i >= 0 && i < count && !same_line(lines[i], wanted)) {
        i += step;
    }
    return i;
}

static const char *start_of(const Line *lines, int count, int line, const char *text)
{
    return line < 0 ? text : line >= count ? text + strlen(text) : lines[line].at;
}

/* Over an #include, a TODO is an idea and not a gap. */
static bool over_include(const Line *lines, int count, int at)
{
    while (at < count && (is_comment(lines[at]) || lines[at].length == 0)) {
        at++;
    }
    return at < count && lines[at].at[0] == '#';
}

/* Two texts split in lines: the player's and the first one. */
typedef struct {
    const char *now, *first;
    Line now_lines[LINES_MOST], first_lines[LINES_MOST];
    int now_count, first_count;
} Pair;

/* A TODO's surroundings in each text. */
typedef struct {
    Region first, now;
} Around;

static Around around_of(const Pair *p, Mark mark, int first_at, int now_at)
{
    const Region was = region_of(p->first_lines, p->first_count, first_at, mark);
    const int before = was.before < 0 ? -1 : find_line(p->now_lines, p->now_count, now_at - 1, -1, p->first_lines[was.before]);
    const int after = was.after >= p->first_count ? p->now_count
                                                  : find_line(p->now_lines, p->now_count, now_at + 1, 1, p->first_lines[was.after]);
    return (Around){was, {before, after}};
}

/* True if it is no longer what the game wrote. */
static bool answered(const Pair *p, const Around *r)
{
    return !same_code(start_of(p->first_lines, p->first_count, r->first.before, p->first), start_of(p->first_lines, p->first_count, r->first.after, p->first),
                      start_of(p->now_lines, p->now_count, r->now.before, p->now), start_of(p->now_lines, p->now_count, r->now.after, p->now));
}

/* --- what ran of it --- */

static char last_of(Line l)
{
    return l.length > 0 ? l.at[l.length - 1] : 0;
}

/* A statement that begins and ends on its line, so that the trace has it. */
static bool is_statement(const Line *lines, int i)
{
    const char before = i > 0 ? last_of(lines[i - 1]) : 0;
    const bool begins_here = before == 0 || strchr(";{})", before) != NULL || is_comment(lines[i - 1]);
    return begins_here && last_of(lines[i]) == ';' && !is_comment(lines[i]) && memchr(lines[i].at, '(', (size_t)lines[i].length) != NULL;
}

/* The player wrote the line: the first text had none like it there. */
static bool is_new(const Pair *p, Region was, int i)
{
    const Line l = p->now_lines[i];
    for (int k = was.before + 1; k < was.after; k++) {
        if (same_line(p->first_lines[k], l)) {
            return false;
        }
    }
    return l.length > 1 && !is_comment(l);
}

static void read_trace(const LiveCode *c, const Pair *p, const Around *r, Todo *t)
{
    bool any = false;
    int idle = 0;
    for (int i = r->now.before + 1; i < r->now.after && i < p->now_count; i++) {
        if (!is_new(p, r->first, i)) {
            continue;
        }
        if (trace_ran(c->trace, c->file, i + 1)) {
            any = true;
        } else if (idle == 0 && is_statement(p->now_lines, i)) {
            idle = i + 1;
        }
    }
    t->state = !any ? TODO_SKIPPED : idle > 0 ? TODO_PARTLY : TODO_RAN;
    t->idle = idle;
}

/* What ran is done once it brings what it should. With nothing to count,
 * having run whole is all that can be asked. */
static void weigh(const LiveCode *c, Todo *t)
{
    const bool tried = t->state == TODO_RAN || t->state == TODO_PARTLY;
    if (c->goals == NULL || t->at >= TODO_GOALS || c->goals[t->at].sign == SIGN_NONE) {
        t->state = t->state == TODO_RAN && !c->judged ? TODO_DONE : t->state;
    } else {
        const SignGoal goal = c->goals[t->at];
        const int now = was_played(c) ? c->trace->signs.most[goal.sign] : 0;
        t->sign = goal.sign;
        t->goal = goal.goal;
        t->now = now < goal.goal ? now : goal.goal;
        t->state = tried && now >= goal.goal ? TODO_DONE : t->state;
    }
    if (tried && t->state != TODO_DONE && c->proof == PROOF_FAILED) {
        t->state = TODO_FAILED;
    }
}

/* Whoever writes everything under the last step has written the others. */
static void steps_until_last(Todo *todos, int count)
{
    for (int i = count - 2; i >= 0; i--) {
        if (todos[i].state == TODO_OPEN) {
            todos[i].state = todos[i + 1].state;
        }
    }
}

static int marked_todos(const LiveCode *c, const char *starter, Mark mark, Todo out[TODO_MOST])
{
    static Pair p; /* large */
    int count = 0;
    p.now = c->text;
    p.first = starter;
    p.now_count = split_text(p.now, p.now_lines);
    p.first_count = split_text(p.first, p.first_lines);
    int from = 0;
    int place = -1;
    for (int i = 0; i < p.first_count && count < TODO_MOST; i++) {
        const bool asks = begins(p.first_lines[i], mark) && !over_include(p.first_lines, p.first_count, i);
        place += asks;
        const int at = asks ? find_line(p.now_lines, p.now_count, from, 1, p.first_lines[i]) : p.now_count;
        if (at >= p.now_count) {
            continue; /* no TODO here, or the player took it away */
        }
        Todo *t = &out[count++];
        const Around around = around_of(&p, mark, i, at);
        const uint32_t code = sum_code(start_of(p.now_lines, p.now_count, around.now.before, p.now),
                                       start_of(p.now_lines, p.now_count, around.now.after, p.now), place);
        *t = (Todo){.line = at + 1, .marked = true, .step = mark == MARK_STEP, .at = place, .code = code};
        t->state = state_of(c, answered(&p, &around), code);
        if ((t->state == TODO_WRITTEN || t->state == TODO_FAILED) && was_played(c)) {
            read_trace(c, &p, &around, t);
        }
        weigh(c, t);
        read_comment(p.now_lines, p.now_count, at, mark, t->text, sizeof t->text);
        from = at + 1;
    }
    if (mark == MARK_STEP) {
        steps_until_last(out, count);
    }
    return count;
}

/* The first comment inside a function of the starter, if the player kept
 * it: it was put where there is something to think about. */
static const char *kept_comment(const char *text, const char *starter)
{
    static Line lines[LINES_MOST], now[LINES_MOST];
    const int count = split_text(starter, lines);
    for (int i = 0; i < count; i++) {
        if (is_comment(lines[i]) && lines[i].at > starter && lines[i].at[-1] == ' ') {
            const int most = split_text(text, now);
            const int at = find_line(now, most, 0, 1, lines[i]);
            return at < most ? now[at].at : NULL;
        }
    }
    return NULL;
}

/* Where there is no TODO: that comment, or the function asked for. */
static int function_todo(const LiveCode *c, Todo *out)
{
    const char *at = NULL;
    for (int lang = 0; lang < LANG_COUNT && at == NULL && c->function != NULL; lang++) {
        at = c->starter[lang] != NULL ? kept_comment(c->text, c->starter[lang]) : NULL;
    }
    if (at == NULL && c->function != NULL) {
        at = find_word(c->text, c->function);
    }
    if (at == NULL) {
        return 0;
    }
    const uint32_t code = sum_code(c->text, c->text + strlen(c->text), 0);
    *out = (Todo){.line = 1, .code = code, .state = state_of(c, !live_untouched(c), code)};
    if ((out->state == TODO_WRITTEN || out->state == TODO_FAILED) && was_played(c)) {
        out->state = TODO_RAN;
    }
    weigh(c, out);
    for (const char *p = c->text; p < at; p++) {
        out->line += *p == '\n';
    }
    if (strncmp(at, "//", 2) == 0) {
        static Line lines[LINES_MOST];
        read_comment(lines, split_text(c->text, lines), out->line - 1, MARKS, out->text, sizeof out->text);
    }
    return 1;
}

static bool has_mark(const char *text, Mark mark)
{
    static Line lines[LINES_MOST];
    const int count = split_text(text, lines);
    for (int i = 0; i < count; i++) {
        if (begins(lines[i], mark)) {
            return true;
        }
    }
    return false;
}

int live_todos(const LiveCode *c, Todo out[TODO_MOST])
{
    const char *first = c->starter[LANG_PT] != NULL ? c->starter[LANG_PT] : c->starter[LANG_EN];
    if (c->text == NULL || first == NULL) {
        return 0;
    }
    for (int mark = 0; mark < MARKS; mark++) {
        int count = 0;
        for (int lang = 0; lang < LANG_COUNT && count == 0; lang++) {
            count = c->starter[lang] != NULL ? marked_todos(c, c->starter[lang], (Mark)mark, out) : 0;
        }
        if (count > 0 || has_mark(first, (Mark)mark)) {
            return count;
        }
    }
    return function_todo(c, out);
}

bool live_prove(Proved *p, const Todo *todos, int count)
{
    bool fresh = false;
    for (int i = 0; i < count; i++) {
        if (todos[i].state == TODO_DONE && !in_proved(p, todos[i].code)) {
            p->code[p->count % PROVED_MOST] = todos[i].code;
            p->count = p->count + 1 < PROVED_MOST ? p->count + 1 : PROVED_MOST - 1; /* the last place is reused */
            fresh = true;
        }
    }
    return fresh;
}

void todo_count(const Todo *t, char *out, size_t size)
{
    static const StrId names[SIGNS] = {
        [SIGN_CELLS] = S_SG_CELLS, [SIGN_GATHERED] = S_SG_GATHERED, [SIGN_STORED] = S_SG_STORED, [SIGN_BEATEN] = S_SG_BEATEN,
        [SIGN_STAGES] = S_SG_STAGES, [SIGN_RATS] = S_SG_RATS, [SIGN_SOLDIERS] = S_SG_SOLDIERS, [SIGN_WORKS] = S_SG_WORKS,
        [SIGN_NOTES] = S_SG_NOTES, [SIGN_WOOD] = S_SG_WOOD, [SIGN_PACKED] = S_SG_PACKED,
    };
    out[0] = 0;
    if (t->goal > 0) {
        snprintf(out, size, tr(names[t->sign]), t->now, t->goal);
    }
}

const Todo *live_open(const Todo *todos, int count)
{
    for (int i = 0; i < count; i++) {
        if (todos[i].state == TODO_OPEN) {
            return &todos[i];
        }
    }
    return NULL;
}

const char *todo_state_name(TodoState state, bool brief)
{
    static const StrId names[TODO_STATES] = {S_NW_OPEN, S_NW_WRITTEN, S_NW_SKIPPED, S_NW_PARTLY, S_NW_RAN, S_NW_FAILED, S_NW_DONE};
    static const StrId shorter[TODO_STATES] = {S_NW_OPEN_SHORT, S_NW_WRITTEN_SHORT, S_NW_SKIPPED_SHORT, S_NW_PARTLY_SHORT, S_NW_RAN, S_NW_FAILED_SHORT, S_NW_DONE};
    return tr(brief ? shorter[state] : names[state]);
}
