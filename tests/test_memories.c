/* Rat Memories: its exercises, what judges them, its save and its sandbox. */
#include "test.h"

#include <stdlib.h>
#include <string.h>

#include "core/files.h"
#include "core/saves.h"
#include "memories/judge.h"
#include "memories/ledger.h"
#include "memories/progress.h"
#include "memories/sandbox.h"
#include "player_tests.h"
#include "progress/save_files.h"

static MissionReport rep; /* large */

/* --- solutions ------------------------------------------------------------------ */

/* tests/memories has programs for every exercise the player writes: right
 * ones that work in different ways, and wrong ones that tempt. */
typedef struct {
    const char *exercise;
    const char *file;
    MemoryVerdict verdict;
    MissionStatus status;
} Attempt;

#define RIGHT VERDICT_DONE, MISSION_PASSED

static const Attempt attempts[] = {
    {"mem_narrow", "narrow.certo", RIGHT},
    {"mem_narrow", "narrow.errado_short", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_byte_of", "byte_of.certo", RIGHT},
    {"mem_byte_of", "byte_of.soma_256", RIGHT},
    {"mem_byte_of", "byte_of.errado_com_sinal", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_byte_of", "byte_of.errado_de_int_em_int", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_copy_bytes", "copy_bytes.certo", RIGHT},
    {"mem_copy_bytes", "copy_bytes.memcpy", RIGHT},
    {"mem_copy_bytes", "copy_bytes.errado_para_no_zero", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_copy_bytes", "copy_bytes.errado_uma_a_mais", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_dead_frame", "dead_frame.heap", RIGHT},
    {"mem_dead_frame", "dead_frame.quem_chama", RIGHT},
    {"mem_dead_frame", "dead_frame.estatica", RIGHT},
    {"mem_dead_frame", "dead_frame.errado_vaza", VERDICT_FAILED, MISSION_LEAKED},
    {"mem_history", "history.circular", RIGHT},
    {"mem_history", "history.empurra", RIGHT},
    {"mem_history", "history.errado_sem_volta", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_history", "history.errado_esquecido", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_scratch", "scratch.pilha", RIGHT},
    {"mem_scratch", "scratch.sem_rascunho", RIGHT},
    {"mem_param_size", "param_size.certo", RIGHT},
    {"mem_param_size", "param_size.errado_bytes", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_nowhere", "nowhere.primeiro", RIGHT},
    {"mem_nowhere", "nowhere.confere", RIGHT},
    {"mem_nowhere", "nowhere.errado_zero", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_lost_block", "lost_block.duas_estrelas", RIGHT},
    {"mem_lost_block", "lost_block.devolve", RIGHT},
    {"mem_lost_block", "lost_block.errado_copia", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_range", "range.certo", RIGHT},
    {"mem_range", "range.indice", RIGHT},
    {"mem_range", "range.errado_le_antes", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_range", "range.errado_le_o_fim", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_overlap", "overlap.certo", RIGHT},
    {"mem_overlap", "overlap.rascunho", RIGHT},
    {"mem_overlap", "overlap.errado_sempre_do_fim", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_two_stars", "two_stars.elo", RIGHT},
    {"mem_two_stars", "two_stars.anterior", RIGHT},
    {"mem_two_stars", "two_stars.errado_vaza", VERDICT_FAILED, MISSION_LEAKED},
    {"mem_two_stars", "two_stars.errado_pula", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_two_stars", "two_stars.errado_depois", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_four", "four.vetor", RIGHT},
    {"mem_four", "four.errado_pilha", VERDICT_FAILED, MISSION_MISSING_CONCEPT},
    {"mem_four", "four.errado_ordem", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_four", "four.errado_vaza", VERDICT_FAILED, MISSION_LEAKED},
    {"mem_sizeof", "sizeof.certo", RIGHT},
    {"mem_refusal", "refusal.certo", RIGHT},
    {"mem_refusal", "refusal.errado_sem_conferir", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_refusal", "refusal.errado_pilha", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_census", "census.calloc", RIGHT},
    {"mem_census", "census.laco", RIGHT},
    {"mem_stale", "stale.certo", RIGHT},
    {"mem_stale", "stale.errado_sem_realloc", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_until_zero", "until_zero.dobra", RIGHT},
    {"mem_until_zero", "until_zero.um_a_um", RIGHT},
    {"mem_until_zero", "until_zero.lista", RIGHT},
    {"mem_until_zero", "until_zero.errado_fixo", VERDICT_FAILED, MISSION_MISSING_CONCEPT},
    {"mem_raise", "raise.certo", RIGHT},
    {"mem_raise", "raise.errado_desiste", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_doubling", "doubling.dobra", RIGHT},
    {"mem_doubling", "doubling.de_dois_em_dois", VERDICT_EXPENSIVE, MISSION_PASSED},
    {"mem_release_list", "release_list.laco", RIGHT},
    {"mem_release_list", "release_list.recursao", RIGHT},
    {"mem_release_list", "release_list.errado_depois", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_release_list", "release_list.errado_primeiro", VERDICT_FAILED, MISSION_LEAKED},
    {"mem_early_exit", "early_exit.certo", RIGHT},
    {"mem_two_owners", "two_owners.certo", RIGHT},
    {"mem_two_owners", "two_owners.errado_um_free", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_loop_leak", "loop_leak.dentro", RIGHT},
    {"mem_loop_leak", "loop_leak.um_bloco", RIGHT},
    {"mem_loop_leak", "loop_leak.errado_duplo", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_terminator", "terminator.certo", RIGHT},
    {"mem_inside", "inside.antes", RIGHT},
    {"mem_inside", "inside.valor", RIGHT},
    {"mem_inside", "inside.errado_vaza", VERDICT_FAILED, MISSION_LEAKED},
    {"mem_safe_copy", "safe_copy.certo", RIGHT},
    {"mem_safe_copy", "safe_copy.errado_sem_limite", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_safe_copy", "safe_copy.errado_uma_a_mais", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_safe_copy", "safe_copy.errado_sem_fim", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_align_up", "align_up.mascara", RIGHT},
    {"mem_align_up", "align_up.divisao", RIGHT},
    {"mem_align_up", "align_up.errado_sempre_sobe", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_misaligned", "misaligned.memcpy", RIGHT},
    {"mem_misaligned", "misaligned.monta", RIGHT},
    {"mem_misaligned", "misaligned.errado_com_sinal", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_compare_holes", "compare_holes.campos", RIGHT},
    {"mem_compare_holes", "compare_holes.zerado", RIGHT},
    {"mem_compare_holes", "compare_holes.errado_so_o_tipo", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_aligned_region", "aligned_region.certo", RIGHT},
    {"mem_aligned_region", "aligned_region.errado_so_usado", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_aligned_region", "aligned_region.errado_gasta_na_recusa", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_compact", "compact.certo", RIGHT},
    {"mem_compact", "compact.errado_esquece_o_inicio", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_compact", "compact.errado_do_fim", VERDICT_FAILED, MISSION_FORMAT},
    {"mem_arena_alloc", "arena_alloc.certo", RIGHT},
    {"mem_arena_alloc", "arena_alloc.mascara", RIGHT},
    {"mem_arena_alloc", "arena_alloc.errado_sem_alinhar", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_arena_alloc", "arena_alloc.errado_sem_conferir", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_arena_alloc", "arena_alloc.errado_gasta_na_recusa", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_marks", "marks.certo", RIGHT},
    {"mem_marks", "marks.errado_confia", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_marks", "marks.errado_zera", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_one_lease", "one_lease.vetor_de_nos", RIGHT},
    {"mem_one_lease", "one_lease.arena_estatica", RIGHT},
    {"mem_escaped", "escaped.sem_voltar", RIGHT},
    {"mem_escaped", "escaped.quem_chama", RIGHT},
    {"mem_chain", "chain.certo", RIGHT},
    {"mem_chain", "chain.errado_perde_blocos", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_chain", "chain.errado_solta_um", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_chain", "chain.errado_depois", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_chain", "chain.errado_nao_troca", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_pool", "pool.lista", RIGHT},
    {"mem_pool", "pool.varre", RIGHT},
    {"mem_pool", "pool.errado_perde_a_lista", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_pool", "pool.errado_sem_fim", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_pool_twice", "pool_twice.um_lugar", RIGHT},
    {"mem_pool_twice", "pool_twice.recusa", RIGHT},
    {"mem_slab", "slab.certo", RIGHT},
    {"mem_slab", "slab.errado_pagina", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_slab", "slab.errado_uma_pagina", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_stack_alloc", "stack_alloc.certo", RIGHT},
    {"mem_stack_alloc", "stack_alloc.no_fim", RIGHT},
    {"mem_stack_alloc", "stack_alloc.errado_sobre_o_cabecalho", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_stack_alloc", "stack_alloc.errado_esquece_o_cabecalho", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_fits", "fits.certo", RIGHT},
    {"mem_fits", "fits.errado_o_menor", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_fits", "fits.errado_justo", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_coalesce", "coalesce.certo", RIGHT},
    {"mem_coalesce", "coalesce.errado_tira_o_outro", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_coalesce", "coalesce.varre", RIGHT},
    {"mem_buddy", "buddy.certo", RIGHT},
    {"mem_buddy", "buddy.recursao", RIGHT},
    {"mem_buddy", "buddy.errado_vizinho", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_buddy", "buddy.errado_uma_vez", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_buddy", "buddy.errado_sem_tamanho", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_size_class", "size_class.certo", RIGHT},
    {"mem_size_class", "size_class.errado_potencia", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_size_class", "size_class.errado_passo_cedo", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_remote", "remote.certo", RIGHT},
    {"mem_remote", "remote.sempre", RIGHT},
    {"mem_remote", "remote.errado_copia", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_tlsf", "tlsf.bits", RIGHT},
    {"mem_tlsf", "tlsf.divisao", RIGHT},
    {"mem_tlsf", "tlsf.errado_arredonda", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_bitmap", "bitmap.metades", RIGHT},
    {"mem_bitmap", "bitmap.laco", RIGHT},
    {"mem_bitmap", "bitmap.errado_ignora_desde", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_scan", "scan.pilha", RIGHT},
    {"mem_scan", "scan.lista", RIGHT},
    {"mem_scan", "scan.errado_so_novas", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_worst", "worst.certo", RIGHT},
    {"mem_worst", "worst.errado_sem_ordenar", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_worst", "worst.errado_media", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_header", "header.certo", RIGHT},
    {"mem_header", "header.outro_jeito", RIGHT},
    {"mem_header", "header.errado_conta_em_cabecalhos", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_header", "header.errado_sem_o_cabecalho", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_my_malloc", "my_malloc.certo", RIGHT},
    {"mem_my_malloc", "my_malloc.errado_nao_corta", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_my_malloc", "my_malloc.errado_sempre_corta", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_my_malloc", "my_malloc.errado_sem_arredondar", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_my_free", "my_free.certo", RIGHT},
    {"mem_my_free", "my_free.errado_sem_juntar", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_my_free", "my_free.errado_perde_o_cabecalho", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_my_free", "my_free.errado_null", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_my_realloc", "my_realloc.certo", RIGHT},
    {"mem_my_realloc", "my_realloc.errado_depois_da_recusa", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_architect", "architect.junta_ao_pedir", RIGHT},
    {"mem_architect", "architect.mapa_de_bytes", RIGHT},
    {"mem_architect", "architect.errado_nao_junta", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_architect", "architect.errado_arena", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_decode", "decode.certo", RIGHT},
    {"mem_decode", "decode.errado_com_sinal", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_decode", "decode.errado_sem_marca", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_read_only", "read_only.vetor", RIGHT},
    {"mem_read_only", "read_only.heap", RIGHT},
    {"mem_read_only", "read_only.errado_sem_zero", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_map", "map.certo", RIGHT},
    {"mem_map", "map.errado_inclui_o_fim", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_map", "map.errado_so_o_comeco", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_refcount", "refcount.certo", RIGHT},
    {"mem_refcount", "refcount.errado_le_depois", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_refcount", "refcount.errado_nunca_libera", VERDICT_FAILED, MISSION_LEAKED},
    {"mem_refcount", "refcount.errado_sempre_libera", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_swap_owner", "swap_owner.pega_antes", RIGHT},
    {"mem_swap_owner", "swap_owner.confere_se_e_o_mesmo", RIGHT},
    {"mem_swap_owner", "swap_owner.errado_nao_solta", VERDICT_FAILED, MISSION_LEAKED},
    {"mem_trusted_size", "trusted_size.certo", RIGHT},
    {"mem_trusted_size", "trusted_size.errado_so_o_arquivo", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_trusted_size", "trusted_size.errado_so_o_vetor", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_trusted_size", "trusted_size.errado_negativo", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_trusted_size", "trusted_size.errado_esquece_o_zero", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_save", "save.certo", RIGHT},
    {"mem_save", "save.memcpy", RIGHT},
    {"mem_save", "save.errado_a_struct_inteira", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_save", "save.errado_com_sinal", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_fragmented", "fragmented.mascara", RIGHT},
    {"mem_fragmented", "fragmented.bit_a_bit", RIGHT},
    {"mem_fragmented", "fragmented.errado_desloca_32", VERDICT_FAILED, MISSION_VM_ERROR},
    {"mem_fragmented", "fragmented.errado_passa_do_fim", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_fragmented", "fragmented.errado_alterna", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_slot_size", "slot_size.certo", RIGHT},
    {"mem_slot_size", "slot_size.errado_uma_vaga_a_mais", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_slot_size", "slot_size.errado_empate", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_slot_size", "slot_size.errado_sem_controle", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_keith", "keith.mascara", RIGHT},
    {"mem_keith", "keith.divisao", RIGHT},
    {"mem_keith", "keith.errado_dobra_o_justo", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_keith", "keith.errado_vaga_da_regiao", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_buddy_split", "buddy_split.certo", RIGHT},
    {"mem_buddy_split", "buddy_split.errado_o_primeiro", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_buddy_split", "buddy_split.errado_nao_parte", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_buddy_split", "buddy_split.errado_perde_metades", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_cache", "cache.certo", RIGHT},
    {"mem_cache", "cache.errado_comeca_em_zero", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_cache", "cache.errado_so_a_ultima", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_soa", "soa.certo", RIGHT},
    {"mem_soa", "soa.errado_todos_andam", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_soa", "soa.errado_sem_n", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_dense", "dense.troca_com_o_ultimo", RIGHT},
    {"mem_dense", "dense.em_ordem", RIGHT},
    {"mem_dense", "dense.errado_so_um_vetor", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
    {"mem_dense", "dense.errado_avanca_sempre", VERDICT_FAILED, MISSION_WRONG_OUTPUT},
};

static void test_attempts(void)
{
    static char source[4096];
    bool covered[MEMORIES_EXERCISES] = {false};
    for (size_t i = 0; i < sizeof attempts / sizeof attempts[0]; i++) {
        const Attempt *a = &attempts[i];
        char path[512];
        const int at = memories_find(a->exercise);
        snprintf(path, sizeof path, "%s/tests/memories/%s.c", RATOS_SOURCE_DIR, a->file);
        const bool found = at >= 0 && file_read(path, source, sizeof source);
        CHECK(found);
        if (!found) {
            continue;
        }
        const MemoryVerdict verdict = memories_check(memories_at(at), source, &rep);
        const bool same = verdict == a->verdict && rep.status == a->status;
        CHECK(same);
        if (!same) {
            fprintf(stderr, "  %s: verdict %d, status %d: %s\n", a->file, verdict, rep.status, rep.feedback);
        }
        covered[at] = covered[at] || verdict == VERDICT_DONE;
    }
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        const MemoryMode mode = memories_at(i)->mode;
        CHECK(covered[i] || mode == MEM_LEARN || mode == MEM_PREDICT);
    }
}

/* --- starting texts --------------------------------------------------------------- */

/* The mistake each MEM_REPAIR starts with is the one its chapter is about. */
static const struct {
    const char *exercise;
    MissionStatus status;
    VmFault fault;
} broken[] = {
    {"mem_narrow", MISSION_WRONG_OUTPUT, FAULT_NONE},         {"mem_dead_frame", MISSION_VM_ERROR, FAULT_DEAD_FRAME},
    {"mem_param_size", MISSION_WRONG_OUTPUT, FAULT_NONE},     {"mem_nowhere", MISSION_VM_ERROR, FAULT_NULL},
    {"mem_lost_block", MISSION_VM_ERROR, FAULT_NULL},
    {"mem_misaligned", MISSION_VM_ERROR, FAULT_WILD},         {"mem_compare_holes", MISSION_VM_ERROR, FAULT_UNWRITTEN},
    {"mem_sizeof", MISSION_VM_ERROR, FAULT_OUT_OF_BOUNDS},    {"mem_census", MISSION_VM_ERROR, FAULT_UNWRITTEN},
    {"mem_stale", MISSION_VM_ERROR, FAULT_FREED},             {"mem_raise", MISSION_VM_ERROR, FAULT_NULL},
    {"mem_early_exit", MISSION_LEAKED, FAULT_LEAK},           {"mem_two_owners", MISSION_VM_ERROR, FAULT_DOUBLE_FREE},
    {"mem_loop_leak", MISSION_LEAKED, FAULT_LEAK},            {"mem_terminator", MISSION_VM_ERROR, FAULT_OUT_OF_BOUNDS},
    {"mem_inside", MISSION_VM_ERROR, FAULT_FREED},            {"mem_escaped", MISSION_WRONG_OUTPUT, FAULT_NONE},
    {"mem_pool_twice", MISSION_WRONG_OUTPUT, FAULT_NONE},     {"mem_coalesce", MISSION_WRONG_OUTPUT, FAULT_NONE},
    {"mem_remote", MISSION_WRONG_OUTPUT, FAULT_NONE},         {"mem_my_realloc", MISSION_WRONG_OUTPUT, FAULT_NONE},
    {"mem_read_only", MISSION_VM_ERROR, FAULT_READ_ONLY},     {"mem_swap_owner", MISSION_VM_ERROR, FAULT_FREED},
    {"mem_trusted_size", MISSION_VM_ERROR, FAULT_OUT_OF_BOUNDS},
};

static void test_broken_starters(void)
{
    int repairs = 0;
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        repairs += memories_at(i)->mode == MEM_REPAIR;
    }
    CHECK(repairs == (int)(sizeof broken / sizeof broken[0]));
    for (size_t i = 0; i < sizeof broken / sizeof broken[0]; i++) {
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            const int at = memories_find(broken[i].exercise);
            CHECK(memories_check(memories_at(at), memories_starter(at, (Lang)lang), &rep) == VERDICT_FAILED);
            const VmFault fault = rep.status == MISSION_LEAKED ? rep.vm.leak.fault : rep.vm.diag.fault;
            const bool same = rep.status == broken[i].status && fault == broken[i].fault;
            CHECK(same);
            if (!same) {
                fprintf(stderr, "  %s: status %d, %s\n", broken[i].exercise, rep.status, rep.feedback);
            }
        }
    }
}

static void test_other_starters(void)
{
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        const MemoryExercise *e = memories_at(i);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            VmDiag diag;
            const char *starter = memories_starter(i, (Lang)lang);
            CHECK(mission_compiles(&e->mission, starter, &diag));
            if (e->mode == MEM_LEARN) {
                CHECK(memories_check(e, starter, &rep) == VERDICT_WALK && rep.vm.warning_count == 0);
            } else if (e->mode == MEM_OPTIMIZE) {
                CHECK(memories_check(e, starter, &rep) == VERDICT_EXPENSIVE);
            } else if (e->mode == MEM_BUILD) {
                CHECK(memories_check(e, starter, &rep) == VERDICT_FAILED);
            }
        }
    }
}

/* Worked out by hand: the game takes them from the machine. */
static const struct {
    const char *exercise;
    const char *answer[LANG_COUNT];
    const char *other;
} answers[] = {
    {"mem_count_bytes", {"5 4 12 6", "5 4 12 6"}, "4 4 6 6"}, {"mem_little_end", {"232 3 0 0", "232 3 0 0"}, "0 0 3 232"},
    {"mem_static_count", {"11 11 12 11 13 11", "11 11 12 11 13 11"}, "11 11 12 12 13 13"}, {"mem_deep", {"8", "8"}, "14"},
    {"mem_three_ways", {"1 9 3", "1 9 3"}, "1 9 10"}, {"mem_text_or_arrow", {"6 4 6 gatos atos", "6 4 6 gatos atos"}, "5 4 6 gatos atos"},
    {"mem_row_of_texts", {"caco ita c n", "caco ita c n"}, "caco caco c n"},
    {"mem_walk", {"40 30 3 12", "40 30 3 12"}, "40 30 3 3"}, {"mem_star_plus", {"5 6 5 7 1", "5 6 5 7 1"}, "6 7 5 6 2"},
    {"mem_reorder", {"20 12", "20 12"}, "12 12"}, {"mem_external", {"88 32 2", "88 32 2"}, "88 88 3"},
    {"mem_bytes", {"29", "29 bytes"}, "24"},   {"mem_zero_end", {"8 oi", " 8  hi "}, "8"},
    {"mem_shrink", {"10 20 1", "10 20 1"}, "10 20 30"}, {"mem_left_behind", {"16", "16 B"}, "24"},
    {"mem_ghost", {"11", "11"}, "9"},          {"mem_one_too_many", {"9", "9"}, "8"},
    {"mem_padding", {"24", "24"}, "18"},       {"mem_frames", {"56 88 40 88", "56 88 40 88"}, "56 144 184 184"},
    {"mem_last_in", {"1 2 0", "1 2 0"}, "0 2 1"}, {"mem_stack_order", {"0 1 1 16", "0 1 1 16"}, "1 1 1 0"},
    {"mem_round_up", {"249 352", "249 352"}, "249 288"}, {"mem_thread_cache", {"2 2", "2 2"}, "3 2"},
    {"mem_lines", {"8 1", "8 1"}, "16 16"},    {"mem_who_heap", {"44", "44 bytes"}, "244"},
    {"mem_cycle", {"16", "16"}, "0"},          {"mem_rows", {"16 256", "16 256"}, "16 16"},
    {"mem_one_rat", {"50 7 1 8", "50 7 1 8"}, "50 7 8 1"},
};

static void test_predictions(void)
{
    int asked = 0;
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        asked += memories_at(i)->mode == MEM_PREDICT;
        CHECK((memories_at(i)->ask != ASK_NOTHING) == (memories_at(i)->mode == MEM_PREDICT));
    }
    CHECK(asked == (int)(sizeof answers / sizeof answers[0]));
    for (size_t i = 0; i < sizeof answers / sizeof answers[0]; i++) {
        const int at = memories_find(answers[i].exercise);
        const MemoryExercise *e = memories_at(at);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            const char *source = memories_starter(at, (Lang)lang);
            const bool right = memories_predict(e, source, answers[i].answer[lang], &rep) == VERDICT_DONE;
            CHECK(right);
            if (!right) {
                char said[128];
                memories_answer(e, &rep, said, sizeof said);
                fprintf(stderr, "  %s: the machine says '%s'\n", answers[i].exercise, said);
            }
            CHECK(memories_predict(e, source, answers[i].other, &rep) == VERDICT_OTHER_GUESS);
            CHECK(memories_predict(e, source, "", &rep) == VERDICT_OTHER_GUESS);
        }
    }
}

/* --- texts ------------------------------------------------------------------------ */

static void test_texts(void)
{
    int modes[MEM_MODE_COUNT] = {0};
    int total = 0;
    for (int c = 0; c < MEMORIES_CHAPTERS; c++) {
        const MemoryChapter *ch = memories_chapter(c);
        CHECK(memories_first(c) == total && ch->number == c + 1);
        total += ch->count;
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(ch->topic[lang]) && drawable(ch->sector[lang]) && drawable(ch->theory[lang]));
        }
    }
    CHECK(total == MEMORIES_EXERCISES);
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        const MemoryExercise *e = memories_at(i);
        const Mission *m = &e->mission;
        modes[e->mode]++;
        CHECK(memories_find(m->id) == i && strlen(m->id) < 32 && strncmp(m->id, "mem_", 4) == 0);
        CHECK((e->mode == MEM_OPTIMIZE) == ((e->max_requests > 0) != (e->max_steps > 0)));
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(m->title[lang]) && drawable(m->brief[lang]) && drawable(m->hint[lang]) && drawable(e->why[lang]));
        }
        CHECK(drawable(m->starter) && (m->starter_en == NULL || drawable(m->starter_en)));
    }
    for (int k = 0; k < MEM_MODE_COUNT; k++) {
        CHECK(modes[k] > 0);
    }
    char label[8];
    memories_label(memories_find("mem_four"), label, sizeof label);
    CHECK(strcmp(label, "04.03") == 0);
    memories_label(MEMORIES_EXERCISES - 1, label, sizeof label);
    CHECK(strcmp(label, "16.05") == 0);
}

/* --- save ------------------------------------------------------------------------- */

static void test_progress(void)
{
    char path[SAVE_PATH_BYTES], text[4096];
    CHECK(file_make_dir("ratos_test_saves") && saves_init("ratos_test_saves", "Antigo", save_file_name));
    saves_delete(0);
    CHECK(saves_create(0, "Arquivo", 1000));
    memories_forget();
    MemoryProgress *p = memories_progress();
    CHECK(memories_done(p) == 0 && memories_next(p, 0) == 1);

    memset(&rep, 0, sizeof rep);
    rep.heap_requests = 6;
    const int doubling = memories_find("mem_doubling");
    CHECK(memories_record(doubling, &rep) && !memories_record(doubling, &rep));
    rep.heap_requests = 9;
    memories_record(doubling, &rep);
    p->last = doubling;
    CHECK(memories_save());
    memories_forget();
    p = memories_progress();
    CHECK(p->entry[doubling].done && p->entry[doubling].best == 6 && p->last == doubling);
    CHECK(memories_done(p) == 1 && memories_done_in(p, memories_chapter_of(doubling)) == 1);

    /* a damaged record gives way to the one before it */
    CHECK(save_file_path("memorias.dat", path, sizeof path));
    CHECK(file_write(path, "#sealed\n# RatOS memories\nversion 1\ndone mem_four 1\nend 00000000\n"));
    memories_forget();
    CHECK(memories_progress()->entry[doubling].done && !memories_progress()->entry[memories_find("mem_four")].done);

    /* a record from a newer game is neither lost nor written over */
    CHECK(file_write_record(path, "# RatOS memories\nversion 99\nnew thing\n"));
    memories_forget();
    CHECK(memories_progress()->incompatible && !memories_save());
    CHECK(file_read(path, text, sizeof text) && strstr(text, "version 99\n") != NULL);

    /* a full record is read back whole, and deleting the save takes it */
    file_remove_all(path);
    memories_forget();
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        memories_record(i, &rep);
    }
    memories_forget();
    CHECK(memories_done(memories_progress()) == MEMORIES_EXERCISES && memories_next(memories_progress(), 3) == -1);
    saves_delete(0);
    CHECK(!file_exists(path));
    saves_close();
    memories_forget();
}

/* --- the heap's story ------------------------------------------------------------- */

static void test_ledger_of_a_run(void)
{
    static VmResult r;
    HeapEvent e[LEDGER_MAX];
    vm_run("int main(void) {\n int *v = malloc(8);\n char *c = malloc(3);\n free(v);\n c = realloc(c, 5);\n free(c);\n return 0; }", &r);
    CHECK(r.ok && r.heap_requests == 3 && r.last.heap_bytes == 0 && r.last.heap_blocks == 0);
    const int n = heap_ledger(&r, e, LEDGER_MAX);
    static const int want[][4] = {{2, 8, 1, 8}, {3, 3, 1, 11}, {4, -8, -1, 3}, {5, 2, 0, 5}, {6, -5, -1, 0}};
    CHECK(n == 5);
    for (int i = 0; i < n && i < 5; i++) {
        CHECK(e[i].line == want[i][0] && e[i].bytes == want[i][1] && e[i].blocks == want[i][2] && e[i].after == want[i][3]);
    }
    CHECK(heap_ledger(&r, e, 2) == 2);
    CHECK(heap_ledger_at(e, n, 0) == -1 && heap_ledger_at(e, n, e[0].step + 1) == 0 && heap_ledger_at(e, n, 200) == n - 1);
    CHECK(heap_ledger_jump(e, n, 0, 1) == e[0].step + 1 && heap_ledger_jump(e, n, e[0].step + 1, 1) == e[1].step + 1);
    CHECK(heap_ledger_jump(e, n, e[1].step + 1, -1) == e[0].step + 1 && heap_ledger_jump(e, n, 0, -1) == 0);
}

/* --- sandbox ---------------------------------------------------------------------- */

static void test_sandbox(void)
{
    Sandbox s;
    sandbox_reset(&s, SANDBOX_MALLOC);
    CHECK(sandbox_used(&s) == 0 && sandbox_largest(&s) == SANDBOX_BYTES && sandbox_fragmentation(&s) == 0);
    for (int i = 0; i < 4; i++) {
        CHECK(sandbox_alloc(&s, 256) == i);
    }
    CHECK(sandbox_alloc(&s, 64) == -1 && s.refused == 1 && sandbox_fragmentation(&s) == 0);
    /* 512 bytes free, but not together */
    CHECK(sandbox_free(&s, 0) && sandbox_free(&s, 1));
    CHECK(sandbox_used(&s) == 512 && sandbox_largest(&s) == 256 && sandbox_fragmentation(&s) == 50);
    CHECK(sandbox_alloc(&s, 512) == -1 && sandbox_alloc(&s, 64) == 0);
    CHECK(s.blocks[0].start == 0 && s.blocks[1].start == 256 && sandbox_block_at(&s, 63) == 0 && sandbox_block_at(&s, 64) == -1);
    CHECK(!sandbox_free(&s, 3) && !sandbox_free(&s, -1));

    sandbox_reset(&s, SANDBOX_ARENA);
    CHECK(sandbox_alloc(&s, 256) == 0 && sandbox_alloc(&s, 64) == 1 && s.blocks[1].start == 256);
    CHECK(!sandbox_free(&s, 0) && sandbox_used(&s) == 320 && sandbox_fragmentation(&s) == 0);
    for (int i = 0; i < 100; i++) {
        sandbox_alloc(&s, 1);
    }
    CHECK(s.count == SANDBOX_BLOCKS && sandbox_alloc(&s, 0) == -1);
}

static void test_sandbox_with_order(void)
{
    Sandbox s;
    sandbox_reset(&s, SANDBOX_STACK);
    CHECK(sandbox_alloc(&s, 256) == 0 && sandbox_alloc(&s, 100) == 1 && s.blocks[1].start == 256);
    CHECK(!sandbox_free(&s, 0) && sandbox_free(&s, 1) && sandbox_free(&s, 0) && sandbox_largest(&s) == SANDBOX_BYTES);
}

static void test_sandbox_with_sizes(void)
{
    Sandbox s;
    sandbox_reset(&s, SANDBOX_POOL);
    CHECK(sandbox_alloc(&s, 256) == -1 && sandbox_alloc(&s, 64) == 0 && sandbox_alloc(&s, 128) == 1);
    CHECK(s.blocks[1].start == 128 && sandbox_used(&s) == 256 && sandbox_wasted(&s) == 64);
    CHECK(sandbox_free(&s, 0) && sandbox_alloc(&s, 100) == 0 && s.blocks[0].start == 0);
    CHECK(sandbox_largest(&s) == 128 && sandbox_fragmentation(&s) == -1);

    sandbox_reset(&s, SANDBOX_BUDDY);
    CHECK(sandbox_alloc(&s, 64) == 0 && sandbox_alloc(&s, 256) == 1 && s.blocks[1].start == 256);
    CHECK(sandbox_alloc(&s, 100) == 1 && s.blocks[1].start == 128 && s.blocks[1].size == 128 && sandbox_wasted(&s) == 28);
    CHECK(sandbox_largest(&s) == 512); /* 576 are free */
    CHECK(sandbox_fragmentation(&s) == 100 - 512 * 100 / 576);
    CHECK(sandbox_alloc(&s, 512) == 3 && sandbox_largest(&s) == 64);

    sandbox_reset(&s, SANDBOX_CLASSES);
    CHECK(sandbox_alloc(&s, 64) == 0 && sandbox_alloc(&s, 100) == 1 && s.blocks[1].start == SANDBOX_PAGE);
    CHECK(sandbox_alloc(&s, 64) == 1 && s.blocks[1].start == 64); /* its page before an empty one */
    CHECK(sandbox_alloc(&s, 256) == 3 && sandbox_alloc(&s, 256) == 4 && sandbox_alloc(&s, 256) == -1);
    CHECK(sandbox_largest(&s) == 128 && sandbox_alloc(&s, 300) == -1);
    CHECK(sandbox_free(&s, 2) && sandbox_alloc(&s, 256) == 2); /* an emptied page changes class */
}

void test_memories(void)
{
    test_texts();
    test_attempts();
    test_broken_starters();
    test_other_starters();
    test_predictions();
    test_progress();
    test_ledger_of_a_run();
    test_sandbox();
    test_sandbox_with_order();
    test_sandbox_with_sizes();
}
