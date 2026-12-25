#include "arena/waste.h"
#include "core/i18n.h"

/* What to ask oneself about a lost turn, and what to do about it in
 * words: the line is the player's. */
typedef struct {
    StrId question, advice;
    const char *words;
} Lesson;

static const Lesson cell = {S_WQ_CELL, S_WA_CELL, "look  toward"};
static const Lesson target = {S_WQ_TARGET, S_WA_TARGET, "look  unit_at  building_at"};
static const Lesson load = {S_WQ_LOAD, S_WA_LOAD, "my_cargo  cargo_max  my_load"};
static const Lesson tired = {S_WQ_TIRED, S_WA_TIRED, "breath  breath_max  stay"};
static const Lesson means = {S_WQ_MEANS, S_WA_MEANS, "affordable  cost  stock  count"};
static const Lesson trade = {S_WQ_TRADE, S_WA_TRADE, "my_kind"};
static const Lesson stunned = {S_WQ_STUNNED, S_WA_STUNNED, "heat  steps_left"};
static const Lesson pattern = {S_WQ_PATTERN, S_WA_PATTERN, "formed"};
static const Lesson charge = {S_WQ_CHARGE, S_WA_CHARGE, "charge  spell_price"};
static const Lesson spell = {S_WQ_SPELL, S_WA_SPELL, "spell"};
static const Lesson resting = {S_WQ_RESTING, S_WA_RESTING, "stay  breath  unit_at"};
static const Lesson working = {S_WQ_WORKING, S_WA_WORKING, "share  shared  my_id"};
static const Lesson queue = {S_WQ_QUEUE, S_WA_QUEUE, "share  shared  my_id"};
static const Lesson race = {S_WQ_RACE, S_WA_RACE, "share  shared  steps_left"};
static const Lesson foe = {S_WQ_FOE, S_WA_FOE, "unit_at  enemy_x  enemy_y"};
static const Lesson back = {S_WQ_BACK, S_WA_BACK, "remember  recall"};
static const Lesson empty = {S_WQ_EMPTY, S_WA_EMPTY, "left_at  crumbs  share"};
static const Lesson idle = {S_WQ_IDLE, S_WA_IDLE, "stay"};
static const Lesson fault = {S_WQ_FAULT, S_WA_FAULT, "printf  steps_left"};

typedef struct {
    StrId name;
    const Lesson *lesson;
} CauseText;

static CauseText text_of(int cause)
{
    switch (cause) {
    case REFUSE_BAD_DIR: return (CauseText){S_WC_BAD_DIR, &cell};
    case REFUSE_WALL: return (CauseText){S_WC_WALL, &cell};
    case REFUSE_EDGE: return (CauseText){S_WC_EDGE, &cell};
    case REFUSE_INTO_THING: return (CauseText){S_WC_INTO_THING, &cell};
    case REFUSE_NOT_DEPOSIT: return (CauseText){S_WC_NOT_DEPOSIT, &target};
    case REFUSE_NOT_NEST: return (CauseText){S_WC_NOT_NEST, &target};
    case REFUSE_NO_TARGET: return (CauseText){S_WC_NO_TARGET, &target};
    case REFUSE_FRIENDLY: return (CauseText){S_WC_FRIENDLY, &target};
    case REFUSE_OCCUPIED: return (CauseText){S_WC_OCCUPIED, &target};
    case REFUSE_NOTHING_BROKEN: return (CauseText){S_WC_NOTHING_BROKEN, &target};
    case REFUSE_NO_WALL: return (CauseText){S_WC_NO_WALL, &target};
    case REFUSE_NOT_YOURS: return (CauseText){S_WC_NOT_YOURS, &target};
    case REFUSE_NO_MARK: return (CauseText){S_WC_NO_MARK, &target};
    case REFUSE_NOBODY_THERE: return (CauseText){S_WC_NOBODY_THERE, &target};
    case REFUSE_BARE: return (CauseText){S_WC_BARE, &means};
    case REFUSE_NO_TRAP: return (CauseText){S_WC_NO_TRAP, &target};
    case REFUSE_INTERRUPTED: return (CauseText){S_WC_INTERRUPTED, &target};
    case REFUSE_WOOD: return (CauseText){S_WC_WOOD, &means};
    case REFUSE_STONE: return (CauseText){S_WC_STONE, &means};
    case REFUSE_NEEDS_FULL: return (CauseText){S_WC_NEEDS_FULL, &target};
    case REFUSE_REINFORCED: return (CauseText){S_WC_REINFORCED, &target};
    case REFUSE_TRAPS_MAX: return (CauseText){S_WC_TRAPS_MAX, &means};
    case REFUSE_CARGO_FULL: return (CauseText){S_WC_CARGO_FULL, &load};
    case REFUSE_CARGO_EMPTY: return (CauseText){S_WC_CARGO_EMPTY, &load};
    case REFUSE_MIXED: return (CauseText){S_WC_MIXED, &load};
    case REFUSE_TIRED: return (CauseText){S_WC_TIRED, &tired};
    case REFUSE_POOR: return (CauseText){S_WC_POOR, &means};
    case REFUSE_CROWDED: return (CauseText){S_WC_CROWDED, &means};
    case REFUSE_NO_WORKS: return (CauseText){S_WC_NO_WORKS, &means};
    case REFUSE_MAX_LEVEL: return (CauseText){S_WC_MAX_LEVEL, &means};
    case REFUSE_NO_ROOM: return (CauseText){S_WC_NO_ROOM, &cell};
    case REFUSE_KNOWN: return (CauseText){S_WC_KNOWN, &means};
    case REFUSE_BAD_KIND: return (CauseText){S_WC_BAD_KIND, &means};
    case REFUSE_NO_PATTERN: return (CauseText){S_WC_NO_PATTERN, &pattern};
    case REFUSE_NO_CHARGE: return (CauseText){S_WC_NO_CHARGE, &charge};
    case REFUSE_BUSY: return (CauseText){S_WC_BUSY, &means};
    case REFUSE_LATE: return (CauseText){S_WC_LATE, &means};
    case REFUSE_ONLY_ONE: return (CauseText){S_WC_ONLY_ONE, &means};
    case REFUSE_LOCKED: return (CauseText){S_WC_LOCKED, &means};
    case REFUSE_NEEDS_BARRACKS: return (CauseText){S_WC_NEEDS_BARRACKS, &means};
    case REFUSE_NEEDS_LAB: return (CauseText){S_WC_NEEDS_LAB, &means};
    case REFUSE_NEEDS_WORKSHOP: return (CauseText){S_WC_NEEDS_WORKSHOP, &means};
    case REFUSE_NO_SCHOOL: return (CauseText){S_WC_NO_SCHOOL, &means};
    case REFUSE_NO_ITEM: return (CauseText){S_WC_NO_ITEM, &means};
    case REFUSE_CLASS: return (CauseText){S_WC_CLASS, &trade};
    case REFUSE_STUNNED: return (CauseText){S_WC_STUNNED, &stunned};
    case REFUSE_SPELL: return (CauseText){S_WC_SPELL, &spell};
    case LOST_RESTING: return (CauseText){S_WC_RESTING, &resting};
    case LOST_WORKING: return (CauseText){S_WC_WORKING, &working};
    case LOST_QUEUE: return (CauseText){S_WC_QUEUE, &queue};
    case LOST_FOE: return (CauseText){S_WC_FOE, &foe};
    case LOST_RACE: return (CauseText){S_WC_RACE, &race};
    case LOST_SWAP: return (CauseText){S_WC_SWAP, &race};
    case SPARE_BACK: return (CauseText){S_WC_BACK, &back};
    case SPARE_EMPTY: return (CauseText){S_WC_EMPTY, &empty};
    case SPARE_IDLE: return (CauseText){S_WC_IDLE, &idle};
    case SPARE_STEPS: return (CauseText){S_WC_STEPS, &fault};
    case SPARE_FAULT: return (CauseText){S_WC_FAULT, &fault};
    default: return (CauseText){S_WC_OTHER, &means}; /* what an order may lack */
    }
}

const char *waste_name(int cause)
{
    return tr(text_of(cause).name);
}

const char *waste_question(int cause)
{
    return tr(text_of(cause).lesson->question);
}

const char *waste_advice(int cause)
{
    return tr(text_of(cause).lesson->advice);
}

const char *waste_words(int cause)
{
    return text_of(cause).lesson->words;
}
