#ifndef RATOS_MATCH_SAVE_H
#define RATOS_MATCH_SAVE_H

#include "arena/match.h"

/* A match left in the middle, as text. What is kept is what decided each
 * turn: taking it up plays them all again. If the rules changed since,
 * the end does not match and the text is refused; a run is never taken
 * up as something it was not. */

/* Bytes needed without the NUL, like snprintf. */
/* Read a complete, unwrapped transcript. No code is compiled or run.
 * The destination is scratch space until this returns true. */
bool match_import(Match *m, const char *text);
size_t match_export(const Match *m, char *out, size_t size);
size_t match_save(const Match *m, char *out, size_t size);

/* Fills m. each, if not NULL, is called after every turn that is played
 * again. False, with m unusable, if the text is of another version. */
typedef void (*MatchTurnFn)(void *ctx, const Match *m);
bool match_load(Match *m, const char *text, MatchTurnFn each, void *ctx);

#endif
