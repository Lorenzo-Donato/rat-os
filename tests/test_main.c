/* Headless unit tests for the parts of RatOS that need no window. */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "test.h"
#include "main_tests.h"

int failures = 0;
int checks = 0;

static const struct {
    const char *name;
    void (*run)(void);
} tests[] = {
    {"utf8", test_utf8},
    {"grid", test_grid},
    {"font", test_font},
    {"strings_in_font", test_strings_in_font},
    {"palette", test_palette},
    {"prefs", test_prefs},
    {"hints", test_hints},
    {"buffer", test_buffer},
    {"editor", test_editor},
    {"split", test_split},
    {"player", test_player},
    {"catalog_judge", test_catalog_judge},
    {"memories", test_memories},
    {"native", test_native},
    {"kernel", test_kernel},
    {"api_drills", test_api_drills},
    {"trail", test_trail},
    {"mentor", test_mentor},
    {"now", test_now},
    {"battle", test_battle},
    {"run", test_run},
    {"tasks", test_tasks},
    {"waste", test_waste},
    {"ledger", test_ledger},
    {"notices", test_notices},
    {"bench", test_bench},
    {"rounds", test_rounds},
    {"trades", test_trades},
    {"materials", test_materials},
    {"frontier", test_frontier},
    {"gear", test_gear},
    {"traps", test_traps},
    {"replay", test_replay},
    {"versions", test_versions},
    {"dnb", test_dnb},
    {"story_mode", test_story_mode},
    {"generated_programs", test_generated_programs},
    {"vm", test_vm},
    {"malformed", test_malformed},
    {"first_mission", test_first_mission},
    {"campaign", test_campaign},
    {"farm", test_farm},
    {"brain", test_brain},
    {"teaching", test_teaching},
    {"freedom", test_freedom},
    {"messages", test_messages},
    {"diff", test_diff},
    {"brain_repetition", test_brain_repetition},
    {"vm_project", test_vm_project},
    {"vm_memory", test_vm_memory},
    {"vm_threads", test_vm_threads},
    {"vm_callbacks", test_vm_callbacks},
    {"vm_types", test_vm_types},
    {"worktree", test_worktree},
    {"arena", test_arena},
    {"match", test_match},
    {"shell", test_shell},
};

/* All of them, or only those named: "ratos_tests vm campaign". */
int main(int argc, char **argv)
{
    int ran = 0;
    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; i++) {
        bool wanted = argc < 2;
        for (int k = 1; k < argc; k++) {
            wanted = wanted || strcmp(argv[k], tests[i].name) == 0;
        }
        if (wanted) {
            tests[i].run();
            ran++;
        }
    }
    if (ran < argc - 1) {
        fprintf(stderr, "no test has one of these names\n");
        return 2;
    }
    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
