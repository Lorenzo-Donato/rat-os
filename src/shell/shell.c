#include "shell/command.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "core/i18n.h"

#define TEXT_BYTES 256
#define ARG_BYTES 256

void shell_say(const Call *c, const char *text, ShellTone tone)
{
    c->sh->print(c->sh->ctx, text, tone);
}

void shell_sayf(const Call *c, ShellTone tone, const char *fmt, ...)
{
    char text[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    shell_say(c, text, tone);
}

void shell_prompt(const Shell *sh, char *out, size_t size)
{
    const char *who = i18n_lang() == LANG_EN ? "operator" : "operador";
    if (!sh->in_arena) {
        snprintf(out, size, "%s@ratos:~$ ", who);
    } else {
        snprintf(out, size, "%s@ratos:~/arena%s%s$ ", who, sh->cwd[0] ? "/" : "", sh->cwd);
    }
}

/* Applies "." and ".." to a path under ~. Fails above ~. */
static WtError normalize(const char *path, char *out, size_t size)
{
    size_t len = 0;
    out[0] = 0;
    for (const char *p = path + strspn(path, "/"); *p != 0; p += strspn(p, "/")) {
        size_t n = strcspn(p, "/");
        if (n == 2 && p[0] == '.' && p[1] == '.') {
            if (len == 0) {
                return WT_BAD_PATH;
            }
            while (len > 0 && out[--len] != '/') {
            }
            out[len] = 0;
        } else if (n != 1 || p[0] != '.') {
            if (len + n + 2 > size) {
                return WT_BAD_PATH;
            }
            len += (size_t)snprintf(out + len, size - len, "%s%.*s", len > 0 ? "/" : "", (int)n, p);
        }
        p += n;
    }
    return WT_OK;
}

/* Where an argument points: home is true for ~ itself, otherwise out is
 * a path of the project. "/" at the start means the project's root. */
static WtError locate(const Shell *sh, const char *arg, bool *home, char out[WT_PATH_BYTES])
{
    char full[ARG_BYTES + WT_PATH_BYTES + 16];
    char path[sizeof full];
    out[0] = 0;
    *home = false;
    if (arg[0] == '~' && (arg[1] == 0 || arg[1] == '/')) {
        snprintf(full, sizeof full, "%s", arg + 1);
    } else if (arg[0] == '/') {
        snprintf(full, sizeof full, "arena%s", arg);
    } else {
        snprintf(full, sizeof full, "%s%s/%s", sh->in_arena ? "arena/" : "", sh->in_arena ? sh->cwd : "", arg);
    }
    WtError e = normalize(full, path, sizeof path);
    if (e != WT_OK) {
        return e;
    }
    if (path[0] == 0) {
        *home = true;
        return WT_OK;
    }
    size_t first = strcspn(path, "/");
    if (first != 5 || strncmp(path, "arena", 5) != 0) {
        return WT_NOT_FOUND;
    }
    return wt_resolve("", path[5] == '/' ? path + 6 : "", out, WT_PATH_BYTES);
}

/* An argument that must be inside the project. */
static WtError resolve(Call *c, const char *arg, char out[WT_PATH_BYTES])
{
    bool home;
    c->blame = arg;
    WtError e = locate(c->sh, arg, &home, out);
    return e == WT_OK && home ? WT_BAD_PATH : e;
}

/* An argument that must be a folder; ~ counts. */
static WtError resolve_dir(Call *c, const char *arg, bool *home, char out[WT_PATH_BYTES])
{
    c->blame = arg;
    WtError e = locate(c->sh, arg, home, out);
    if (e != WT_OK || *home || wt_is_dir(c->wt, out)) {
        return e;
    }
    return wt_find(c->wt, out) >= 0 ? WT_NOT_DIR : WT_NOT_FOUND;
}

/* --- commands --------------------------------------------------------------- */

static WtError cmd_pwd(Call *c)
{
    char line[WT_PATH_BYTES + 16];
    snprintf(line, sizeof line, c->sh->in_arena ? "~/arena%s%s" : "~", c->sh->cwd[0] ? "/" : "", c->sh->cwd);
    shell_say(c, line, TONE_PLAIN);
    return WT_OK;
}

static WtError cmd_cd(Call *c)
{
    const char *arg = c->args[0][0] != 0 ? c->args[0] : "~";
    if (!c->sh->in_arena && strcmp(arg, "..") == 0) {
        return WT_OK; /* already at the top of what the operator can see */
    }
    bool home;
    char path[WT_PATH_BYTES];
    WtError e = resolve_dir(c, arg, &home, path);
    if (e == WT_OK) {
        c->sh->in_arena = !home;
        snprintf(c->sh->cwd, sizeof c->sh->cwd, "%s", path);
    }
    return e;
}

static WtError cmd_ls(Call *c)
{
    bool home;
    char path[WT_PATH_BYTES];
    WtError e = resolve_dir(c, c->args[0], &home, path);
    if (e != WT_OK) {
        return e;
    }
    if (home) {
        shell_say(c, "arena/", TONE_FOLDER);
        return WT_OK;
    }
    int kids[WT_MAX_NODES];
    int n = wt_list(c->wt, path, kids, WT_MAX_NODES);
    char line[TEXT_BYTES] = "";
    for (int i = 0; i < n; i++) {
        const WtNode *node = &c->wt->nodes[kids[i]];
        char item[WT_PATH_BYTES + 4];
        snprintf(item, sizeof item, "%s%s  ", wt_basename(node->path), node->is_dir ? "/" : "");
        if (strlen(line) + strlen(item) >= (size_t)c->sh->width) {
            shell_say(c, line, TONE_PLAIN);
            line[0] = 0;
        }
        strncat(line, item, sizeof line - strlen(line) - 1);
    }
    if (line[0] != 0) {
        shell_say(c, line, TONE_PLAIN);
    }
    return WT_OK;
}

/* True if no later node sits in the same folder as node i. */
static bool last_in_folder(const Worktree *wt, int i)
{
    int depth = wt_depth(wt->nodes[i].path);
    for (int j = i + 1; j < wt->count; j++) {
        int d = wt_depth(wt->nodes[j].path);
        if (d <= depth) {
            return d < depth;
        }
    }
    return true;
}

static WtError cmd_tree(Call *c)
{
    shell_say(c, "arena/", TONE_FOLDER);
    for (int i = 0; i < c->wt->count; i++) {
        const WtNode *n = &c->wt->nodes[i];
        char line[TEXT_BYTES];
        size_t used = 0;
        for (int d = 0; d < wt_depth(n->path); d++) {
            used += (size_t)snprintf(line + used, sizeof line - used, "\xe2\x94\x82   ");
        }
        snprintf(line + used, sizeof line - used, "%s %s%s",
                 last_in_folder(c->wt, i) ? "\xe2\x94\x94\xe2\x94\x80\xe2\x94\x80" : "\xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80",
                 wt_basename(n->path), n->is_dir ? "/" : "");
        shell_say(c, line, n->is_dir ? TONE_FOLDER : TONE_PLAIN);
    }
    return WT_OK;
}

static WtError cmd_cat(Call *c)
{
    char path[WT_PATH_BYTES];
    WtError e = resolve(c, c->args[0], path);
    if (e != WT_OK) {
        return e;
    }
    const char *text = wt_read(c->wt, path);
    if (text == NULL) {
        return wt_find(c->wt, path) >= 0 ? WT_IS_DIR : WT_NOT_FOUND;
    }
    for (int shown = 0; *text != 0 && shown < c->sh->height; shown++) {
        size_t len = strcspn(text, "\n");
        char line[TEXT_BYTES];
        snprintf(line, sizeof line, "%.*s", (int)(len < sizeof line ? len : sizeof line - 1), text);
        shell_say(c, line, TONE_PLAIN);
        text += len + (text[len] == '\n');
    }
    return WT_OK;
}

static WtError cmd_mkdir(Call *c)
{
    char path[WT_PATH_BYTES];
    WtError e = resolve(c, c->args[0], path);
    return e == WT_OK ? wt_mkdir(c->wt, path) : e;
}

static WtError cmd_touch(Call *c)
{
    char path[WT_PATH_BYTES];
    WtError e = resolve(c, c->args[0], path);
    return e == WT_OK ? wt_touch(c->wt, path) : e;
}

static WtError cmd_rm(Call *c)
{
    bool recursive = strcmp(c->args[0], "-r") == 0;
    const char *target = c->args[recursive ? 1 : 0];
    if (target[0] == 0) {
        return WT_BAD_PATH; /* never fall back to the current folder */
    }
    char path[WT_PATH_BYTES];
    WtError e = resolve(c, target, path);
    if (e != WT_OK) return e;
    bool main_file = strcmp(path, "bot.c") == 0 && wt_read(c->wt, path) != NULL;
    if (main_file && !shell_keep(c, tr(S_SH_BEFORE_RM), true)) return WT_OK;
    e = wt_remove(c->wt, path, recursive);
    if (main_file && e == WT_OK) {
        shell_sayf(c, TONE_FOLDER, tr(S_SH_RESTORE_RM), project_history(c->project)->last);
    }
    return e;
}

static WtError cmd_mv(Call *c)
{
    char from[WT_PATH_BYTES];
    char to[WT_PATH_BYTES];
    WtError e = resolve(c, c->args[0], from);
    if (e == WT_OK) {
        e = resolve(c, c->args[1], to);
    }
    if (e != WT_OK) {
        return e;
    }
    /* "mv a.c src" puts a.c inside the folder src */
    if (wt_is_dir(c->wt, to) && to[0] != 0) {
        char inside[WT_PATH_BYTES * 2];
        snprintf(inside, sizeof inside, "%s/%s", to, wt_basename(from));
        e = wt_resolve("", inside, to, sizeof to);
    }
    c->blame = c->args[0];
    return e == WT_OK ? wt_move(c->wt, from, to) : e;
}

static WtError cmd_edit(Call *c)
{
    char path[WT_PATH_BYTES];
    WtError e = resolve(c, c->args[0], path);
    if (e != WT_OK) {
        return e;
    }
    if (wt_is_dir(c->wt, path)) {
        return WT_IS_DIR;
    }
    if (wt_find(c->wt, path) < 0) {
        e = wt_touch(c->wt, path); /* like any editor: a new name is a new file */
    }
    if (e == WT_OK) {
        snprintf(c->sh->edit, sizeof c->sh->edit, "%s", path);
    }
    return e;
}

static WtError cmd_build(Call *c)
{
    shell_say(c, tr(S_VM_BUILD), TONE_FOLDER);
    static BotProgram prog;  /* large; nothing outside this command uses it */
    bot_init(&prog);
    bool ok = bot_build(&prog, c->wt);
    char line[VM_MSG_BYTES + 96];
    for (int i = 0; i < prog.result.warning_count; i++) {
        vm_format_warning(&prog.result.warnings[i], "arena", line, sizeof line);
        shell_say(c, line, TONE_FOLDER);
    }
    if (ok) {
        snprintf(line, sizeof line, tr(S_AR_BUILD_OK), 1, prog.file_count, prog.result.warning_count);
    } else {
        vm_format_diag(&prog.result.diag, "arena", line, sizeof line);
    }
    shell_say(c, line, ok ? TONE_GOOD : TONE_ERROR);
    bot_free(&prog);
    return WT_OK;
}

/* --- dispatch --------------------------------------------------------------- */

typedef struct {
    const char *name;
    WtError (*run)(Call *c);
    int min_args;
    bool changes;      /* save the project when it succeeds */
    const char *usage;
} Command;

static const Command commands[] = {
    {"pwd", cmd_pwd, 0, false, "pwd"},
    {"cd", cmd_cd, 0, false, "cd src"},
    {"ls", cmd_ls, 0, false, "ls src"},
    {"tree", cmd_tree, 0, false, "tree"},
    {"cat", cmd_cat, 1, false, "cat bot.c"},
    {"mkdir", cmd_mkdir, 1, true, "mkdir src"},
    {"touch", cmd_touch, 1, true, "touch src/mapa.c"},
    {"rm", cmd_rm, 1, true, "rm velho.c, rm -r pasta"},
    {"mv", cmd_mv, 2, true, "mv bot.c src/bot.c"},
    {"edit", cmd_edit, 1, true, "edit bot.c"},
    {"build", cmd_build, 0, false, "build"},
    {"make", cmd_build, 0, false, "make"},
    {"cc", cmd_build, 0, false, "cc"},
    {"gcc", cmd_build, 0, false, "gcc"},
    {"compile", cmd_build, 0, false, "compile"},
    {"compilar", cmd_build, 0, false, "compilar"},
    {"test", cmd_test, 0, false, "test"},
    {"commit", cmd_commit, 1, false, "commit busca migalhas"},
    {"log", cmd_log, 0, false, "log"},
    {"diff", cmd_diff, 0, false, "diff 2"},
    {"restore", cmd_restore, 1, true, "restore 2"},
    {"export", cmd_export, 1, false, "export minha-colonia"},
    {"import", cmd_import, 1, true, "import minha-colonia"},
    {"desafiar", cmd_challenge, 1, false, "desafiar colonia-da-ana"},
    {"challenge", cmd_challenge, 1, false, "challenge annas-colony"},
};
#define COMMAND_COUNT ((int)(sizeof commands / sizeof commands[0]))

static const Command *find_command(const char *name)
{
    for (int i = 0; i < COMMAND_COUNT; i++) {
        if (strcmp(commands[i].name, name) == 0) {
            return &commands[i];
        }
    }
    return NULL;
}

/* Every command by index: the shell's, then the caller's. */
static const char *command_name(const Shell *sh, int i)
{
    if (i < COMMAND_COUNT) {
        return commands[i].name;
    }
    return sh->other != NULL ? sh->other(i - COMMAND_COUNT) : NULL;
}

bool shell_run(Shell *sh, Project *p, const char *line)
{
    char word[ARG_BYTES] = "";
    char a1[ARG_BYTES] = "";
    char a2[ARG_BYTES] = "";
    int words = sscanf(line, "%255s %255s %255s", word, a1, a2);
    const Command *cmd = find_command(word);
    if (cmd == NULL) {
        return false;
    }
    const char *rest = line + strspn(line, " ");
    rest += strcspn(rest, " ");
    Call call = {sh, p, &p->wt, {a1, a2}, rest + strspn(rest, " "), a1};
    char msg[ARG_BYTES * 2 + 128];
    if (words - 1 < cmd->min_args) {
        snprintf(msg, sizeof msg, tr(S_SH_USAGE), word, cmd->usage);
        shell_say(&call, msg, TONE_ERROR);
        return true;
    }
    WtError e = cmd->run(&call);
    if (e != WT_OK) {
        snprintf(msg, sizeof msg, "%s: %s: %s", word, call.blame, wt_error_text(e));
        shell_say(&call, msg, TONE_ERROR);
        if (!sh->in_arena) {
            shell_say(&call, tr(S_SH_ONLY_ARENA), TONE_FOLDER);
        }
    } else if (cmd->changes && !project_save(p)) {
        shell_say(&call, tr(S_AR_SAVE_FAIL), TONE_ERROR);
    }
    return true;
}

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
    for (int i = 0; (name = command_name(sh, i)) != NULL; i++) {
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
    bool there = resolve(c, file, path) == WT_OK && wt_read(c->wt, path) != NULL;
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
    for (int i = 0; (name = command_name(sh, i)) != NULL; i++) {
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
    if (locate(sh, folder, &home, path) != WT_OK) {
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
