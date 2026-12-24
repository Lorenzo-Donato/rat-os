#ifndef RATOS_BATTLE_TESTS_H
#define RATOS_BATTLE_TESTS_H

#include <stdbool.h>

#include "arena/arena.h"
#include "arena/bot.h"
#include "arena/match.h"
#include "arena/world.h"

/* The tests of a battle, called by test_battle, and what they share. */

extern Match battle_match; /* large */
extern Arena battle_world;
extern ArenaLog battle_events;
extern TurnInput battle_input;
bool battle_told(EventKind kind, int value);
void battle_turn(void);
void battle_open_field(bool faults);
Unit *battle_loner(Kind kind);
void battle_order(ActionKind kind, int what);
void test_repair_lesson(void);
void test_last_material(void);
void test_nest_fall(void);
void test_structural_conflicts(void);
void test_works(void);
void test_economy(void);
void test_faults(void);
bool battle_ready(BotProgram *p, int who);
void test_rival_search(void);
void test_rival_supply(void);
void test_rival_repairs(void);
void test_rival_trail(void);
void test_rival_savings(void);
void test_battles(void);
void test_battle_records(void);
void test_conquest(void);
void test_first_sectors(void);
void test_allies(void);
void test_league(void);

#endif
