#ifndef RATOS_MATERIALS_TESTS_H
#define RATOS_MATERIALS_TESTS_H

#include "arena/world.h"

/* The tests of materials, called by test_materials, and what they share. */

Colony *battle_home(void);
void battle_act(ActionKind kind, int dir, int what);
void battle_deposit(Tile t, int amount, int x, int y);
void test_slinger(void);
void test_crafting(void);
void test_piles(void);
void test_vocations(void);
void test_archive(void);
void test_ways(void);
void test_words(void);
void test_api_costs(void);
void test_examples(void);
void test_written_costs(void);

#endif
