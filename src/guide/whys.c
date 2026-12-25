#include "guide/whys.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "guide/topics.h"
#include "guide/whys_parts.h"

#define LINE_BYTES 256

int whys_count(void)
{
    return whys_map_count + whys_code_count + whys_memory_count;
}

const WhyNote *whys_at(int i)
{
    if (i < whys_map_count) return &whys_map[i];
    i -= whys_map_count;
    return i < whys_code_count ? &whys_code[i] : &whys_memory[i - whys_code_count];
}

int whys_find(const char *id)
{
    for (int i = 0; i < whys_count(); i++) {
        if (strcmp(whys_at(i)->id, id) == 0) {
            return i;
        }
    }
    return -1;
}

/* The next word of a list. False at the end. */
static bool next_word(const char **list, char *out, size_t size)
{
    const char *at = *list + strspn(*list, " ");
    const size_t len = strcspn(at, " ");
    snprintf(out, size, "%.*s", (int)len, at);
    *list = at + len;
    return len > 0;
}

static bool listed(const char *list, const char *word)
{
    char item[48];
    while (next_word(&list, item, sizeof item)) {
        if (strcmp(item, word) == 0) {
            return true;
        }
    }
    return false;
}

/* --- in the code --------------------------------------------------------------------- */

static bool part_of_name(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* Where the text that starts at line[i] ends: at its last quote. */
static size_t skip_text(const char *line, size_t len, size_t i)
{
    for (i++; i < len && (line[i] != '"' || line[i - 1] == '\\'); i++) {
    }
    return i;
}

/* The last character of the comment that goes on at line[i]. */
static size_t skip_comment(const char *line, size_t len, size_t i, bool *in_comment)
{
    while (i + 1 < len && (line[i] != '*' || line[i + 1] != '/')) {
        i++;
    }
    *in_comment = i + 1 >= len;
    return *in_comment ? len : i + 1;
}

static bool pair(const char *line, size_t len, size_t i, char second)
{
    return line[i] == '/' && i + 1 < len && line[i + 1] == second;
}

/* One line without its spaces, comments and texts. in_comment goes from
 * line to line. */
static void squeeze(const char *line, size_t len, bool *in_comment, char *out, size_t size)
{
    size_t n = 0;
    for (size_t i = 0; i < len && n + 1 < size; i++) {
        if (*in_comment || pair(line, len, i, '*')) {
            i = skip_comment(line, len, *in_comment ? i : i + 2, in_comment);
        } else if (pair(line, len, i, '/')) {
            break;
        } else if (line[i] == '"') {
            i = skip_text(line, len, i);
        } else if (!isspace((unsigned char)line[i])) {
            out[n++] = line[i];
        } else if (n > 0 && i + 1 < len && part_of_name(out[n - 1]) && part_of_name(line[i + 1])) {
            out[n++] = ' '; /* "int d" are two names */
        }
    }
    out[n] = 0;
}

/* A name counts only when it is whole. */
static bool holds(const char *code, const char *word)
{
    const size_t len = strlen(word);
    for (const char *p = strstr(code, word); p != NULL; p = strstr(p + 1, word)) {
        const bool left = !part_of_name(word[0]) || p == code || !part_of_name(p[-1]);
        const bool right = !part_of_name(word[len - 1]) || !part_of_name(p[len]);
        if (left && right) {
            return true;
        }
    }
    return false;
}

static bool calls_for(const WhyNote *w, const char *squeezed)
{
    const char *list = w->words;
    char word[48];
    while (next_word(&list, word, sizeof word)) {
        if (holds(squeezed, word)) {
            return true;
        }
    }
    return false;
}

int whys_line(const WhyNote *w, const char *code, char *line, size_t size)
{
    bool in_comment = false;
    int number = 1;
    for (const char *p = code; p != NULL && *p != 0; number++) {
        const size_t len = strcspn(p, "\n");
        char squeezed[LINE_BYTES];
        squeeze(p, len, &in_comment, squeezed, sizeof squeezed);
        if (calls_for(w, squeezed)) {
            const size_t margin = strspn(p, " \t");
            snprintf(line, size, "%.*s", (int)(len - margin), p + margin);
            return number;
        }
        p += len + (p[len] == '\n');
    }
    if (size > 0) {
        line[0] = 0;
    }
    return 0;
}

/* --- in an activity ------------------------------------------------------------------ */

static bool written_for(const WhyNote *w, const Activity *a)
{
    static const char *const kinds[ACTIVITY_KINDS] = {
        [ACTIVITY_MISSION] = "mission", [ACTIVITY_FIELD] = "field", [ACTIVITY_CHAPTER] = "chapter",
        [ACTIVITY_PROBLEM] = "problem", [ACTIVITY_EXERCISE] = "exercise",
    };
    char name[64];
    snprintf(name, sizeof name, "%s:%s", kinds[a->kind], activity_id(*a));
    return listed(w->activities, name);
}

static bool of_its_subject(const WhyNote *w, const Activity *a)
{
    for (int t = 0; t < topic_count(); t++) {
        if (listed(w->topics, topic_page(t)) && topic_teaches(t, *a)) {
            return true;
        }
    }
    return false;
}

/* 0 is the closest; -1 does not help. */
static int closeness(const WhyNote *w, const Activity *a, const char *code)
{
    char line[8];
    if (a != NULL && written_for(w, a)) return 0;
    if (a != NULL && of_its_subject(w, a)) return 1;
    return code != NULL && whys_line(w, code, line, sizeof line) > 0 ? 2 : -1;
}

int whys_for(const Activity *a, const char *code, int *out)
{
    int near[WHYS_MOST];
    int n = 0;
    for (int i = 0; i < whys_count(); i++) {
        near[i] = closeness(whys_at(i), a, code);
    }
    for (int group = 0; group <= 2; group++) {
        for (int i = 0; i < whys_count(); i++) {
            if (near[i] == group) {
                out[n++] = i;
            }
        }
    }
    return n;
}
