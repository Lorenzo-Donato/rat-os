#ifndef RATOS_STARTERS_H
#define RATOS_STARTERS_H

#include <stdbool.h>

/* True if the text is the first code of a mission or field as an earlier
 * version of the game wrote it, never touched by the player. The game may
 * then give the current one instead; anything edited is left alone. */
bool starter_outdated(const char *text);

#endif
