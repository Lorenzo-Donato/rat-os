#ifndef RATOS_BOT_API_H
#define RATOS_BOT_API_H

#include "arena/bot.h"

/* The functions the game offers to a colony's program: what a rat can
 * see, remember and ask for. Only bot.c and bot_tests.c, which run the
 * programs, need this. */

/* What a function of the API needs to answer for one rat. */
typedef struct {
    Arena *arena;
    int index;
    Side side;
    Intent *intent;
    ColonyOrder *order;
    int *ordered_in;     /* the file of order->line */
    BotReport *report;
    bool may_act;
    /* One lookup per tile type requested in succession. The world is
     * immutable while a single rat or colony plans its actions. */
    struct {
        bool valid;
        int what, x, y;
    } nearest;
    const BotProgram *program;
} BotCtx;

/* The host lives as long as the program: bot_current is the rat being run. */
extern BotCtx bot_current;
enum { BOT_HOST_CAPACITY = 160 };
extern const VmHost bot_host;

/* The same without the words of some modules (MODULE_BITs). */
const VmHost *bot_host_without(unsigned locked);
Module bot_locked_word(const char *line, unsigned locked, char *word, size_t size);

/* Writes the plain variables alive now, innermost first: "n=7  d=1". */
void bot_note_variables(const VmSnapshot *m, char *out, size_t size);

#endif
