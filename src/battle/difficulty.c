#include "battle/difficulty.h"

#include "core/i18n.h"
#include "core/saves.h"

_Static_assert(LEVEL_COUNT == SAVE_LEVELS && LEVEL_INTERMEDIATE == SAVE_LEVEL, "save.ini keeps the level by number");

static const LevelRules rules[LEVEL_COUNT] = {
    [LEVEL_BEGINNER] = {.slips = {.wrong = 25, .broken = 50, .turns = 5, .reaction = 10, .lost = 60, .writing = 20}, .bytes = 8, .retakes = 3, .code = CODE_GAPS, .rehearsals = 3, .forecast = true, .gives_way = true, .advice = true,
                        .structure = true, .hints = true, .most_help = HELP_HINT, .sooner = 1},
    [LEVEL_INTERMEDIATE] = {.slips = {.wrong = 5, .broken = 15, .turns = 3, .reaction = 6, .lost = 25, .writing = 12}, .retakes = 1, .code = CODE_SHOWN, .rehearsals = 2, .gives_way = true, .advice = true, .structure = true,
                            .hints = true, .most_help = HELP_HINT},
    [LEVEL_ADVANCED] = {.slips = {.wrong = 2, .broken = 8, .turns = 2, .reaction = 3, .lost = 10, .writing = 7}, .code = CODE_WORDS, .rehearsals = 1, .gives_way = true, .advice = true, .most_help = HELP_QUESTION},
    [LEVEL_PURIST] = {.slips = {.writing = 4}, .code = CODE_BARE, .most_help = HELP_NONE},
};

static Level sound(Level l)
{
    return l >= LEVEL_BEGINNER && l < LEVEL_COUNT ? l : LEVEL_INTERMEDIATE;
}

const LevelRules *level_rules(Level l)
{
    return &rules[sound(l)];
}

const char *level_name(Level l)
{
    static const StrId names[LEVEL_COUNT] = {S_LV_BEGINNER, S_LV_INTERMEDIATE, S_LV_ADVANCED, S_LV_PURIST};
    return tr(names[sound(l)]);
}

const char *level_about(Level l)
{
    static const StrId about[LEVEL_COUNT] = {S_LV_BEGINNER_IS, S_LV_INTERMEDIATE_IS, S_LV_ADVANCED_IS, S_LV_PURIST_IS};
    return tr(about[sound(l)]);
}

Level level_now(void)
{
    return sound((Level)saves_info()->level);
}

void level_set(Level l)
{
    saves_info()->level = (int)sound(l);
}

HelpLevel level_help(Level l, HelpLevel help)
{
    const LevelRules *r = level_rules(l);
    int much = help == HELP_NONE ? HELP_NONE : (int)help + r->sooner;
    return much > (int)r->most_help ? r->most_help : (HelpLevel)much;
}

HintLevel hint_next(HintLevel current, Level level)
{
    if (current < HINT_OFF || current >= HINT_PARTIAL) return HINT_OFF;
    if (level == LEVEL_PURIST) return current < HINT_STRUCTURE ? HINT_STRUCTURE : HINT_OFF;
    if (!level_rules(level)->hints && current >= HINT_CONCEPT)
        return current < HINT_STRUCTURE ? HINT_STRUCTURE : HINT_OFF;
    return (HintLevel)(current + 1);
}

HintLevel hint_before(HintLevel current, Level level)
{
    HintLevel at = HINT_OFF;
    for (HintLevel next = hint_next(at, level); next != HINT_OFF && next < current; next = hint_next(at, level)) {
        at = next;
    }
    return at;
}

void level_setup(Level l, BattleSetup *setup)
{
    const LevelRules *r = level_rules(l);
    setup->start[SIDE_COLONY].bytes += r->bytes;
    setup->start[SIDE_COLONY].forecast = r->forecast;
}
