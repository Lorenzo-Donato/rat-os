#include "shell/shell.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "core/i18n.h"

#define LINE_BYTES 256
#define ARG_BYTES 256

/* What one command works with. */
typedef struct {
    Shell *sh;
    Project *project;
    Worktree *wt;
    const char *args[2];      /* "" when missing */
    const char *blame;        /* the argument an error is about */
} Call;

static void say(const Call *c, const char *text, ShellTone tone)
{
    c->sh->print(c->sh->ctx, text, tone);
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

/* Resolves an argument. "~" and "~/arena" are the project's root, and so
 * is "arena" typed from ~, where ls shows it. */
static WtError resolve(Call *c, const char *arg, char out[WT_PATH_BYTES])
{
    c->blame = arg;
    if (!c->sh->in_arena && strncmp(arg, "arena", 5) == 0 && (arg[5] == 0 || arg[5] == '/')) {
        return wt_resolve("", arg[5] == '/' ? arg + 6 : "", out, WT_PATH_BYTES);
    }
    if (strcmp(arg, "~") == 0 || strcmp(arg, "~/arena") == 0) {
        out[0] = 0;
        return WT_OK;
    }
    if (strncmp(arg, "~/arena/", 8) == 0) {
        return wt_resolve("", arg + 8, out, WT_PATH_BYTES);
    }
    return wt_resolve(c->sh->in_arena ? c->sh->cwd : "", arg, out, WT_PATH_BYTES);
}

static WtError resolve_dir(Call *c, const char *arg, char out[WT_PATH_BYTES])
{
    WtError e = resolve(c, arg, out);
    if (e != WT_OK || wt_is_dir(c->wt, out)) {
        return e;
    }
    return wt_find(c->wt, out) >= 0 ? WT_NOT_DIR : WT_NOT_FOUND;
}

/* --- commands --------------------------------------------------------------- */

static WtError cmd_pwd(Call *c)
{
    char line[WT_PATH_BYTES + 16];
    snprintf(line, sizeof line, c->sh->in_arena ? "~/arena%s%s" : "~", c->sh->cwd[0] ? "/" : "", c->sh->cwd);
    say(c, line, TONE_PLAIN);
    return WT_OK;
}

static WtError cmd_cd(Call *c)
{
    const char *arg = c->args[0];
    if (arg[0] == 0 || strcmp(arg, "~") == 0) {
        c->sh->in_arena = false;
        c->sh->cwd[0] = 0;
        return WT_OK;
    }
    if (!c->sh->in_arena && strcmp(arg, "..") == 0) {
        return WT_OK; /* already at the top of what the operator can see */
    }
    char path[WT_PATH_BYTES];
    WtError e = resolve_dir(c, arg, path);
    if (e == WT_OK) {
        c->sh->in_arena = true;
        snprintf(c->sh->cwd, sizeof c->sh->cwd, "%s", path);
    }
    return e;
}

static WtError cmd_ls(Call *c)
{
    if (!c->sh->in_arena && c->args[0][0] == 0) {
        say(c, "arena/", TONE_FOLDER);
        return WT_OK;
    }
    char path[WT_PATH_BYTES];
    WtError e = resolve_dir(c, c->args[0], path);
    if (e != WT_OK) {
        return e;
    }
    int kids[WT_MAX_NODES];
    int n = wt_list(c->wt, path, kids, WT_MAX_NODES);
    char line[LINE_BYTES] = "";
    for (int i = 0; i < n; i++) {
        const WtNode *node = &c->wt->nodes[kids[i]];
        char item[WT_PATH_BYTES + 4];
        snprintf(item, sizeof item, "%s%s  ", wt_basename(node->path), node->is_dir ? "/" : "");
        if (strlen(line) + strlen(item) >= (size_t)c->sh->width) {
            say(c, line, TONE_PLAIN);
            line[0] = 0;
        }
        strncat(line, item, sizeof line - strlen(line) - 1);
    }
    if (line[0] != 0) {
        say(c, line, TONE_PLAIN);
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
    say(c, "arena/", TONE_FOLDER);
    for (int i = 0; i < c->wt->count; i++) {
        const WtNode *n = &c->wt->nodes[i];
        char line[LINE_BYTES];
        size_t used = 0;
        for (int d = 0; d < wt_depth(n->path); d++) {
            used += (size_t)snprintf(line + used, sizeof line - used, "\xe2\x94\x82   ");
        }
        snprintf(line + used, sizeof line - used, "%s %s%s",
                 last_in_folder(c->wt, i) ? "\xe2\x94\x94\xe2\x94\x80\xe2\x94\x80" : "\xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80",
                 wt_basename(n->path), n->is_dir ? "/" : "");
        say(c, line, n->is_dir ? TONE_FOLDER : TONE_PLAIN);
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
        char line[LINE_BYTES];
        snprintf(line, sizeof line, "%.*s", (int)(len < sizeof line ? len : sizeof line - 1), text);
        say(c, line, TONE_PLAIN);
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
    return e == WT_OK ? wt_remove(c->wt, path, recursive) : e;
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

static WtError cmd_build(Call *c)
{
    static BotProgram prog;  /* large; nothing outside this command uses it */
    bot_init(&prog);
    bool ok = bot_build(&prog, c->wt);
    char line[VM_MSG_BYTES + 96];
    for (int i = 0; i < prog.result.warning_count; i++) {
        vm_format_warning(&prog.result.warnings[i], "arena", line, sizeof line);
        say(c, line, TONE_FOLDER);
    }
    if (ok) {
        snprintf(line, sizeof line, tr(S_AR_BUILD_OK), 1, prog.file_count, prog.result.warning_count);
    } else {
        vm_format_diag(&prog.result.diag, "arena", line, sizeof line);
    }
    say(c, line, ok ? TONE_GOOD : TONE_ERROR);
    bot_free(&prog);
    return WT_OK;
}

/* --- dispatch --------------------------------------------------------------- */

typedef struct {
    const char *name;
    WtError (*run)(Call *c);
    int min_args;
    bool changes;      /* save the project when it succeeds */
} Command;

static const Command commands[] = {
    {"pwd", cmd_pwd, 0, false},       {"cd", cmd_cd, 0, false},         {"ls", cmd_ls, 0, false},
    {"tree", cmd_tree, 0, false},     {"cat", cmd_cat, 1, false},       {"mkdir", cmd_mkdir, 1, true},
    {"touch", cmd_touch, 1, true},    {"rm", cmd_rm, 1, true},          {"mv", cmd_mv, 2, true},
    {"build", cmd_build, 0, false},   {"make", cmd_build, 0, false},    {"cc", cmd_build, 0, false},
    {"gcc", cmd_build, 0, false},     {"compile", cmd_build, 0, false}, {"compilar", cmd_build, 0, false},
};

static const Command *find_command(const char *name)
{
    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; i++) {
        if (strcmp(commands[i].name, name) == 0) {
            return &commands[i];
        }
    }
    return NULL;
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
    Call call = {sh, p, &p->wt, {a1, a2}, a1};
    char msg[ARG_BYTES * 2 + 128];
    if (words - 1 < cmd->min_args) {
        snprintf(msg, sizeof msg, "%s: ?", word);
        say(&call, msg, TONE_ERROR);
        return true;
    }
    WtError e = cmd->run(&call);
    if (e != WT_OK) {
        snprintf(msg, sizeof msg, "%s: %s: %s", word, call.blame, wt_error_text(e));
        say(&call, msg, TONE_ERROR);
    } else if (cmd->changes && !project_save(p)) {
        say(&call, tr(S_AR_SAVE_FAIL), TONE_ERROR);
    }
    return true;
}
