/* What the shell says of a line it does not know, and what Tab completes. */
#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "core/i18n.h"
#include "shell/command.h"
#include "shell/shell_parts.h"

/* --- unknown lines ---------------------------------------------------------- */

static bool ends_with(const char *s, const char *end)
{
    size_t n = strlen(s);
    size_t m = strlen(end);
    return n > m && strcmp(s + n - m, end) == 0;
}

/* Edits to turn a into b: letters added, removed, changed, or two
 * neighbours swapped (sl for ls). Big for words too long to be a typo. */
static int typing_distance(const char *a, const char *b)
{
    enum { MAX = 12 };
    int n = (int)strlen(a);
    int m = (int)strlen(b);
    int d[MAX + 1][MAX + 1];
    if (n > MAX || m > MAX) {
        return 100;
    }
    for (int i = 0; i <= n; i++) {
        for (int j = 0; j <= m; j++) {
            if (i == 0 || j == 0) {
                d[i][j] = i + j;
                continue;
            }
            int best = d[i - 1][j - 1] + (a[i - 1] != b[j - 1]);
            best = d[i - 1][j] + 1 < best ? d[i - 1][j] + 1 : best;
            best = d[i][j - 1] + 1 < best ? d[i][j - 1] + 1 : best;
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] && d[i - 2][j - 2] + 1 < best) {
                best = d[i - 2][j - 2] + 1;
            }
            d[i][j] = best;
        }
    }
    return d[n][m];
}

static const char *closest_command(const Shell *sh, const char *word)
{
    const char *found = NULL;
    int best = strlen(word) <= 3 ? 2 : 3; /* one mistake in a short word, two in a long one */
    const char *name;
    for (int i = 0; (name = shell_command_name(sh, i)) != NULL; i++) {
        int d = typing_distance(word, name);
        if (d < best && d < (int)strlen(word)) {
            best = d;
            found = name;
        }
    }
    return found;
}

/* "./bot.c", "bot.c": source is text, and the machine runs programs. */
static void explain_source(Call *c, const char *word)
{
    const char *file = strncmp(word, "./", 2) == 0 ? word + 2 : word;
    char path[WT_PATH_BYTES];
    char msg[ARG_BYTES + 256];
    bool there = shell_resolve(c, file, path) == WT_OK && wt_read(c->wt, path) != NULL;
    snprintf(msg, sizeof msg, tr(ends_with(file, ".h") ? S_SH_IS_HEADER : S_SH_IS_SOURCE), file);
    shell_say(c, msg, TONE_ERROR);
    if (there) {
        snprintf(msg, sizeof msg, tr(S_SH_HOW_TO_RUN), file);
        shell_say(c, msg, TONE_FOLDER);
    } else {
        snprintf(msg, sizeof msg, "%s: %s", file, wt_error_text(WT_NOT_FOUND));
        shell_say(c, msg, TONE_ERROR);
        shell_say(c, tr(c->sh->in_arena ? S_SH_LIST_FILES : S_SH_ONLY_ARENA), TONE_FOLDER);
    }
}

void shell_explain(Shell *sh, Project *p, const char *line)
{
    char word[ARG_BYTES] = "";
    char msg[ARG_BYTES + 128];
    sscanf(line, "%255s", word);
    Call call = {sh, p, &p->wt, {"", ""}, "", word};
    if (ends_with(word, ".c") || ends_with(word, ".h")) {
        explain_source(&call, word);
        return;
    }
    if (strncmp(word, "./", 2) == 0) {
        shell_say(&call, tr(S_SH_NO_BINARY), TONE_ERROR);
        return;
    }
    if (strcmp(word, "int") == 0 || strcmp(word, "void") == 0 || strcmp(word, "return") == 0 ||
        strncmp(word, "#include", 8) == 0 || strchr(word, '(') || strchr(line, ';')) {
        shell_say(&call, tr(S_SH_C_INPUT), TONE_FOLDER);
        return;
    }
    snprintf(msg, sizeof msg, "%s%s", tr(S_TERM_UNKNOWN), word);
    shell_say(&call, msg, TONE_ERROR);
    const char *meant = closest_command(sh, word);
    if (meant != NULL) {
        snprintf(msg, sizeof msg, tr(S_SH_DID_YOU_MEAN), meant);
    }
    shell_say(&call, meant != NULL ? msg : tr(S_SH_SEE_HELP), TONE_FOLDER);
}

/* --- Tab -------------------------------------------------------------------- */

#define MATCH_MAX 64

typedef struct {
    char at[MATCH_MAX][WT_PATH_BYTES];
    int count;
    size_t prefix;     /* bytes already typed */
} Matches;

static void offer(Matches *m, const char *name, const char *end, const char *typed)
{
    if (m->count < MATCH_MAX && strncmp(name, typed, m->prefix) == 0) {
        snprintf(m->at[m->count++], sizeof m->at[0], "%s%s", name, end);
    }
}

static void offer_commands(const Shell *sh, const char *typed, Matches *m)
{
    const char *name;
    m->prefix = strlen(typed);
    for (int i = 0; (name = shell_command_name(sh, i)) != NULL; i++) {
        offer(m, name, " ", typed);
    }
}

static void offer_paths(const Shell *sh, const Worktree *wt, const char *typed, bool folders_only, Matches *m)
{
    const char *slash = strrchr(typed, '/');
    const char *name = slash != NULL ? slash + 1 : typed;
    char folder[ARG_BYTES];
    char path[WT_PATH_BYTES];
    bool home;
    snprintf(folder, sizeof folder, "%.*s", (int)(name - typed), typed);
    m->prefix = strlen(name);
    if (shell_locate(sh, folder, &home, path) != WT_OK) {
        return;
    }
    if (home) {
        offer(m, "arena", "/", name);
        return;
    }
    int kids[WT_MAX_NODES];
    int n = wt_is_dir(wt, path) ? wt_list(wt, path, kids, WT_MAX_NODES) : 0;
    for (int i = 0; i < n; i++) {
        const WtNode *node = &wt->nodes[kids[i]];
        if (node->is_dir || !folders_only) {
            offer(m, wt_basename(node->path), node->is_dir ? "/" : " ", name);
        }
    }
}

/* How many bytes all the matches share. */
static size_t shared_prefix(const Matches *m)
{
    size_t n = strlen(m->at[0]);
    for (int i = 1; i < m->count; i++) {
        size_t k = 0;
        while (k < n && m->at[i][k] == m->at[0][k]) {
            k++;
        }
        n = k;
    }
    return n;
}

static void list_matches(Shell *sh, const Matches *m)
{
    char line[TEXT_BYTES] = "";
    for (int i = 0; i < m->count; i++) {
        if (strlen(line) + strlen(m->at[i]) + 2 >= (size_t)sh->width) {
            sh->print(sh->ctx, line, TONE_PLAIN);
            line[0] = 0;
        }
        strncat(line, m->at[i], sizeof line - strlen(line) - 1);
        strncat(line, " ", sizeof line - strlen(line) - 1);
    }
    sh->print(sh->ctx, line, TONE_PLAIN);
}

void shell_complete(Shell *sh, Project *p, char *line, size_t size)
{
    static Matches m;
    const char *start = line + strspn(line, " ");
    const char *space = strrchr(start, ' ');
    const char *typed = space != NULL ? space + 1 : start;
    m.count = 0;
    if (space == NULL) {
        offer_commands(sh, typed, &m);
    } else if (strlen(typed) < ARG_BYTES) {
        offer_paths(sh, &p->wt, typed, strncmp(start, "cd ", 3) == 0, &m);
    }
    if (m.count == 0) {
        return;
    }
    size_t shared = shared_prefix(&m);
    size_t used = strlen(line);
    if (shared > m.prefix && used + shared - m.prefix < size) {
        snprintf(line + used, size - used, "%.*s", (int)(shared - m.prefix), m.at[0] + m.prefix);
    } else if (m.count > 1) {
        list_matches(sh, &m);
    }
}
