/* Headless unit tests for the parts of RatOS that need no window. */
#include <stdio.h>

#include "test.h"
#include "main_tests.h"

int failures = 0;
int checks = 0;

int main(void)
{
    test_utf8();
    test_grid();
    test_font();
    test_strings_in_font();
    test_palette();
    test_prefs();
    test_hints();
    test_buffer();
    test_editor();
    test_split();
    test_player();
    test_catalog_judge();
    test_memories();
    test_native();
    test_api_drills();
    test_trail();
    test_battle();
    test_run();
    test_tasks();
    test_waste();
    test_ledger();
    test_notices();
    test_bench();
    test_rounds();
    test_trades();
    test_materials();
    test_frontier();
    test_gear();
    test_traps();
    test_replay();
    test_versions();
    test_dnb();
    test_story_mode();
    test_generated_programs();
    test_vm();
    test_malformed();
    test_first_mission();
    test_campaign();
    test_farm();
    test_brain();
    test_teaching();
    test_freedom();
    test_messages();
    test_diff();
    test_brain_repetition();
    test_vm_project();
    test_vm_memory();
    test_vm_threads();
    test_vm_types();
    test_worktree();
    test_arena();
    test_match();
    test_shell();
    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
