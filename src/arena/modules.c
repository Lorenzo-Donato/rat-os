#include "arena/rules.h"

#include <stdio.h>
#include <string.h>

#include "core/i18n.h"

/* The modules of a run: what each one unlocks. A word the colony does not
 * have does not build (see bot_lock.c), and the rules refuse the same
 * things, so neither side gets around it. */

typedef struct {
    StrId name, about, gives_up;
    const char *file;
    Price kit;              /* bytes, wood, stone, scrap */
    int charge;
} ModuleFacts;

static const ModuleFacts facts[MOD_COUNT] = {
    [MOD_SPELLS] = {S_MD_SPELLS, S_MD_SPELLS_IS, S_MD_SPELLS_COSTS, "feiticos.c", {{0, 0, 0, 0}}, 12},
    [MOD_MONUMENT] = {S_MD_MONUMENT, S_MD_MONUMENT_IS, S_MD_MONUMENT_COSTS, "monumento.c", {{6, 2, 14, 4}}, 0},
    [MOD_WALLS] = {S_MD_WALLS, S_MD_WALLS_IS, S_MD_WALLS_COSTS, "torres.c", {{6, 0, 10, 0}}, 0},
    [MOD_BARRACKS] = {S_MD_BARRACKS, S_MD_BARRACKS_IS, S_MD_BARRACKS_COSTS, "quartel.c", {{10, 3, 2, 0}}, 0},
    [MOD_WORKSHOP] = {S_MD_WORKSHOP, S_MD_WORKSHOP_IS, S_MD_WORKSHOP_COSTS, "oficina.c", {{6, 6, 2, 4}}, 0},
    [MOD_INNS] = {S_MD_INNS, S_MD_INNS_IS, S_MD_INNS_COSTS, "estalagens.c", {{6, 6, 3, 0}}, 0},
    [MOD_LIBRARY] = {S_MD_LIBRARY, S_MD_LIBRARY_IS, S_MD_LIBRARY_COSTS, "biblioteca.c", {{12, 0, 3, 3}}, 0},
    [MOD_SCHOOL] = {S_MD_SCHOOL, S_MD_SCHOOL_IS, S_MD_SCHOOL_COSTS, "oficios.c", {{12, 0, 0, 0}}, 0},
    [MOD_TUNNELS] = {S_MD_TUNNELS, S_MD_TUNNELS_IS, S_MD_TUNNELS_COSTS, "tuneis.c", {{8, 0, 0, 3}}, 0},
    [MOD_ATLAS] = {S_MD_ATLAS, S_MD_ATLAS_IS, S_MD_ATLAS_COSTS, "atlas.c", {{4, 1, 0, 2}}, 0},
};

static const struct {
    Module of;
    const char *word;
} words[] = {
    {MOD_SPELLS, "cast"}, {MOD_SPELLS, "formed"}, {MOD_SPELLS, "spell"}, {MOD_SPELLS, "spell_price"}, {MOD_SPELLS, "charge"},
    {MOD_SPELLS, "FLOW"}, {MOD_SPELLS, "RUSH"}, {MOD_SPELLS, "SHIELD"}, {MOD_SPELLS, "SWEEP"}, {MOD_SPELLS, "FORK"},
    {MOD_MONUMENT, "MONUMENT"}, {MOD_MONUMENT, "monument_left"},
    {MOD_WALLS, "TOWER"}, {MOD_WALLS, "FENCE"},
    {MOD_BARRACKS, "BARRACKS"}, {MOD_BARRACKS, "SOLDIER"}, {MOD_BARRACKS, "SLINGER"}, {MOD_BARRACKS, "aim"},
    {MOD_WORKSHOP, "WORKSHOP"}, {MOD_WORKSHOP, "craft"}, {MOD_WORKSHOP, "crafting"}, {MOD_WORKSHOP, "items"},
    {MOD_WORKSHOP, "equip"}, {MOD_WORKSHOP, "my_item"}, {MOD_WORKSHOP, "BAG"}, {MOD_WORKSHOP, "BLADE"},
    {MOD_WORKSHOP, "ARMOR"}, {MOD_WORKSHOP, "BOOTS"}, {MOD_WORKSHOP, "LAMP"},
    {MOD_INNS, "INN"}, {MOD_INNS, "KITCHEN"}, {MOD_INNS, "CLINIC"},
    {MOD_LIBRARY, "LAB"}, {MOD_LIBRARY, "research"}, {MOD_LIBRARY, "knows"}, {MOD_LIBRARY, "BIG_CHEEKS"},
    {MOD_LIBRARY, "SHARP_TEETH"}, {MOD_LIBRARY, "FAST_CLOCK"}, {MOD_LIBRARY, "CARTOGRAPHY"}, {MOD_LIBRARY, "ARCHIVE"},
    {MOD_LIBRARY, "grab"}, {MOD_LIBRARY, "release"},
    {MOD_SCHOOL, "train"}, {MOD_SCHOOL, "train_price"}, {MOD_SCHOOL, "ENGINEER"}, {MOD_SCHOOL, "CARRIER"},
    {MOD_SCHOOL, "SCOUT"}, {MOD_SCHOOL, "MEDIC"},
    {MOD_TUNNELS, "dig"}, {MOD_TUNNELS, "MINER"}, {MOD_TUNNELS, "PIPE"}, {MOD_TUNNELS, "piped"},
    {MOD_ATLAS, "route"}, {MOD_ATLAS, "RADAR"},
};
#define WORD_COUNT ((int)(sizeof words / sizeof words[0]))

static const ModuleFacts *of(Module m)
{
    return &facts[m > MOD_NONE && m < MOD_COUNT ? m : MOD_ATLAS];
}

const char *module_name(Module m)
{
    return tr(m == MOD_NONE ? S_MD_BYTES : of(m)->name);
}

const char *module_about(Module m)
{
    return tr(of(m)->about);
}

const char *module_gives_up(Module m)
{
    return tr(of(m)->gives_up);
}

const char *module_file(Module m)
{
    return of(m)->file;
}

const Price *module_kit(Module m)
{
    return &of(m)->kit;
}

int module_charge(Module m)
{
    return of(m)->charge;
}

Module module_of_word(const char *word)
{
    for (int i = 0; i < WORD_COUNT; i++) {
        if (strcmp(words[i].word, word) == 0) {
            return words[i].of;
        }
    }
    return MOD_NONE;
}

int module_words(Module m, char *out, size_t size)
{
    int count = 0;
    size_t used = 0;
    out[0] = 0;
    for (int i = 0; i < WORD_COUNT; i++) {
        if (words[i].of != m) {
            continue;
        }
        int n = used < size ? snprintf(out + used, size - used, "%s%s", count > 0 ? "  " : "", words[i].word) : 0;
        used += n > 0 ? (size_t)n : 0;
        count++;
    }
    return count;
}

/* --- what the rules refuse ------------------------------------------------------- */

static Module of_kind(Kind k)
{
    switch (k) {
    case BUILD_MONUMENT: return MOD_MONUMENT;
    case BUILD_TOWER:
    case BUILD_FENCE: return MOD_WALLS;
    case BUILD_BARRACKS:
    case UNIT_SOLDIER:
    case UNIT_SLINGER: return MOD_BARRACKS;
    case BUILD_WORKSHOP: return MOD_WORKSHOP;
    case BUILD_INN:
    case BUILD_KITCHEN:
    case BUILD_CLINIC: return MOD_INNS;
    case BUILD_LAB:
    case BUILD_ARCHIVE: return MOD_LIBRARY;
    case UNIT_SCOUT:
    case UNIT_ENGINEER:
    case UNIT_CARRIER:
    case UNIT_MEDIC: return MOD_SCHOOL;
    case BUILD_PIPE:
    case UNIT_MINER: return MOD_TUNNELS;
    case BUILD_RADAR: return MOD_ATLAS;
    default: return MOD_NONE;
    }
}

bool run_locked(const Arena *a, Side side, const Intent *in)
{
    Module m = in->kind == ACT_DIG     ? MOD_TUNNELS
               : in->kind == ACT_EQUIP ? MOD_WORKSHOP
               : in->kind == ACT_TRAIN ? MOD_SCHOOL
               : in->kind == ACT_BUILD ? of_kind((Kind)in->what)
                                       : MOD_NONE;
    return side_is_colony(side) && !module_owned(a, side, m);
}

void run_screen(Arena *a, ColonyOrder orders[COLONIES], ArenaLog *log)
{
    for (int c = 0; a->run && c < COLONIES; c++) {
        const Side side = (Side)c;
        ColonyOrder *o = &orders[c];
        if (o->recruit != 0 && !module_owned(a, side, of_kind((Kind)o->recruit))) {
            works_refusal(a, side, o->recruit, REFUSE_LOCKED, o->line, log);
            o->recruit = 0;
        }
        if (o->research != 0 && !module_owned(a, side, MOD_LIBRARY)) {
            works_refusal(a, side, ORDER_TECH + o->research - 1, REFUSE_LOCKED, o->line, log);
            o->research = 0;
        }
        if (o->cast != 0 && !module_owned(a, side, MOD_SPELLS)) {
            works_refusal(a, side, ORDER_SPELL + o->cast, REFUSE_LOCKED, o->line, log);
            o->cast = 0;
        }
        if (o->craft != 0 && !module_owned(a, side, MOD_WORKSHOP)) {
            works_refusal(a, side, ORDER_ITEM + o->craft, REFUSE_LOCKED, o->line, log);
            o->craft = 0;
        }
    }
}
