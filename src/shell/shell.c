#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "core/i18n.h"
#include "shell/command.h"
#include "shell/shell_parts.h"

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
static WtError shell_normalize(const char *path, char *out, size_t size)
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
WtError shell_locate(const Shell *sh, const char *arg, bool *home, char out[WT_PATH_BYTES])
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
    WtError e = shell_normalize(full, path, sizeof path);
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
WtError shell_resolve(Call *c, const char *arg, char out[WT_PATH_BYTES])
{
    bool home;
    c->blame = arg;
    WtError e = shell_locate(c->sh, arg, &home, out);
    return e == WT_OK && home ? WT_BAD_PATH : e;
}

/* An argument that must be a folder; ~ counts. */
WtError shell_resolve_dir(Call *c, const char *arg, bool *home, char out[WT_PATH_BYTES])
{
    c->blame = arg;
    WtError e = shell_locate(c->sh, arg, home, out);
    if (e != WT_OK || *home || wt_is_dir(c->wt, out)) {
        return e;
    }
    return wt_find(c->wt, out) >= 0 ? WT_NOT_DIR : WT_NOT_FOUND;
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

static const Command shell_commands[] = {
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
#define COMMAND_COUNT ((int)(sizeof shell_commands / sizeof shell_commands[0]))

static const Command *shell_find_command(const char *name)
{
    for (int i = 0; i < COMMAND_COUNT; i++) {
        if (strcmp(shell_commands[i].name, name) == 0) {
            return &shell_commands[i];
        }
    }
    return NULL;
}

/* Every command by index: the shell's, then the caller's. */
const char *shell_command_name(const Shell *sh, int i)
{
    if (i < COMMAND_COUNT) {
        return shell_commands[i].name;
    }
    return sh->other != NULL ? sh->other(i - COMMAND_COUNT) : NULL;
}

bool shell_run(Shell *sh, Project *p, const char *line)
{
    char word[ARG_BYTES] = "";
    char a1[ARG_BYTES] = "";
    char a2[ARG_BYTES] = "";
    int words = sscanf(line, "%255s %255s %255s", word, a1, a2);
    const Command *cmd = shell_find_command(word);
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
