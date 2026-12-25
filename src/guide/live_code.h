#ifndef RATOS_LIVE_CODE_H
#define RATOS_LIVE_CODE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arena/trace.h"
#include "core/i18n.h"
#include "core/mission.h"

/* The player's text as it is now, read beside what the game first wrote.
 * Nothing here changes it: what is said of a TODO is drawn over the
 * screen and never goes into the file. */

typedef enum { PROOF_NONE, PROOF_FAILED, PROOF_PASSED } Proof;

/* The answers already shown to work, each by a sum of its code. They stay
 * done in the next match, and until that very code changes. */
#define PROVED_MOST 16

typedef struct {
    uint32_t code[PROVED_MOST];
    int count;
} Proved;

typedef struct {
    const char *text;                /* NULL: not known */
    const char *starter[LANG_COUNT]; /* what it began as, or NULL */
    const char *function;            /* the one asked for */
    bool checked;                    /* the compiler has seen it */
    const VmDiag *mistake;           /* what it said, or NULL */
    const VmFacts *facts;            /* what it is made of, or NULL */
    Proof proof;                     /* how this very text did, when it ran */
    const RunTrace *trace;           /* the turns played with it, or NULL */
    int file;                        /* of the trace */
    const SignGoal *goals;           /* TODO_GOALS of them: what shows that each TODO works; or NULL */
    const Proved *proved;            /* or NULL */
    bool judged;                     /* only the proof says it is done, and not that it ran */
} LiveCode;

enum { TODO_GOALS = 2 }; /* no starter of the Arena asks for more */

typedef enum {
    TODO_OPEN,
    TODO_WRITTEN,    /* and not tried yet */
    TODO_SKIPPED,    /* turns were played, and none went through it */
    TODO_PARTLY,     /* it ran, but not every line of it */
    TODO_RAN,        /* and what it should bring has not shown yet */
    TODO_FAILED,
    TODO_DONE,
    TODO_STATES
} TodoState;

typedef struct {
    int line;        /* from 1, in the player's text */
    TodoState state;
    bool marked;     /* a TODO or a step of the starter; else where the function begins */
    bool step;       /* "1. ...": one of the steps, in order */
    int idle;        /* the first line written there that never ran, or 0 */
    int at;          /* its place among those of the starter, from 0 */
    uint32_t code;   /* a sum of what is written there */
    int now, goal;   /* how far it is, if it can be counted; goal 0: it cannot */
    Sign sign;       /* of what */
    char text[240];  /* what the comment says, without the slashes; or "" */
} Todo;

#define TODO_MOST 8

/* The places the game left to be written, in order. */
int live_todos(const LiveCode *c, Todo out[TODO_MOST]);

/* Keeps the ones that are done. True if any was not kept yet. */
bool live_prove(Proved *p, const Todo *todos, int count);

/* "ratos: 3 de 4", or "". */
void todo_count(const Todo *t, char *out, size_t size);

/* The first one still open, or NULL. */
const Todo *live_open(const Todo *todos, int count);

/* True if the code, comments and spaces aside, is still the first one. */
bool live_untouched(const LiveCode *c);

/* The line, trimmed; "" past the end. */
void live_line(const char *text, int line, char *out, size_t size);

/* True if the word is in the code as a whole name, outside comments. */
bool live_uses(const char *text, const char *word);

/* What goes beside a TODO on the screen: "‹ falta fazer", or a shorter
 * "‹ falta" for a narrow editor. */
const char *todo_state_name(TodoState state, bool brief);

#endif
