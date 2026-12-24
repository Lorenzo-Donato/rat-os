#ifndef RATOS_RUN_H
#define RATOS_RUN_H

#include "arena/arena.h"

/* The run: see run_types.h. modules.c holds the modules and their words,
 * tasks.c the tasks, run.c the rounds that join them. */

/* --- modules --- */

const char *module_name(Module m);      /* "Oficina" */
const char *module_about(Module m);     /* what it lets a colony do */
const char *module_gives_up(Module m);  /* and at what price */
const char *module_file(Module m);      /* "oficina.c" */
const Price *module_kit(Module m);      /* what comes with it */
int module_charge(Module m);            /* and of charge, for spells */
int module_words(Module m, char *out, size_t size); /* "craft  equip"; how many there are */

/* The module a word of the game belongs to; MOD_NONE if everyone has it. */
Module module_of_word(const char *word);
/* The module a building or a trade belongs to. */
Module module_of_kind(Kind k);
static inline bool module_owned(const Arena *a, Side side, Module m)
{
    return !a->run || m == MOD_NONE || (a->colony[side].run.modules & MODULE_BIT(m)) != 0;
}
/* True while a side has cards to choose from. Nothing is played then. */
bool run_offered(const Arena *a, Side side);
/* Takes a card, 1 to RUN_CARDS, or CARD_BYTES. False if it is not there. */
bool run_pick(Arena *a, Side side, int card);
#define BYTES_INSTEAD 10

/* --- tasks --- */

const char *task_name(TaskKind k);
/* The rule, for the person to read: no program is told. */
void task_rule(const Arena *a, char *out, size_t size);
/* The functions that help with it. */
const char *task_words(TaskKind k);
/* What goes wrong when the rule is not followed. */
const char *task_risk(TaskKind k);
void task_mark(const Arena *a, Side side, int i, int *x, int *y);
int task_mark_at(const Arena *a, Side side, int x, int y);  /* -1 if none */
bool task_wants(const Task *t, int value);                   /* this mark counts */
int task_rank(const Task *t, int value);                     /* what comes first has the lowest */
bool task_lit(const Arena *a, Side side, int i);             /* mark i is done */
/* The module a colony took last, that TASK_MODULE asks for; MOD_NONE if it
 * only took bytes: then any work will do. */
Module task_module(const Arena *a, Side side);
/* Marks done, and how many there are to do; in a supply, what was brought. */
int task_progress(const Arena *a, Side side, int *of);
bool task_rains(const Arena *a, Side side, int x, int y, int turn);

#define SEAL_WORTH 10      /* points, in the end */

/* Why a press was wrong. */
typedef enum { SLIP_WANT, SLIP_FIRST, SLIP_TURN, SLIP_ALONE, SLIP_GOODS, SLIP_SUM, SLIP_MODULE, SLIP_COUNT } TaskSlip;

#endif
