#ifndef RATOS_MATCH_OLD_H
#define RATOS_MATCH_OLD_H

#include "arena/match_save.h"

/* Matches of versions 1 to 4 were the structs of the game as they lay in
 * memory, in hexadecimal. Every build that wrote them was for 64 bits with
 * the low byte first, so that layout is spelled out here and read field by
 * field: any machine takes them up, and the structs of today may change.
 * match_load calls it; the next save is of the current version. */
bool match_load_old(Match *m, const char *text, MatchTurnFn each, void *ctx);

#endif
