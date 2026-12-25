#ifndef RATOS_TRACE_H
#define RATOS_TRACE_H

#include "arena/match.h"
#include "arena/signs.h"

/* Which lines of the player's program have run since it was last built:
 * the proof that what was written was tried, and which part of it never
 * had its turn. Not saved: a match taken up again starts to count anew. */
typedef struct {
    uint64_t revision;  /* of the program it is about */
    int turns;          /* played with it */
    uint8_t ran[VM_COVER_FILES][VM_COVER_LINES / 8];
    Signs signs;        /* and what its rats have shown */
} RunTrace;

/* After each turn: adds the lines of the rats and of the colony. Another
 * program than the last one starts it over. */
void trace_note(RunTrace *t, const Match *m, const BotProgram *bot);

/* file as bot_source gives it, line from 1. */
bool trace_ran(const RunTrace *t, int file, int line);

#endif
