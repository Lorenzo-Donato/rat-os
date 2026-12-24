#ifndef _WIN32
#  define _POSIX_C_SOURCE 200809L
#endif
#include "core/process.h"

#include <stdio.h>
#include <string.h>

enum { ARGS = 6 };

/* Bytes past what fits are read and dropped, so the child never stalls. */
static void keep(Process *p, const char *bytes, size_t n)
{
    const size_t room = sizeof p->text - 1 - p->used;
    const size_t fits = n < room ? n : room;
    memcpy(p->text + p->used, bytes, fits);
    p->used += fits;
    p->text[p->used] = 0;
}

#ifdef _WIN32

#include <windows.h>

static double now(void)
{
    return (double)GetTickCount64() / 1000;
}

static bool launch(Process *p, const char *program, const char *const *args)
{
    char line[1024];
    int at = snprintf(line, sizeof line, "\"%s\"", program);
    for (int i = 0; args[i] != NULL && at < (int)sizeof line; i++) {
        at += snprintf(line + at, sizeof line - (size_t)at, " %s", args[i]);
    }
    if (at >= (int)sizeof line) {
        return false;
    }
    SECURITY_ATTRIBUTES inherited = {.nLength = sizeof inherited, .bInheritHandle = TRUE};
    HANDLE from = NULL;
    HANDLE to = NULL;
    if (!CreatePipe(&from, &to, &inherited, 0)) {
        return false;
    }
    SetHandleInformation(from, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOA how = {.cb = sizeof how, .dwFlags = STARTF_USESTDHANDLES, .hStdOutput = to, .hStdError = to};
    PROCESS_INFORMATION it;
    const BOOL ok = CreateProcessA(program, line, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &how, &it);
    CloseHandle(to);
    if (!ok) {
        CloseHandle(from);
        return false;
    }
    CloseHandle(it.hThread);
    p->child = (intptr_t)it.hProcess;
    p->pipe = (intptr_t)from;
    return true;
}

static void drain(Process *p)
{
    char bytes[512];
    DWORD there = 0;
    DWORD n = 0;
    while (PeekNamedPipe((HANDLE)p->pipe, NULL, 0, NULL, &there, NULL) && there > 0 &&
           ReadFile((HANDLE)p->pipe, bytes, there < sizeof bytes ? there : (DWORD)sizeof bytes, &n, NULL) && n > 0) {
        keep(p, bytes, n);
    }
}

static bool ended(Process *p)
{
    DWORD code = 0;
    if (WaitForSingleObject((HANDLE)p->child, 0) != WAIT_OBJECT_0) {
        return false;
    }
    p->exit_code = GetExitCodeProcess((HANDLE)p->child, &code) && code <= 255 ? (int)code : -1;
    return true;
}

static void kill_it(Process *p)
{
    TerminateProcess((HANDLE)p->child, 1);
    WaitForSingleObject((HANDLE)p->child, 1000);
}

static void let_go(Process *p)
{
    CloseHandle((HANDLE)p->pipe);
    CloseHandle((HANDLE)p->child);
}

#else

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

static bool launch(Process *p, const char *program, const char *const *args)
{
    char *line[ARGS + 2] = {(char *)program};
    for (int i = 0; i < ARGS && args[i] != NULL; i++) {
        line[i + 1] = (char *)args[i];
    }
    int ends[2];
    if (pipe(ends) != 0) {
        return false;
    }
    fcntl(ends[0], F_SETFD, FD_CLOEXEC);
    fcntl(ends[1], F_SETFD, FD_CLOEXEC);
    fcntl(ends[0], F_SETFL, O_NONBLOCK);
    posix_spawn_file_actions_t files;
    pid_t pid = 0;
    bool ok = posix_spawn_file_actions_init(&files) == 0;
    if (ok) {
        ok = posix_spawn_file_actions_adddup2(&files, ends[1], STDOUT_FILENO) == 0 &&
             posix_spawn_file_actions_addopen(&files, STDIN_FILENO, "/dev/null", O_RDONLY, 0) == 0 &&
             posix_spawn(&pid, program, &files, NULL, line, environ) == 0;
        posix_spawn_file_actions_destroy(&files);
    }
    close(ends[1]);
    if (!ok) {
        close(ends[0]);
        return false;
    }
    p->child = (intptr_t)pid;
    p->pipe = (intptr_t)ends[0];
    return true;
}

static void drain(Process *p)
{
    char bytes[512];
    ssize_t n;
    while ((n = read((int)p->pipe, bytes, sizeof bytes)) > 0 || (n < 0 && errno == EINTR)) {
        keep(p, bytes, n > 0 ? (size_t)n : 0);
    }
}

static bool ended(Process *p)
{
    int status = 0;
    const pid_t who = waitpid((pid_t)p->child, &status, WNOHANG);
    if (who == 0 || (who < 0 && errno == EINTR)) {
        return false;
    }
    p->exit_code = who > 0 && WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    return true;
}

static void kill_it(Process *p)
{
    kill((pid_t)p->child, SIGKILL);
    while (waitpid((pid_t)p->child, NULL, 0) < 0 && errno == EINTR) {
    }
}

static void let_go(Process *p)
{
    close((int)p->pipe);
}

#endif

bool process_start(Process *p, const char *program, const char *const *args)
{
    process_stop(p);
    memset(p, 0, sizeof *p);
    p->started = launch(p, program, args);
    p->since = now();
    return p->started;
}

bool process_running(Process *p)
{
    if (!p->started) {
        return false;
    }
    const bool over = ended(p); /* first: what it wrote before ending is in the pipe */
    drain(p);
    if (over) {
        let_go(p);
        p->started = false;
    }
    return !over;
}

double process_seconds(const Process *p)
{
    return now() - p->since;
}

void process_stop(Process *p)
{
    if (p->started) {
        kill_it(p);
        let_go(p);
        p->started = false;
        p->exit_code = -1;
    }
}
