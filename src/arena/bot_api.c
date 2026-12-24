#include "arena/bot_api.h"

#include <string.h>

#include "arena/bot_api_parts.h"
#include "arena/run.h"

static const VmHostFunc api[] = {
    {"my_id", 0, false, api_my_id},
    {"my_x", 0, false, api_my_x},
    {"my_y", 0, false, api_my_y},
    {"my_hp", 0, false, api_my_hp},
    {"my_cargo", 0, false, api_my_cargo},
    {"cargo_max", 0, false, api_cargo_max},
    {"turn", 0, false, api_turn},
    {"map_width", 0, false, api_map_width},
    {"map_height", 0, false, api_map_height},
    {"nest_x", 0, false, api_nest_x},
    {"nest_y", 0, false, api_nest_y},
    {"stored", 0, false, api_stored},
    {"goal", 0, false, api_goal},
    {"look", 2, false, api_look},
    {"crumbs", 2, false, api_crumbs},
    {"unit_at", 2, false, api_unit_at},
    {"move", 1, true, api_move},
    {"gather", 1, true, api_gather},
    {"drop", 1, true, api_drop},
    {"attack", 1, true, api_attack},
    {"recall", 1, false, api_recall},
    {"remember", 2, true, api_remember},
    {"my_kind", 0, false, api_my_kind},
    {"nearest_x", 1, false, api_nearest_x},
    {"nearest_y", 1, false, api_nearest_y},
    {"enemy_x", 0, false, api_enemy_x},
    {"enemy_y", 0, false, api_enemy_y},
    {"building_at", 2, false, api_building_at},
    {"work_left", 2, false, api_work_left},
    {"count", 1, false, api_count},
    {"price", 1, false, api_price},
    {"population", 0, false, api_population},
    {"population_max", 0, false, api_population_max},
    {"nest_hp", 0, false, api_nest_hp},
    {"debt", 0, false, api_debt},
    {"knows", 1, false, api_knows},
    {"route", 2, false, api_route},
    {"shared", 1, false, api_shared},
    {"share", 2, true, api_share},
    {"build", 2, true, api_build},
    {"repair", 1, true, api_repair},
    {"recruit", 1, true, api_recruit},
    {"research", 1, true, api_research},
    {"dig", 1, true, api_dig},
    {"piped", 2, false, api_piped},
    {"event", 0, false, api_event},
    {"next_event", 0, false, api_next_event},
    {"round_left", 0, false, api_round_left},
    {"charge", 0, false, api_charge},
    {"spell", 0, false, api_spell},
    {"rival_spell", 0, false, api_rival_spell},
    {"spell_price", 1, false, api_spell_price},
    {"formed", 1, false, api_formed},
    {"cast", 1, true, api_cast},
    {"train", 2, true, api_train},
    {"train_price", 1, false, api_train_price},
    {"steps_left", 0, false, api_steps_left},
    {"heat", 0, false, api_heat},
    /* from here on a project's own function of the same name wins */
    {"stock", 1, false, api_stock},
    {"cost", 2, false, api_cost},
    {"affordable", 1, false, api_affordable},
    {"left_at", 2, false, api_left_at},
    {"my_load", 0, false, api_my_load},
    {"breath", 0, false, api_breath},
    {"breath_max", 0, false, api_breath_max},
    {"my_item", 0, false, api_my_item},
    {"aim", 0, false, api_aim},
    {"salvage", 1, true, api_salvage},
    {"equip", 2, true, api_equip},
    {"craft", 1, true, api_craft},
    {"crafting", 0, false, api_crafting},
    {"items", 1, false, api_items},
    {"adopt", 1, true, api_adopt},
    {"vocation", 0, false, api_vocation},
    {"grab", 1, false, api_grab},
    {"release", 1, true, api_release},
    {"monument_left", 0, false, api_monument_left},
    {"rival_monument", 0, false, api_rival_monument},
    {"monument_x", 0, false, api_monument_x},
    {"monument_y", 0, false, api_monument_y},
    {"marks", 0, false, api_marks},
    {"mark_x", 1, false, api_mark_x},
    {"mark_y", 1, false, api_mark_y},
    {"mark_value", 1, false, api_mark_value},
    {"mark_done", 1, false, api_mark_done},
    {"mark_taken", 1, false, api_mark_taken},
    {"task_open", 0, false, api_task_open},
    {"press", 0, true, api_press},
    {"stay", 0, true, api_stay},
    {"toward", 2, false, api_toward},
    {"finds", 0, false, api_finds},
    {"find_x", 1, false, api_find_x},
    {"find_y", 1, false, api_find_y},
    {"find_item", 1, false, api_find_item},
    {"find_grade", 1, false, api_find_grade},
    {"my_grade", 0, false, api_my_grade},
    {"grade", 1, false, api_grade},
    {"gives", 2, false, api_gives},
    {"memory_slots", 0, false, api_memory_slots},
    {"hand", 1, true, api_hand},
    {"traps", 0, false, api_traps},
    {"trap_x", 1, false, api_trap_x},
    {"trap_y", 1, false, api_trap_y},
    {"trap_kind", 1, false, api_trap_kind},
    {"trap_at", 2, false, api_trap_at},
    {"trap_cost", 1, false, api_trap_cost},
    {"jammed", 0, false, api_jammed},
    {"disarm", 1, true, api_disarm},
    {"set_trap", 2, true, api_set_trap},
    {"species_at", 2, false, api_species_at},
    {"hive_at", 2, false, api_hive_at},
    {"ally_kind", 2, false, api_ally_kind},
    {"ally_item", 2, false, api_ally_item},
    {"components", 1, false, api_components},
    {"hybrid", 1, true, api_hybrid},
    {"recycle", 1, true, api_recycle},
    {"studied", 1, false, api_studied},
    {"research_price", 1, false, api_research_price},
    {"trap_wait", 0, false, api_trap_wait},
    {"controlled", 0, false, api_controlled},
    {"prosperity", 0, false, api_prosperity},
    {"occupation", 0, false, api_occupation},
    {"opening", 0, false, api_opening},
    {"genes_at", 2, false, api_genes_at},
    {"integrity", 2, false, api_integrity},
    {"reinforce", 1, true, api_reinforce},
};

#define API_LATER 68 /* how many those are */

static const VmConst consts[] = {
    {"SPIDER", BUG_SPIDER},
    {"TERMITE", BUG_TERMITE},
    {"BEETLE", BUG_BEETLE},
    {"ANT", BUG_ANT},
    {"MOTH", BUG_MOTH},
    {"CORRUPTOR", BUG_CORRUPTOR},
    {"NORTH", DIR_NORTH}, {"EAST", DIR_EAST}, {"SOUTH", DIR_SOUTH}, {"WEST", DIR_WEST},
    {"UNKNOWN", TILE_UNKNOWN}, {"FLOOR", TILE_FLOOR}, {"WALL", TILE_WALL},
    {"CRUMBS", TILE_CRUMBS}, {"NEST", TILE_NEST},
    {"NOBODY", WHO_NOBODY}, {"ALLY", WHO_ALLY}, {"ENEMY", WHO_ENEMY},
    {"MEMORY_SLOTS", ARENA_MEMORY},
    {"BUILDING", TILE_BUILDING}, {"CORRUPT", TILE_CORRUPT}, {"RIVAL_NEST", TILE_RIVAL_NEST},
    {"STORE", BUILD_STORE}, {"FARM", BUILD_FARM}, {"TOWER", BUILD_TOWER}, {"BARRACKS", BUILD_BARRACKS},
    {"LAB", BUILD_LAB}, {"RADAR", BUILD_RADAR}, {"FENCE", BUILD_FENCE},
    {"WORKER", UNIT_WORKER}, {"SCOUT", UNIT_SCOUT}, {"SOLDIER", UNIT_SOLDIER}, {"ENGINEER", UNIT_ENGINEER},
    {"CARRIER", UNIT_CARRIER}, {"MEDIC", UNIT_MEDIC},
    {"CARTOGRAPHY", TECH_MAP}, {"BIG_CHEEKS", TECH_CHEEKS}, {"SHARP_TEETH", TECH_TEETH}, {"FAST_CLOCK", TECH_CLOCK},
    {"INN", BUILD_INN}, {"PIPE", BUILD_PIPE},
    {"CALM", ROUND_CALM}, {"CAVE_IN", ROUND_CAVE_IN}, {"OPENING", ROUND_OPENING}, {"FEAST", ROUND_FEAST},
    {"DROUGHT", ROUND_DROUGHT}, {"BLACKOUT", ROUND_BLACKOUT}, {"JAMMING", ROUND_JAMMING}, {"COLD", ROUND_COLD},
    {"SWARM", ROUND_SWARM}, {"SALE", ROUND_SALE},
    {"FLOW", SPELL_FLOW}, {"RUSH", SPELL_RUSH}, {"SHIELD", SPELL_SHIELD}, {"SWEEP", SPELL_SWEEP}, {"FORK", SPELL_FORK},
    {"GROVE", TILE_GROVE}, {"HEAP", TILE_HEAP},
    {"BYTES", MAT_BYTES}, {"WOOD", MAT_WOOD}, {"STONE", MAT_STONE}, {"SCRAP", MAT_SCRAP},
    {"CLINIC", BUILD_CLINIC}, {"KITCHEN", BUILD_KITCHEN}, {"WORKSHOP", BUILD_WORKSHOP}, {"ARCHIVE", BUILD_ARCHIVE},
    {"MONUMENT", BUILD_MONUMENT}, {"SLINGER", UNIT_SLINGER}, {"MINER", UNIT_MINER},
    {"BAG", ITEM_BAG}, {"BLADE", ITEM_BLADE}, {"ARMOR", ITEM_ARMOR}, {"BOOTS", ITEM_BOOTS}, {"LAMP", ITEM_LAMP},
    {"FAN", ITEM_FAN}, {"FLASK", ITEM_FLASK}, {"NOTES", ITEM_NOTES},
    {"FORESTERS", VOCATION_FORESTERS}, {"MASONS", VOCATION_MASONS}, {"TINKERS", VOCATION_TINKERS},
    {"SCHOLARS", VOCATION_SCHOLARS}, {"RAIDERS", VOCATION_RAIDERS},
    {"SPIKE", TRAP_SPIKE}, {"GLUE", TRAP_GLUE}, {"THIEF", TRAP_THIEF}, {"STEAM", TRAP_STEAM}, {"NOISE", TRAP_NOISE},
    {"ROT", TRAP_ROT},
};

#define API_COUNT ((int)(sizeof api / sizeof api[0]))
#define CONST_COUNT ((int)(sizeof consts / sizeof consts[0]))

const char *bot_word_name(int i)
{
    if (i < 0 || i >= API_COUNT + CONST_COUNT + CB_COUNT) {
        return NULL;
    }
    return i < API_COUNT               ? api[i].name
         : i < API_COUNT + CONST_COUNT ? consts[i - API_COUNT].name
                                       : bot_callback_name((Callback)(i - API_COUNT - CONST_COUNT));
}

/* True if the words of the API name everything the game offers, in order. */
bool bot_words_complete(void)
{
    int count;
    const KnownWord *w = bot_words(&count);
    if (count != API_COUNT + CONST_COUNT + CB_COUNT) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        const char *name = bot_word_name(i);
        if (i < API_COUNT) {
            const char *sig = w[i].usage;
            size_t len = strlen(name);
            if (!sig || strncmp(sig, name, len) || sig[len] != '(') return false;
            const char *arg = sig + len + 1;
            int argc = *arg == ')' ? 0 : 1;
            while (*arg && *arg != ')') {
                if (*arg++ == ',') argc++;
            }
            if (*arg != ')' || argc != api[i].argc) return false;
        }
        if (strcmp(w[i].name, name) != 0) {
            return false;
        }
    }
    return true;
}

BotCtx bot_current;
_Static_assert(API_COUNT <= BOT_HOST_CAPACITY && CONST_COUNT <= BOT_HOST_CAPACITY, "Raise test host capacity");
const VmHost bot_host = {api, API_COUNT, consts, CONST_COUNT, &bot_current, API_COUNT - API_LATER};

/* --- what a run keeps locked --------------------------------------------------------- */

/* Without the words of those modules. Words of modules give way to the
 * program's own, locked or not: who wrote a route() before the Atlas came
 * keeps it. */
const VmHost *bot_host_without(unsigned locked)
{
    static VmHostFunc funcs[API_COUNT];
    static VmConst names[CONST_COUNT];
    static VmHost host;
    if (locked == 0) {
        return &bot_host;
    }
    host = (VmHost){funcs, 0, names, 0, &bot_current, 0};
    for (int later = 0; later < 2; later++) {
        for (int i = 0; i < API_COUNT; i++) {
            const Module of = module_of_word(api[i].name);
            const bool gives_way = i >= API_COUNT - API_LATER || of != MOD_NONE;
            if (gives_way == (later == 1) && (locked & MODULE_BIT(of)) == 0) {
                funcs[host.func_count++] = api[i];
            }
        }
        host.firm = later == 0 ? host.func_count : host.firm;
    }
    for (int i = 0; i < CONST_COUNT; i++) {
        if ((locked & MODULE_BIT(module_of_word(consts[i].name))) == 0) {
            names[host.const_count++] = consts[i];
        }
    }
    return &host;
}

static bool word_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

/* The first word of a line that waits for a module. */
Module bot_locked_word(const char *line, unsigned locked, char *word, size_t size)
{
    for (size_t i = 0; line[i] != 0 && line[i] != '\n';) {
        size_t n = 0;
        while (word_char(line[i + n])) {
            n++;
        }
        if (n > 0 && n < size) {
            memcpy(word, line + i, n);
            word[n] = 0;
            const Module m = module_of_word(word);
            if (m != MOD_NONE && (locked & MODULE_BIT(m)) != 0) {
                return m;
            }
        }
        i += n > 0 ? n : 1;
    }
    return MOD_NONE;
}
