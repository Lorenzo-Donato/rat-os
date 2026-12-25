#include "scenes/arena/play_hint.h"

#include "core/i18n.h"
#include "scenes/arena/ui.h"
#include "term/utf8.h"

static StrId hint_text(const ArenaSession *s)
{
    if (playback_runs(&s->play)) {
        return S_AR_KEYS_PAUSE;
    }
    const bool over = s->match.arena.outcome != OUTCOME_RUNNING && !s->replaying && !s->desk.tried;
    if (over) {
        return S_AR_KEYS_AGAIN;
    }
    /* a replay has no reasons to stop */
    return s->play.mode == MODE_SEMI && !s->replaying ? S_AR_KEYS_RUN_SEMI : S_AR_KEYS_RUN;
}

void play_hint_draw(const ArenaSession *s, Grid *g, int y)
{
    const char *text = tr(hint_text(s));
    /* bright while the match waits for the player, quiet while it goes on */
    const Style ink = arena_styles()[playback_runs(&s->play) ? ST_WARM : ST_SEL];
    grid_print(g, g->cols - 2 - (int)utf8_length(text), y, text, ink);
}
