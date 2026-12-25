#include "scenes/arena/round_view.h"

#include <stdio.h>
#include <string.h>

#include "arena/round_words.h"
#include "battle/difficulty.h"
#include "core/i18n.h"
#include "guide/ladder.h"
#include "scenes/arena/side_panels.h"
#include "scenes/arena/ui.h"

bool round_is_new(const ArenaSession *s)
{
    const Arena *a = &s->match.arena;
    return session_battle(s) && !session_solo(s) && !s->replaying && !playback_runs(&s->play) && a->outcome == OUTCOME_RUNNING && a->round_every > 0 &&
           a->turn % a->round_every == 0;
}

/* What the round changes: a purist finds out alone. */
static const char *advice_of(const Arena *a)
{
    return level_rules(level_now())->advice ? round_advice(a->now) : tr(S_RD_NO_ADVICE);
}

void round_line(const ArenaSession *s, char *out, size_t size)
{
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    const Colony *foe = &a->colony[SIDE_RIVAL];
    int n = a->round_every > 0 ? snprintf(out, size, tr(S_RD_LINE), a->round + 1, round_name(a->now), arena_round_left(a), c->charge)
                               : snprintf(out, size, tr(S_RD_LINE_STILL), c->charge);
    if (c->spell != SPELL_NONE && n > 0 && n < (int)size) {
        n += snprintf(out + n, size - (size_t)n, " · %s %d", spell_name(c->spell), c->spell_left);
    }
    if (foe->spell != SPELL_NONE && n > 0 && n < (int)size) {
        snprintf(out + n, size - (size_t)n, " · rival: %s %d", spell_name(foe->spell), foe->spell_left);
    }
}

void round_tell(ArenaSession *s)
{
    RoundHit hit;
    const Arena *a = &s->match.arena;
    if (!level_rules(level_now())->advice || !round_hit(&s->project->wt, a, &hit)) {
        session_say(s, tr(S_RD_TOLD), a->round + 1, round_name(a->now));
    } else {
        session_say(s, tr(S_RD_TOLD_HIT), a->round + 1, round_name(a->now), hit.word, hit.path, hit.line);
    }
}

/* What one rat thought in the last turn, on average. */
static int steps_per_rat(const Match *m)
{
    int steps = 0;
    int rats = 0;
    for (int i = 0; i < m->arena.unit_count; i++) {
        if (m->arena.units[i].side == SIDE_COLONY && m->reports[i].ran) {
            steps += m->reports[i].steps;
            rats++;
        }
    }
    return rats > 0 ? (steps + m->minds[SIDE_COLONY].steps + m->minds[SIDE_COLONY].craft_steps) / rats : 0;
}

/* An idea of code for the round, and what thinking costs. */
int round_idea_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int rows)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const int steps = steps_per_rat(&s->match);
    int used = 0;
    if (!session_battle(s) || a->round_every == 0 || a->outcome != OUTCOME_RUNNING) {
        return 0;
    }
    if (level_rules(level_now())->structure) {
        char idea[LADDER_TEXT], line[LADDER_TEXT + 20];
        ladder_text((Subject){SUBJECT_ROUND, (int)a->now}, HINT_STRATEGY, idea, sizeof idea);
        snprintf(line, sizeof line, tr(S_MN_IDEA), idea);
        used += grid_print_wrapped(g, x, y, w, rows, line, st[ST_TEXT]);
    }
    if (steps > 0 && used < rows) {
        char line[200];
        snprintf(line, sizeof line, tr(S_RD_THOUGHT), steps, BOT_THRIFTY, BOT_VERY_THRIFTY);
        used += grid_print_wrapped(g, x, y + used, w, rows - used, line, st[steps < BOT_THRIFTY ? ST_WARM : ST_DIM]);
    }
    return used;
}

/* What each spell costs now; bright when there is charge for it. */
static void draw_spells(const Arena *a, Grid *g, int x, int y, int w)
{
    const Style *st = arena_styles();
    char line[60];
    int at = x;
    snprintf(line, sizeof line, tr(S_RD_CHARGE), a->colony[SIDE_COLONY].charge);
    at += grid_print_n(g, at, y, line, w, st[ST_DIM]);
    for (int k = SPELL_NONE + 1; k < SPELL_COUNT; k++) {
        int price = spell_price(a, SIDE_COLONY, (Spell)k);
        int n = snprintf(line, sizeof line, "  %s %d", spell_name((Spell)k), price);
        if (n > 0 && at + n <= x + w) {
            at += grid_print(g, at, y, line, st[price <= a->colony[SIDE_COLONY].charge ? ST_WARM : ST_DIM]);
        }
    }
}

/* What to do besides, when it is not the round itself. */
static void draw_step(const Arena *a, Grid *g, int x, int y, int w, int rows)
{
    char text[900];
    battle_advice(text, sizeof text);
    if (rows > 1 && strstr(text, round_name(a->now)) == NULL) {
        grid_print_wrapped(g, x, y, w, rows, text, arena_styles()[ST_TEXT]);
    }
}

void round_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const int bottom = y + h - 1;
    char line[200];
    snprintf(line, sizeof line, tr(S_RD_TITLE), a->round + 1, round_name(a->now), a->round_every);
    grid_pane(g, x, y, w, h, line, BOX_SINGLE, st[ST_WARM]);
    int row = y + 1;
    row += grid_print_wrapped(g, x + 2, row, w - 4, 2, advice_of(a), st[ST_WARM]);
    RoundHit hit;
    if (level_rules(level_now())->advice && round_hit(&s->project->wt, a, &hit)) {
        snprintf(line, sizeof line, tr(hit.more > 0 ? S_RD_HITS : S_RD_HIT), hit.word, hit.path, hit.line, hit.more);
        grid_print_n(g, x + 2, row++, line, w - 4, st[ST_FAULT]);
    }
    int next = arena_forecast(a, SIDE_COLONY);
    if (next >= 0) {
        snprintf(line, sizeof line, tr(S_RD_NEXT), round_name((RoundKind)next));
        grid_print_n(g, x + 2, row++, line, w - 4, st[ST_DIM]);
    }
    const int keys = grid_print_wrapped(NULL, 0, 0, w - 4, 2, tr(S_RD_WHAT_NOW), st[ST_DIM]);
    row += round_idea_draw(s, g, x + 2, row, w - 4, bottom - 1 - keys - row);
    draw_step(a, g, x + 2, row, w - 4, bottom - 1 - keys - row);
    draw_spells(a, g, x + 2, bottom - 1 - keys, w - 4);
    grid_print_wrapped(g, x + 2, bottom - keys, w - 4, keys, tr(S_RD_WHAT_NOW), st[ST_DIM]);
}

void round_small_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    const int bottom = y + h - 1;
    char line[200];
    snprintf(line, sizeof line, tr(S_RD_SMALL_TITLE), a->round + 1);
    grid_pane(g, x, y, w, h, line, BOX_SINGLE, st[round_is_new(s) ? ST_WARM : ST_FRAME]);
    int row = y + 1;
    grid_print_n(g, x + 2, row++, round_name(a->now), w - 4, st[ST_WARM]);
    snprintf(line, sizeof line, tr(S_RD_SMALL_LEFT), arena_round_left(a), c->charge);
    grid_print_n(g, x + 2, row++, line, w - 4, st[ST_TEXT]);
    int next = arena_forecast(a, SIDE_COLONY);
    if (next >= 0) {
        snprintf(line, sizeof line, tr(S_RD_NEXT), round_name((RoundKind)next));
        grid_print_n(g, x + 2, row++, line, w - 4, st[ST_DIM]);
    }
    const Colony *foe = &a->colony[SIDE_RIVAL];
    if (c->spell != SPELL_NONE) {
        snprintf(line, sizeof line, "%s %d", spell_name(c->spell), c->spell_left);
        grid_print_n(g, x + 2, row++, line, w - 4, st[ST_WARM]);
    }
    if (foe->spell != SPELL_NONE) {
        snprintf(line, sizeof line, "rival: %s %d", spell_name(foe->spell), foe->spell_left);
        grid_print_n(g, x + 2, row++, line, w - 4, st[ST_FAULT]);
    }
    grid_print_wrapped(g, x + 2, row, w - 4, bottom - row, advice_of(a), st[ST_WARM]);
}
