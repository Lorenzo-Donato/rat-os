#ifndef RATOS_RUN_CODE_H
#define RATOS_RUN_CODE_H

#include "arena/bot.h"
#include "arena/run_text.h"
#include "core/worktree.h"

/* The C that a run hands over, and the one its rivals run. Every module
 * and every task has one program here; how much of it is written depends
 * on who gets it. The rivals get all of it, under the same rules. */

typedef enum {
    CODE_WHOLE,    /* it works */
    CODE_GAPS,     /* it works, or will, once the rule is written */
    CODE_SHOWN,    /* the same, but a module's example is in comments */
    CODE_WORDS,    /* what can be called, and nothing else */
    CODE_BARE      /* the function the game calls */
} CodeHelp;

#define RUN_TASK_FILE "tarefa.c"

void run_starter_project(Worktree *wt);
/* Only the files every run begins with: bot.c, lib.h, lib.c, obras.c. */
const char *run_starter_file(const char *path);

void module_code(Module m, CodeHelp help, char *out, size_t size);
void task_code(const Arena *a, Side side, CodeHelp help, char *out, size_t size);
/* Its part for the task that asks for a module. */
void proof_code(CodeText *t, const Arena *a, Side side, bool whole);

/* How a program of the game takes the round's task. */
typedef enum {
    PART_IGNORES,  /* it has not read it: it may even spoil it */
    PART_SOLVES,
    PART_SPARES    /* an ally: the task is the player's, and it keeps out of the way */
} TaskPart;

/* The whole of a module's file, that uses the module when the task lets it. */
void module_code_for(const Arena *a, Side side, Module m, TaskPart part, char *out, size_t size);

/* The program a rival runs before any module, also a fair example of what
 * a player has after writing once and never again. */
void run_base_code(int rival, char *out, size_t size);

/* What a rival would write for the modules a side has and for the task of
 * the round. The rival's own side is SIDE_RIVAL; the other one is for
 * measuring and testing a player who writes as much as it does. */
void run_rival_project(int rival, const Arena *a, Side side, TaskPart part, Worktree *wt);
/* The card it takes, 1 to RUN_CARDS; 0 while it has none to choose from. */
int run_rival_card(int rival, const Arena *a, Side side);
/* Builds it again if what it is made of changed since the last turn. */
void run_rival_adapt(BotProgram *p, int rival, const Arena *a, Side side, TaskPart part);

#endif
