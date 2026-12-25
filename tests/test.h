#ifndef RATOS_TEST_H
#define RATOS_TEST_H

#include <stdio.h>

/* Shared by every test file: counts checks and failures. */
extern int failures;
extern int checks;

#define CHECK(cond)                                                     \
    do {                                                                \
        checks++;                                                       \
        if (!(cond)) {                                                  \
            failures++;                                                 \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

void test_vm_project(void);
void test_worktree(void);
void test_arena(void);
void test_match(void);
void test_vm_memory(void);
void test_vm_threads(void);
void test_vm_callbacks(void);
void test_vm_types(void);
void test_shell(void);
void test_campaign(void);
void test_farm(void);
void test_brain(void);
void test_teaching(void);
void test_freedom(void);
void test_messages(void);
void test_diff(void);
void test_brain_repetition(void);
void test_editor(void);
void test_split(void);
void test_player(void);
void test_catalog_judge(void);
void test_memories(void);
void test_native(void);
void test_kernel(void);
void test_api_drills(void);
void test_trail(void);
void test_mentor(void);
void test_now(void);
void test_battle(void);
void test_run(void);
void test_tasks(void);
void test_waste(void);
void test_ledger(void);
void test_notices(void);
void test_bench(void);
void test_rounds(void);
void test_trades(void);
void test_materials(void);
void test_frontier(void);
void test_gear(void);
void test_traps(void);
void test_replay(void);
void test_versions(void);
void test_dnb(void);
void test_story_mode(void);

#endif
