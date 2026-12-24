#ifndef RATOS_PLAYER_TESTS_H
#define RATOS_PLAYER_TESTS_H

#include <stdbool.h>

/* The tests of what surrounds the player, called by test_player. */

extern const char *const player_dir;
bool drawable(const char *s);
void test_field_reset(void);
void test_records(void);
void test_saves(void);
void test_save_integrity(void);
void test_reading(void);
void test_tutorial(void);
void test_guide_and_tracks(void);
void test_handbook(void);
void test_knowledge(void);
void test_route(void);
void test_docs(void);
void test_page_view(void);
void test_api_words(void);
void test_catalog(void);
void test_key_names(void);
void test_word_card(void);
void test_cp_catalog(void);
void test_en_starters_and_guide(void);
void test_new_modes_persistence(void);
void test_facts_stress(void);
void test_diagrams(void);

#endif
