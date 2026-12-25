#include "guide/topics.h"

#include <stdlib.h>
#include <string.h>

#include "memories/memories.h"

/* Ids separated by spaces. Rat Memories is listed by chapter, and a
 * chapter stands for all of its exercises. */
typedef struct {
    const char *page;
    const char *needs;    /* pages whose idea this one builds on: the graph of prerequisites */
    const char *missions, *fields, *chapters, *problems, *memories;
} Topic;

static const Topic topics[] = {
    {"variaveis", .missions = "acordar racao tipos", .problems = "cp_sacks"},
    {"condicoes", .needs = "variaveis", .missions = "porta", .fields = "curva entrega migalhas forte vigia folego remessa rodadas",
     .chapters = "cap01 cap03", .problems = "cp_roman"},
    {"lacos", .needs = "condicoes", .missions = "ronda alarme", .fields = "dentes", .chapters = "cap02",
     .problems = "cp_stairs cp_collatz cp_mirror cp_powmod"},
    {"acumuladores", .needs = "lacos", .missions = "maior soma_v", .problems = "cp_stock cp_kadane cp_prod_except cp_majority cp_missing"},
    {"desenhos", .needs = "lacos", .missions = "escada piramide losango tela"},
    {"main", .needs = "funcoes", .missions = "saida"},
    {"funcoes", .needs = "variaveis", .missions = "area limita valor salas mdc losango senha", .fields = "passo caminho achados", .chapters = "cap02",
     .problems = "cp_puddles cp_queens cp_inversions"},
    {"vetores", .needs = "lacos funcoes",
     .missions = "soma_v inverter buscar esteira ordenar grade transposta tela tamanho mapa_din bolha selecao encaixe salto "
                 "intercala pivo gavetas baldes degraus",
     .fields = "rota desvio", .chapters = "cap04",
     .problems = "cp_two_sum cp_bsearch cp_move_zeros cp_water cp_robber cp_coins cp_lis cp_jump cp_unique_paths "
                 "cp_trap_rain cp_edit_dist cp_min_jump cp_knapsack cp_sieve cp_unique_sorted cp_josephus cp_lcs "
                 "cp_turned cp_spiral cp_shifts cp_three_zero cp_next_perm cp_halves cp_two_medians cp_inversions "
                 "cp_chain"},
    {"ponteiros", .needs = "vetores funcoes", .missions = "endereco troca formas extremos ponteiro_v grita linhas", .fields = "radar", .chapters = "cap06", .memories = "3"},
    {"parametros", .needs = "funcoes", .missions = "valor troca formas extremos seta", .fields = "radar"},
    {"heap", .needs = "ponteiros", .missions = "duplica zerado filtro mapa_din linhas pascal batismo cresce intercala", .memories = "4 5 6 7 8 9"},
    {"textos", .needs = "vetores", .missions = "tamanho grita depois nomes batismo apelido recado cracha chamada comando", .fields = "bilhete",
     .problems = "cp_caesar"},
    {"ponteiro-duplo", .needs = "ponteiros textos", .missions = "seta nomes linhas batismo cresce chamada comando", .fields = "bilhete"},
    {"structs", .needs = "ponteiros", .missions = "ficha turma humor", .chapters = "cap07", .memories = "10"},
    {"threads", .needs = "ponteiros", .missions = "turno metades cofre"},
    {"bits", .needs = "lacos funcoes", .missions = "terminal portas habilidades frequencia colonia visitadas", .chapters = "cap09", .problems = "cp_single cp_hamming"},
    {"callbacks", .needs = "funcoes ponteiros", .missions = "cada despacho maquina eventos cerebro oficio comparador lotes",
     .fields = "reflexos papeis", .chapters = "cap08 cap10"},
    {"dados", .needs = "structs vetores", .missions = "colunas sistemas lotes", .memories = "15"},
    {"avancado", .needs = "funcoes", .missions = "quadrado generica carga termometro carta diario"},
    {"kernel", .needs = "ponteiros bits structs", .missions = "celula escreve numero rola panico entrada relogio tecla paginas quadro kmalloc kfree prepara proxima edita separa executa mapeia traduz falta pedido carrega"},
    {"pilha", .needs = "vetores", .missions = "pilha rede ilhas fila labirinto boot", .fields = "fio busca", .chapters = "cap05",
     .problems = "cp_parens cp_trap_rain cp_warmer cp_billboard cp_window_peak"},
    {"lista", .needs = "structs heap", .missions = "lista"},
    {"tabela", .needs = "vetores", .missions = "tabela", .problems = "cp_two_sum cp_subarray_k cp_anagram cp_pairs cp_no_repeat"},
    {"arvore", .needs = "vetores ponteiros", .missions = "arvore triagem pesos estrela cabos"},
    {"padroes", .needs = "funcoes vetores", .fields = "estados planos", .chapters = "cap08"},
    {"padroes2", .needs = "vetores", .fields = "ordens alarme", .chapters = "cap09"},
    {"memorias-1", .memories = "1"},   {"memorias-2", .needs = "memorias-1", .memories = "2"},   {"memorias-3", .needs = "memorias-2", .memories = "3"},
    {"memorias-4", .needs = "memorias-3", .memories = "4"},   {"memorias-5", .needs = "memorias-4", .memories = "5"},   {"memorias-6", .needs = "memorias-5", .memories = "6"},
    {"memorias-7", .needs = "memorias-6", .memories = "7"},   {"memorias-8", .needs = "memorias-7", .memories = "8"},   {"memorias-9", .needs = "memorias-8", .memories = "9"},
    {"memorias-10", .needs = "memorias-9", .memories = "10"}, {"memorias-11", .needs = "memorias-10", .memories = "11"}, {"memorias-12", .needs = "memorias-11", .memories = "12"},
    {"memorias-13", .needs = "memorias-12", .memories = "13"}, {"memorias-14", .needs = "memorias-13", .memories = "14"}, {"memorias-15", .needs = "memorias-14", .memories = "15"},
    {"memorias-16", .needs = "memorias-15", .memories = "16"},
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

const char *topic_page_of(Activity a)
{
    for (int i = 0; i < topic_count(); i++) {
        if (topic_teaches(i, a)) {
            return topics[i].page;
        }
    }
    return NULL;
}

/* Where a page holds more than one idea, the mission that trains the one an
 * activity uses. */
static int closest_mission(Activity a)
{
    static const struct {
        ActivityKind kind;
        const char *id, *mission;
    } closest[] = {
        {ACTIVITY_FIELD, "busca", "fila"},
        {ACTIVITY_CHAPTER, "cap05", "fila"},
        {ACTIVITY_PROBLEM, "cp_window_peak", "fila"},
    };
    for (size_t i = 0; i < sizeof closest / sizeof closest[0]; i++) {
        if (closest[i].kind == a.kind && strcmp(closest[i].id, activity_id(a)) == 0) {
            return activity_find(ACTIVITY_MISSION, closest[i].mission);
        }
    }
    return -1;
}

int topic_practice(const char *page, Activity a)
{
    Activity all[TOPIC_ACTIVITIES_MOST];
    const int close = closest_mission(a);
    if (close >= 0 && !activity_done((Activity){ACTIVITY_MISSION, close})) {
        return close;
    }
    const int topic = topic_find(page);
    const int n = topic >= 0 ? topic_activities(topic, all) : 0;
    int first = -1;
    for (int i = 0; i < n && all[i].kind == ACTIVITY_MISSION; i++) {
        if (!activity_done(all[i])) {
            return all[i].index;
        }
        first = first >= 0 ? first : all[i].index;
    }
    return first;
}

int topic_needs(const char *page, const char *out[TOPIC_NEEDS_MOST])
{
    const int topic = topic_find(page);
    const char *list = topic >= 0 ? topics[topic].needs : NULL;
    char word[32];
    int n = 0;
    while (list != NULL && n < TOPIC_NEEDS_MOST && next_word(&list, word, sizeof word)) {
        const int need = topic_find(word);
        if (need >= 0) {
            out[n++] = topics[need].page;
        }
    }
    return n;
}
