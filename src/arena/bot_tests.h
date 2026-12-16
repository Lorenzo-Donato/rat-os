#ifndef RATOS_BOT_TESTS_H
#define RATOS_BOT_TESTS_H

#include "core/worktree.h"
#include "vm/vm.h"

/* The player's own tests: every 'void test_...(void)' in the folder
 * tests/, compiled with the rest of the project and run one by one. Each
 * starts in a small empty room, a 12x12 map with a nest at (1, 1) and a
 * rat at (5, 5), and has these beyond the API of the game:
 *
 *   put_tile(x, y, WALL)      FLOOR or WALL
 *   put_crumbs(x, y, bytes)   a deposit
 *   put_rat(x, y, cargo)      where the rat is, and what it carries
 *   put_enemy(x, y)           a bug
 *   asked()                   what the rat asked for: NOTHING, MOVE, GATHER,
 *                             DROP, ATTACK, BUILD or REPAIR
 *   asked_dir()               in which direction
 *   play_turn()               does it, and the turn goes by
 *   expect(condition)
 *   expect_equal(got, want)
 *
 * A test fails at the first expect that is not so. */

#define BOT_TESTS_MAX 32
#define BOT_TEST_STEPS 200000

typedef struct {
    char name[VM_NAME_BYTES];
    bool passed;
    VmDiag why;       /* when it did not */
} BotTest;

typedef struct {
    bool built;
    VmDiag error;     /* when it was not */
    BotTest at[BOT_TESTS_MAX];
    int count;        /* 0: there are no tests */
    int passed;
} BotTests;

void bot_tests_run(const Worktree *wt, BotTests *out);

#endif
