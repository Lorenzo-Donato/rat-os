#include "guide/topics.h"

#include <stdlib.h>
#include <string.h>

#include "memories/memories.h"

/* Ids separated by spaces. Rat Memories is listed by chapter, and a
 * chapter stands for all of its exercises. */
typedef struct {
    const char *page;
    const char *missions, *fields, *chapters, *problems, *memories;
} Topic;

static const Topic topics[] = {
    {"variaveis", .missions = "acordar racao tipos", .problems = "cp_sacks"},
    {"condicoes", .missions = "porta", .fields = "curva entrega", .chapters = "cap01 cap03", .problems = "cp_roman"},
    {"lacos", .missions = "ronda alarme", .fields = "dentes", .chapters = "cap02",
     .problems = "cp_stairs cp_collatz cp_mirror cp_powmod"},
    {"acumuladores", .missions = "maior soma_v", .problems = "cp_stock cp_kadane cp_prod_except cp_majority cp_missing"},
    {"desenhos", .missions = "escada piramide losango tela"},
    {"main", .missions = "saida"},
    {"funcoes", .missions = "area limita valor salas mdc losango senha", .fields = "caminho", .chapters = "cap02",
     .problems = "cp_puddles cp_queens cp_inversions"},
    {"vetores",
     .missions = "soma_v inverter buscar esteira ordenar grade transposta tela tamanho mapa_din bolha selecao encaixe salto "
                 "intercala pivo gavetas baldes degraus",
     .fields = "rota", .chapters = "cap04",
     .problems = "cp_two_sum cp_bsearch cp_move_zeros cp_water cp_robber cp_coins cp_lis cp_jump cp_unique_paths "
                 "cp_trap_rain cp_edit_dist cp_min_jump cp_knapsack cp_sieve cp_unique_sorted cp_josephus cp_lcs "
                 "cp_turned cp_spiral cp_shifts cp_three_zero cp_next_perm cp_halves cp_two_medians cp_inversions "
                 "cp_chain"},
    {"ponteiros", .missions = "endereco troca formas extremos ponteiro_v grita linhas", .fields = "radar", .chapters = "cap06", .memories = "3"},
    {"parametros", .missions = "valor troca formas extremos seta", .fields = "radar"},
    {"heap", .missions = "duplica zerado filtro mapa_din linhas pascal batismo cresce intercala", .memories = "4 5 6 7 8 9"},
    {"textos", .missions = "tamanho grita depois nomes batismo apelido recado cracha chamada comando", .fields = "bilhete",
     .problems = "cp_caesar"},
    {"ponteiro-duplo", .missions = "seta nomes linhas batismo cresce chamada comando", .fields = "bilhete"},
    {"structs", .missions = "ficha turma humor", .chapters = "cap07", .memories = "10"},
    {"threads", .missions = "turno metades cofre"},
    {"bits", .missions = "terminal portas habilidades frequencia colonia visitadas", .chapters = "cap09", .problems = "cp_single cp_hamming"},
    {"callbacks", .missions = "cada despacho maquina eventos cerebro oficio comparador lotes",
     .fields = "reflexos papeis", .chapters = "cap08"},
    {"dados", .missions = "colunas sistemas lotes", .memories = "15"},
    {"avancado", .missions = "quadrado generica carga termometro carta diario"},
    {"kernel", .missions = "celula escreve numero rola panico entrada relogio tecla paginas quadro kmalloc kfree prepara proxima edita separa executa mapeia traduz falta pedido carrega"},
    {"pilha", .missions = "pilha rede ilhas fila labirinto boot", .fields = "fio busca", .chapters = "cap05",
     .problems = "cp_parens cp_trap_rain cp_warmer cp_billboard cp_window_peak"},
    {"lista", .missions = "lista"},
    {"tabela", .missions = "tabela", .problems = "cp_two_sum cp_subarray_k cp_anagram cp_pairs cp_no_repeat"},
    {"arvore", .missions = "arvore triagem pesos estrela cabos"},
    {"padroes", .fields = "estados planos", .chapters = "cap08"},
    {"padroes2", .fields = "ordens alarme", .chapters = "cap09"},
    {"memorias-1", .memories = "1"},   {"memorias-2", .memories = "2"},   {"memorias-3", .memories = "3"},
    {"memorias-4", .memories = "4"},   {"memorias-5", .memories = "5"},   {"memorias-6", .memories = "6"},
    {"memorias-7", .memories = "7"},   {"memorias-8", .memories = "8"},   {"memorias-9", .memories = "9"},
    {"memorias-10", .memories = "10"}, {"memorias-11", .memories = "11"}, {"memorias-12", .memories = "12"},
    {"memorias-13", .memories = "13"}, {"memorias-14", .memories = "14"}, {"memorias-15", .memories = "15"},
    {"memorias-16", .memories = "16"},
};
_Static_assert(sizeof topics / sizeof topics[0] <= TOPICS_MOST, "TOPICS_MOST is too small");

int topic_count(void)
{
    return (int)(sizeof topics / sizeof topics[0]);
}

const char *topic_page(int topic)
{
    return topics[topic].page;
}

int topic_find(const char *page)
{
    for (int i = 0; i < topic_count(); i++) {
        if (strcmp(topics[i].page, page) == 0) {
            return i;
        }
    }
    return -1;
}

/* The next word of a list, cut to fit. False at the end. */
static bool next_word(const char **list, char *out, size_t size)
{
    const char *at = *list + strspn(*list, " ");
    const size_t len = strcspn(at, " ");
    const size_t kept = len < size ? len : size - 1;
    memcpy(out, at, kept);
    out[kept] = 0;
    *list = at + len;
    return len > 0;
}

static int add(Activity *out, int n, Activity a)
{
    if (n < TOPIC_ACTIVITIES_MOST && a.index >= 0) {
        out[n++] = a;
    }
    return n;
}

int topic_activities(int topic, Activity *out)
{
    const Topic *t = &topics[topic];
    const char *lists[ACTIVITY_KINDS] = {
        [ACTIVITY_MISSION] = t->missions, [ACTIVITY_FIELD] = t->fields,       [ACTIVITY_CHAPTER] = t->chapters,
        [ACTIVITY_PROBLEM] = t->problems, [ACTIVITY_EXERCISE] = t->memories,
    };
    int n = 0;
    for (int k = 0; k < ACTIVITY_KINDS; k++) {
        const ActivityKind kind = (ActivityKind)k;
        char word[32];
        while (lists[k] != NULL && next_word(&lists[k], word, sizeof word)) {
            if (kind != ACTIVITY_EXERCISE) {
                n = add(out, n, (Activity){kind, activity_find(kind, word)});
                continue;
            }
            const int chapter = atoi(word) - 1;
            for (int i = 0; i < memories_chapter(chapter)->count; i++) {
                n = add(out, n, (Activity){kind, memories_first(chapter) + i});
            }
        }
    }
    return n;
}

bool topic_teaches(int topic, Activity a)
{
    Activity all[TOPIC_ACTIVITIES_MOST];
    const int n = topic_activities(topic, all);
    for (int i = 0; i < n; i++) {
        if (all[i].kind == a.kind && all[i].index == a.index) {
            return true;
        }
    }
    return false;
}
