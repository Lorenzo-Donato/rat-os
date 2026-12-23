#ifndef RATOS_BOT_API_PARTS_H
#define RATOS_BOT_API_PARTS_H

#include <stdbool.h>
#include <stdint.h>

#include "arena/arena.h"
#include "arena/bot_api.h"

/* The functions a program may call, a file for each subject. bot_api.c has
 * the table with their names; each api_ function has the type VmHostFn asks. */

enum { WHO_UNKNOWN = -1, WHO_NOBODY = 0, WHO_ALLY = 1, WHO_ENEMY = 2 };

const Unit *caller(const BotCtx *c);
const Colony *our_colony(const BotCtx *c);
int32_t api_my_id(void *ctx, const int32_t *args, int argc);
int32_t api_my_x(void *ctx, const int32_t *args, int argc);
int32_t api_my_y(void *ctx, const int32_t *args, int argc);
int32_t api_my_hp(void *ctx, const int32_t *args, int argc);
int32_t api_my_cargo(void *ctx, const int32_t *args, int argc);
int32_t api_cargo_max(void *ctx, const int32_t *args, int argc);
int32_t api_turn(void *ctx, const int32_t *args, int argc);
int32_t api_map_width(void *ctx, const int32_t *args, int argc);
int32_t api_map_height(void *ctx, const int32_t *args, int argc);
int32_t api_nest_x(void *ctx, const int32_t *args, int argc);
int32_t api_nest_y(void *ctx, const int32_t *args, int argc);
int32_t api_stored(void *ctx, const int32_t *args, int argc);
int32_t api_goal(void *ctx, const int32_t *args, int argc);
int32_t api_look(void *ctx, const int32_t *args, int argc);
int32_t api_crumbs(void *ctx, const int32_t *args, int argc);
int32_t api_unit_at(void *ctx, const int32_t *args, int argc);
int32_t api_steps_left(void *ctx, const int32_t *args, int argc);
int32_t api_heat(void *ctx, const int32_t *args, int argc);
int32_t api_my_kind(void *ctx, const int32_t *args, int argc);
bool deaf(const void *ctx);
int32_t api_nearest_x(void *ctx, const int32_t *args, int argc);
int32_t api_nearest_y(void *ctx, const int32_t *args, int argc);
int32_t api_enemy_x(void *ctx, const int32_t *args, int argc);
int32_t api_enemy_y(void *ctx, const int32_t *args, int argc);
int32_t api_building_at(void *ctx, const int32_t *args, int argc);
int32_t api_integrity(void *ctx, const int32_t *args, int argc);
int32_t api_work_left(void *ctx, const int32_t *args, int argc);
int32_t api_count(void *ctx, const int32_t *args, int argc);
int32_t api_price(void *ctx, const int32_t *args, int argc);
int32_t api_stock(void *ctx, const int32_t *args, int argc);
int32_t api_cost(void *ctx, const int32_t *args, int argc);
int32_t api_affordable(void *ctx, const int32_t *args, int argc);
int32_t api_left_at(void *ctx, const int32_t *args, int argc);
int32_t api_my_load(void *ctx, const int32_t *args, int argc);
int32_t api_breath(void *ctx, const int32_t *args, int argc);
int32_t api_breath_max(void *ctx, const int32_t *args, int argc);
int32_t api_my_item(void *ctx, const int32_t *args, int argc);
int32_t api_my_grade(void *ctx, const int32_t *args, int argc);
int32_t api_grade(void *ctx, const int32_t *args, int argc);
int32_t api_gives(void *ctx, const int32_t *args, int argc);
int32_t api_finds(void *ctx, const int32_t *args, int argc);
int32_t api_find_x(void *ctx, const int32_t *args, int argc);
int32_t api_find_y(void *ctx, const int32_t *args, int argc);
int32_t api_find_item(void *ctx, const int32_t *args, int argc);
int32_t api_find_grade(void *ctx, const int32_t *args, int argc);
int32_t api_traps(void *ctx, const int32_t *args, int argc);
int32_t api_trap_x(void *ctx, const int32_t *args, int argc);
int32_t api_trap_y(void *ctx, const int32_t *args, int argc);
int32_t api_trap_kind(void *ctx, const int32_t *args, int argc);
int32_t api_trap_at(void *ctx, const int32_t *args, int argc);
int32_t api_trap_cost(void *ctx, const int32_t *args, int argc);
int32_t api_jammed(void *ctx, const int32_t *args, int argc);
int32_t api_aim(void *ctx, const int32_t *args, int argc);
void note_order(const BotCtx *c);
int32_t api_craft(void *ctx, const int32_t *args, int argc);
int32_t api_crafting(void *ctx, const int32_t *args, int argc);
int32_t api_items(void *ctx, const int32_t *args, int argc);
int32_t api_adopt(void *ctx, const int32_t *args, int argc);
int32_t api_vocation(void *ctx, const int32_t *args, int argc);
int32_t api_monument_left(void *ctx, const int32_t *args, int argc);
int32_t api_rival_monument(void *ctx, const int32_t *args, int argc);
int32_t api_monument_x(void *ctx, const int32_t *args, int argc);
int32_t api_monument_y(void *ctx, const int32_t *args, int argc);
int32_t api_population(void *ctx, const int32_t *args, int argc);
int32_t api_population_max(void *ctx, const int32_t *args, int argc);
int32_t api_nest_hp(void *ctx, const int32_t *args, int argc);
int32_t api_debt(void *ctx, const int32_t *args, int argc);
int32_t api_knows(void *ctx, const int32_t *args, int argc);
int32_t api_route(void *ctx, const int32_t *args, int argc);
void observe_memory(const BotCtx *c, bool shared, int slot, bool write, int32_t old, int32_t value);
int32_t api_shared(void *ctx, const int32_t *args, int argc);
int32_t api_grab(void *ctx, const int32_t *args, int argc);
int32_t api_release(void *ctx, const int32_t *args, int argc);
int32_t api_share(void *ctx, const int32_t *args, int argc);
int32_t api_recruit(void *ctx, const int32_t *args, int argc);
int32_t api_research(void *ctx, const int32_t *args, int argc);
int32_t api_event(void *ctx, const int32_t *args, int argc);
int32_t api_next_event(void *ctx, const int32_t *args, int argc);
int32_t api_round_left(void *ctx, const int32_t *args, int argc);
int32_t api_charge(void *ctx, const int32_t *args, int argc);
int32_t api_spell(void *ctx, const int32_t *args, int argc);
int32_t api_rival_spell(void *ctx, const int32_t *args, int argc);
int32_t api_spell_price(void *ctx, const int32_t *args, int argc);
int32_t api_formed(void *ctx, const int32_t *args, int argc);
int32_t api_cast(void *ctx, const int32_t *args, int argc);
int32_t api_piped(void *ctx, const int32_t *args, int argc);
int32_t api_build(void *ctx, const int32_t *args, int argc);
int32_t api_reinforce(void *ctx, const int32_t *args, int argc);
int32_t api_repair(void *ctx, const int32_t *args, int argc);
int32_t api_dig(void *ctx, const int32_t *args, int argc);
int32_t api_salvage(void *ctx, const int32_t *args, int argc);
int32_t api_equip(void *ctx, const int32_t *args, int argc);
int32_t api_hand(void *ctx, const int32_t *args, int argc);
int32_t api_disarm(void *ctx, const int32_t *args, int argc);
int32_t api_set_trap(void *ctx, const int32_t *args, int argc);
int32_t api_move(void *ctx, const int32_t *args, int argc);
int32_t api_gather(void *ctx, const int32_t *args, int argc);
int32_t api_drop(void *ctx, const int32_t *args, int argc);
int32_t api_attack(void *ctx, const int32_t *args, int argc);
int32_t api_train(void *ctx, const int32_t *args, int argc);
int32_t api_train_price(void *ctx, const int32_t *args, int argc);
int32_t api_memory_slots(void *ctx, const int32_t *args, int argc);
int32_t api_recall(void *ctx, const int32_t *args, int argc);
int32_t api_remember(void *ctx, const int32_t *args, int argc);
int32_t api_marks(void *ctx, const int32_t *args, int argc);
int32_t api_mark_x(void *ctx, const int32_t *args, int argc);
int32_t api_mark_y(void *ctx, const int32_t *args, int argc);
int32_t api_mark_value(void *ctx, const int32_t *args, int argc);
int32_t api_mark_done(void *ctx, const int32_t *args, int argc);
int32_t api_mark_taken(void *ctx, const int32_t *args, int argc);
int32_t api_task_open(void *ctx, const int32_t *args, int argc);
int32_t api_toward(void *ctx, const int32_t *args, int argc);
int32_t api_press(void *ctx, const int32_t *args, int argc);
int32_t api_stay(void *ctx, const int32_t *args, int argc);
int32_t api_species_at(void *ctx, const int32_t *args, int argc);
int32_t api_opening(void *ctx, const int32_t *args, int argc);
int32_t api_genes_at(void *ctx, const int32_t *args, int argc);
int32_t api_hive_at(void *ctx, const int32_t *args, int argc);
int32_t api_ally_kind(void *ctx, const int32_t *args, int argc);
int32_t api_ally_item(void *ctx, const int32_t *args, int argc);
int32_t api_components(void *ctx, const int32_t *args, int argc);
int32_t api_hybrid(void *ctx, const int32_t *args, int argc);
int32_t api_recycle(void *ctx, const int32_t *args, int argc);
int32_t api_studied(void *ctx, const int32_t *args, int argc);
int32_t api_research_price(void *ctx, const int32_t *args, int argc);
int32_t api_trap_wait(void *ctx, const int32_t *args, int argc);
int32_t api_controlled(void *ctx, const int32_t *args, int argc);
int32_t api_prosperity(void *ctx, const int32_t *args, int argc);
int32_t api_occupation(void *ctx, const int32_t *args, int argc);

#endif
