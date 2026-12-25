#include "test.h"

#include <stdlib.h>
#include <string.h>

#include "core/catalog.h"
#include "core/files.h"
#include "core/saves.h"
#include "progress/save_files.h"
#include "story/story.h"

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
    {"cp_stock", "stock.minimo", true},
    {"cp_parens", "parens.apagar", true},
    {"cp_bsearch", "bsearch.linear", true},
    {"cp_kadane", "kadane.prefixos", true},
    {"cp_single", "single.soma", true},
    {"cp_single", "single.contar", true},
    {"cp_stairs", "stairs.memo", true},
    {"cp_move_zeros", "move_zeros.bolha", true},
    {"cp_move_zeros", "move_zeros.escrita", true},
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
    {"cp_trap_rain", "trap_rain.pontas", true},
    {"cp_edit_dist", "edit_dist.linhas", true},
    {"cp_min_jump", "min_jump.tabela", true},
    {"cp_knapsack", "knapsack.recursao", true},
    {"cp_knapsack", "knapsack.errado_repete", false},
    {"cp_sieve", "sieve.crivo", true},
    {"cp_sieve", "sieve.errado_um", false},
    {"cp_collatz", "collatz.recursao", true},
    {"cp_collatz", "collatz.laco", true},
    {"cp_sacks", "sacks.subtrai", true},
    {"cp_sacks", "sacks.resto", true},
    {"cp_mirror", "mirror.inverso", true},
    {"cp_mirror", "mirror.errado_sinal", false},
    {"cp_anagram", "anagram.ordena", true},
    {"cp_anagram", "anagram.conta", true},
    {"cp_anagram", "anagram.errado_soma", false},
    {"cp_majority", "majority.saldo", true},
    {"cp_unique_sorted", "unique_sorted.dois_ponteiros", true},
    {"cp_missing", "missing.xor", true},
    {"cp_missing", "missing.errado_ultimo", false},
    {"cp_hamming", "hamming.divisao", true},
    {"cp_hamming", "hamming.xor", true},
    {"cp_roman", "roman.de_tras", true},
    {"cp_roman", "roman.errado_soma", false},
    {"cp_pairs", "pairs.risca", true},
    {"cp_pairs", "pairs.conta", true},
    {"cp_pairs", "pairs.errado_vizinhos", false},
    {"cp_caesar", "caesar.passo_a_passo", true},
    {"cp_caesar", "caesar.errado_negativo", false},
    {"cp_josephus", "josephus.simula", true},
    {"cp_josephus", "josephus.formula", true},
    {"cp_lcs", "lcs.linhas", true},
    {"cp_lcs", "lcs.errado_guloso", false},
    {"cp_puddles", "puddles.inunda", true},
    {"cp_puddles", "puddles.errado_vizinhos", false},
    {"cp_turned", "turned.metades", true},
    {"cp_turned", "turned.errado_simples", false},
    {"cp_warmer", "warmer.pilha", true},
    {"cp_warmer", "warmer.errado_igual", false},
    {"cp_spiral", "spiral.limites", true},
    {"cp_spiral", "spiral.errado_volta", false},
    {"cp_shifts", "shifts.ordena", true},
    {"cp_shifts", "shifts.errado_dentro", false},
    {"cp_three_zero", "three_zero.dois_ponteiros", true},
    {"cp_three_zero", "three_zero.errado_repete", false},
    {"cp_no_repeat", "no_repeat.janela", true},
    {"cp_no_repeat", "no_repeat.errado_volta", false},
    {"cp_powmod", "powmod.quadrados", true},
    {"cp_powmod", "powmod.recursao", true},
    {"cp_next_perm", "next_perm.pivo", true},
    {"cp_next_perm", "next_perm.errado_sem_inverter", false},
    {"cp_halves", "halves.somas", true},
    {"cp_halves", "halves.errado_guloso", false},
    {"cp_queens", "queens.volta_atras", true},
    {"cp_queens", "queens.bits", true},
    {"cp_queens", "queens.errado_torres", false},
    {"cp_billboard", "billboard.pilha", true},
    {"cp_billboard", "billboard.errado_menor", false},
    {"cp_two_medians", "two_medians.intercala", true},
    {"cp_two_medians", "two_medians.corte", true},
    {"cp_two_medians", "two_medians.errado_media", false},
    {"cp_inversions", "inversions.intercala", true},
    {"cp_inversions", "inversions.bolha", true},
    {"cp_inversions", "inversions.errado_vizinhos", false},
    {"cp_window_peak", "window_peak.fila", true},
    {"cp_window_peak", "window_peak.errado_zero", false},
    {"cp_chain", "chain.memoria", true},
    {"cp_chain", "chain.errado_em_ordem", false},
};

static void test_attempts(void)
{
    static MissionReport rep; /* large */
    static char source[4096];
    bool covered[CATALOG_PROBLEMS] = {false}, under_par[CATALOG_PROBLEMS] = {false};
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
        under_par[problem] = under_par[problem] || (passed && rep.steps <= catalog_at(problem)->mission.par);
        CHECK(passed == a->right);
        if (passed != a->right) {
            fprintf(stderr, "  %s: %s\n", a->file, rep.feedback);
        }
        /* a wrong program is told so, not stopped by the machine */
        CHECK(a->right || rep.status == MISSION_WRONG_OUTPUT);
    }
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        CHECK(covered[i] && under_par[i]);
    }
}

/* The numbers of "Entrada: 4 9  2 7  ->  Saída: 0 1", before and after the arrow. */
static int numbers(const char *text, const char *end, int32_t *v, int limit)
{
    int n = 0;
    while (text < end && n < limit) {
        const bool digit = *text >= '0' && *text <= '9';
        const bool minus = *text == '-' && text[1] >= '0' && text[1] <= '9';
        if (digit || minus) {
            char *after;
            v[n++] = (int32_t)strtol(text, &after, 10);
            text = after;
        } else {
            text++;
        }
    }
    return n;
}

/* The example shown is what the judge would say, and the code the player
 * starts from is not an answer yet. */
static void test_statements(void)
{
    static MissionReport rep; /* large */
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        const CatalogProblem *cp = catalog_at(i);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            const char *text = cp->example[lang], *arrow = strstr(text, "->");
            CHECK(arrow != NULL);
            if (arrow == NULL) continue;
            MissionInput in = {{0}, 0};
            in.count = numbers(text, arrow, in.v, MISSION_INPUTS);
            int32_t shown[MISSION_INPUTS], right[MISSION_INPUTS];
            char out[256] = "";
            cp->mission.expect(&in, out, sizeof out);
            const int n = numbers(arrow + 2, text + strlen(text), shown, MISSION_INPUTS);
            const bool same = numbers(out, out + strlen(out), right, MISSION_INPUTS) == n &&
                              memcmp(shown, right, sizeof shown[0] * (size_t)n) == 0;
            CHECK(n > 0 && same);
            if (!same) fprintf(stderr, "  %s: \"%s\", but the judge says %s\n", cp->mission.id, text, out);

            mission_check(&cp->mission, cp->starter_lang[lang], &rep);
            CHECK(rep.status == MISSION_WRONG_OUTPUT);
            if (rep.status != MISSION_WRONG_OUTPUT) fprintf(stderr, "  %s: the starter gives %d\n", cp->mission.id, rep.status);
        }
    }
}

/* No case has more numbers than a MissionInput holds. */
static void test_inputs_fit(void)
{
    uint32_t rng = 11;
    for (int p = 0; p < CATALOG_PROBLEMS; p++) {
        int most = 0;
        for (int i = 0; i < 2000; i++) {
            /* room after it, for a case that goes too far to be seen */
            struct { MissionInput in; int32_t beyond[MISSION_INPUTS]; } room = {{{0}, 0}, {0}};
            catalog_at(p)->mission.make(i, &rng, &room.in);
            if (room.in.count > most) most = room.in.count;
        }
        CHECK(most > 0 && most <= MISSION_INPUTS);
    }
}

/* Who had solved the first twenty keeps every achievement they had. */
static void test_first_twenty_keep_their_achievements(void)
{
    static const char *const first[] = {
        "cp_two_sum", "cp_stock", "cp_parens", "cp_bsearch", "cp_kadane", "cp_single", "cp_stairs", "cp_move_zeros",
        "cp_water", "cp_prod_except", "cp_robber", "cp_coins", "cp_lis", "cp_jump", "cp_subarray_k", "cp_unique_paths",
        "cp_trap_rain", "cp_edit_dist", "cp_min_jump", "cp_knapsack",
    };
    CatalogProgress p;
    memset(&p, 0, sizeof p);
    for (int i = 0; i < 20; i++) {
        catalog_record_pass(&p, catalog_find(first[i]), 1);
    }
    CHECK(catalog_solved_count(&p, -1) == 20 && catalog_achievement_unlocked_count(&p) == 8);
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
    CHECK(file_make_dir(folder) && saves_init(folder, "Antigo", save_file_name));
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
    test_statements();
    test_inputs_fit();
    test_first_twenty_keep_their_achievements();
    test_single_number_inputs();
    test_newer_record_is_kept();
}
