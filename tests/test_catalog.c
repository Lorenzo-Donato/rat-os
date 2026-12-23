#include "test.h"

#include <stdlib.h>
#include <string.h>

#include "core/catalog.h"
#include "core/files.h"
#include "core/saves.h"
#include "core/story.h"

/* The Competitive Catalog accepts every correct program and no wrong one.
 * tests/catalog holds, for each problem, another algorithm than the
 * reference's; the ones named "errado" are wrong in a tempting way. */

typedef struct {
    const char *problem;
    const char *file;
    bool right;
} Attempt;

static const Attempt attempts[] = {
    {"cp_two_sum", "two_sum.vistos", true},
    {"cp_two_sum", "two_sum.de_tras", true},
    {"cp_two_sum", "two_sum.errado_ordem", false},
    {"cp_two_sum", "two_sum.errado_mesmo", false},
    {"cp_two_sum", "two_sum.errado_extra", false},
    {"cp_stock", "stock.pares", true},
    {"cp_parens", "parens.apagar", true},
    {"cp_bsearch", "bsearch.linear", true},
    {"cp_kadane", "kadane.prefixos", true},
    {"cp_single", "single.soma", true},
    {"cp_single", "single.contar", true},
    {"cp_stairs", "stairs.memo", true},
    {"cp_move_zeros", "move_zeros.bolha", true},
    {"cp_water", "water.pares", true},
    {"cp_prod_except", "product.pares", true},
    {"cp_robber", "robber.tabela", true},
    {"cp_coins", "coins.camadas", true},
    {"cp_coins", "coins.errado_guloso", false},
    {"cp_lis", "lis.caudas", true},
    {"cp_jump", "jump.de_tras", true},
    {"cp_subarray_k", "subarray_k.prefixos", true},
    {"cp_unique_paths", "paths.binomial", true},
    {"cp_trap_rain", "trap_rain.maximos", true},
    {"cp_edit_dist", "edit_dist.linhas", true},
    {"cp_min_jump", "min_jump.tabela", true},
    {"cp_knapsack", "knapsack.recursao", true},
    {"cp_knapsack", "knapsack.errado_repete", false},
};

static void test_attempts(void)
{
    static MissionReport rep; /* large */
    static char source[4096];
    bool covered[CATALOG_PROBLEMS] = {false};
    for (size_t i = 0; i < sizeof attempts / sizeof attempts[0]; i++) {
        const Attempt *a = &attempts[i];
        char path[512];
        const int problem = catalog_find(a->problem);
        snprintf(path, sizeof path, "%s/tests/catalog/%s.c", RATOS_SOURCE_DIR, a->file);
        const bool found = problem >= 0 && file_read(path, source, sizeof source);
        CHECK(found);
        if (!found) {
            fprintf(stderr, "  %s: no such problem or file\n", a->file);
            continue;
        }
        covered[problem] = covered[problem] || a->right;
        mission_check(&catalog_at(problem)->mission, source, &rep);
        const bool passed = rep.status == MISSION_PASSED;
        CHECK(passed == a->right);
        if (passed != a->right) {
            fprintf(stderr, "  %s: %s\n", a->file, rep.feedback);
        }
        /* a wrong program is told so, not stopped by the machine */
        CHECK(a->right || rep.status == MISSION_WRONG_OUTPUT);
    }
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        CHECK(covered[i]);
    }
}

/* What the statement promises about the numbers is true in every case. */
static void test_single_number_inputs(void)
{
    const Mission *m = &catalog_at(catalog_find("cp_single"))->mission;
    uint32_t rng = 7;
    for (int i = 0; i < 2000; i++) {
        MissionInput in = {{0}, 0};
        m->make(i, &rng, &in);
        const int n = in.v[0];
        int alone = 0, paired = 0;
        for (int a = 0; a < n; a++) {
            int times = 0;
            for (int b = 0; b < n; b++) times += in.v[1 + b] == in.v[1 + a];
            alone += times == 1;
            paired += times == 2;
        }
        CHECK(in.count == n + 1 && alone == 1 && paired == n - 1);
    }
}

/* An old backup beside a record from a newer game: the old progress may be
 * shown, but the newer record stays as it is. */
static void test_newer_record_is_kept(void)
{
    static const char *const folder = "ratos_test_saves";
    static const struct {
        const char *file, *old, *newer;
    } records[] = {
        {"catalogo.dat", "# RatOS catalog\nversion 1\ndone cp_two_sum 10 1\n", "# RatOS catalog\nversion 99\nnew thing\n"},
        {"historia.dat", "# RatOS story\nversion 1\nstory 1 1\ncap 0 1 12 5\n", "# RatOS story\nversion 99\nnew thing\n"},
    };
    char path[SAVE_PATH_BYTES], text[512];
    CHECK(file_make_dir(folder) && saves_init(folder, "Antigo"));
    saves_delete(0);
    CHECK(saves_create(0, "Futuro", 1000));
    for (int i = 0; i < 2; i++) {
        CHECK(save_file_path(records[i].file, path, sizeof path));
        CHECK(file_write_record(path, records[i].old) && file_write_record(path, records[i].newer));
    }
    catalog_forget();
    story_forget();
    CHECK(catalog_progress()->incompatible && !catalog_save());
    CHECK(story_progress()->incompatible && !story_save());
    CHECK(catalog_progress()->entry[0].solved && story_progress()->cleared == 1);
    for (int i = 0; i < 2; i++) {
        CHECK(save_file_path(records[i].file, path, sizeof path));
        CHECK(file_read(path, text, sizeof text) && strstr(text, "version 99\n") != NULL);
    }
    catalog_forget();
    story_forget();
    saves_delete(0);
    saves_close();
}

void test_catalog_judge(void)
{
    test_attempts();
    test_single_number_inputs();
    test_newer_record_is_kept();
}
