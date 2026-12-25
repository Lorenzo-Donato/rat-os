#include <string.h>

#include "core/teaching_parts.h"

const Teaching *teaching_for(const Mission *m)
{
    const struct {
        const Teaching *list;
        size_t count;
    } parts[] = {
        {basic_teachings, BASIC_TEACHINGS},
        {function_teachings, FUNCTION_TEACHINGS},
        {pointer_teachings, POINTER_TEACHINGS},
        {structure_teachings, STRUCTURE_TEACHINGS},
        {index_teachings, INDEX_TEACHINGS},
        {algorithm_teachings, ALGORITHM_TEACHINGS},
        {bridge_teachings, BRIDGE_TEACHINGS},
        {memory_bridge_teachings, MEMORY_BRIDGE_TEACHINGS},
        {record_teachings, RECORD_TEACHINGS},
        {network_teachings, NETWORK_TEACHINGS},
        {sort_teachings, SORT_TEACHINGS},
        {pattern_teachings, PATTERN_TEACHINGS},
        {craft_teachings, CRAFT_TEACHINGS},
        {thread_teachings, THREAD_TEACHINGS},
        {bits_teachings, BITS_TEACHINGS},
        {fluent_teachings, FLUENT_TEACHINGS},
        {layout_teachings, LAYOUT_TEACHINGS},
        {callback_teachings, CALLBACK_TEACHINGS},
        {behavior_teachings, BEHAVIOR_TEACHINGS},
        {data_teachings, DATA_TEACHINGS},
        {passing_teachings, PASSING_TEACHINGS},
        {text_teachings, TEXT_TEACHINGS},
        {kernel_teachings, KERNEL_TEACHINGS},
        {device_teachings, DEVICE_TEACHINGS},
        {kmemory_teachings, KMEMORY_TEACHINGS},
        {ktask_teachings, KTASK_TEACHINGS},
        {kshell_teachings, KSHELL_TEACHINGS},
        {kpaging_teachings, KPAGING_TEACHINGS},
        {kboot_teachings, KBOOT_TEACHINGS},
    };
    for (size_t p = 0; p < sizeof parts / sizeof parts[0]; p++) {
        for (size_t i = 0; i < parts[p].count; i++) {
            if (strcmp(parts[p].list[i].id, m->id) == 0) {
                return &parts[p].list[i];
            }
        }
    }
    return NULL;
}

const Teaching *teaching_of(int mission)
{
    return teaching_for(mission_at(mission));
}

/* Recognizes how the player actually solved the mission using AST facts
 * and execution cost, so R-07 never ignores recursion or re-suggests the
 * exact technique already written. */
static bool is_id(const Teaching *t, const char *id)
{
    return t != NULL && strcmp(t->id, id) == 0;
}

const char *teaching_why(const Teaching *t, const Mission *m, const MissionReport *rep, Lang lang)
{
    if (t == NULL) return "";
    if (rep == NULL) return t->why[lang];
    const VmFacts *f = &rep->facts;
    int par = m != NULL ? m->par : 0;

    if (is_id(t, "mdc")) {
        if (f->recursive && f->modulos > 0) {
            return lang == LANG_EN
                ? "Recursive Euclid: each call shrinks (a, b) to (b, a % b) while keeping the same divisor, until the base case b == 0 returns a."
                : "Euclides recursivo: cada chamada encolhe (a, b) para (b, a % b) mantendo o mesmo divisor, até o caso-base b == 0 devolver a.";
        }
        if (f->recursive && f->modulos == 0) {
            return lang == LANG_EN
                ? "Recursive subtraction: subtracting the smaller from the larger preserves every common divisor until the numbers meet."
                : "Subtração recursiva: tirar o menor do maior preserva todo divisor comum até os números se encontrarem.";
        }
        if (f->loops > 0 && par > 0 && rep->steps > par * 2) {
            return lang == LANG_EN
                ? "Direct divisor search: testing candidates guarantees the largest divisor of both, though it takes more steps on larger pairs."
                : "Busca direta de divisores: testar candidatos garante achar o maior divisor comum, mas gasta mais passos em pares maiores.";
        }
        if (f->loops > 0 && f->modulos == 0) {
            return lang == LANG_EN
                ? "Iterative subtraction: reducing the larger by the smaller keeps the same GCD until b reaches 0 or both match."
                : "Euclides por subtração: diminuir o maior pelo menor mantém o mesmo mdc até chegarem ao divisor comum.";
        }
        return t->why[lang];
    }

    if (is_id(t, "limita") && f->ternaries > 0) {
        return lang == LANG_EN
            ? "Compact conditional expression: the ternary operator evaluates the lower bound, the upper bound, or keeps the value in one return."
            : "Expressão condicional direta: o ternário resolve o limite inferior, o superior e o meio num único return.";
    }

    if (is_id(t, "degraus") && !f->recursive && f->loops > 0) {
        return lang == LANG_EN
            ? "Bottom-up dynamic programming: your loop builds each step from the three before it, with no recursion stack at all."
            : "Programação dinâmica de baixo para cima: o laço constrói cada degrau a partir dos três anteriores, sem pilha de recursão.";
    }

    if (is_id(t, "arvore") && !f->recursive && f->loops > 0) {
        return lang == LANG_EN
            ? "Iterative traversal: your loop walks the tree explicitly without relying on recursive call frames."
            : "Percurso iterativo: o laço percorre a árvore sem depender da pilha de chamadas recursivas.";
    }

    if (t->loop && f->loops == 0 && f->recursive) {
        return tr(S_LS_NO_LOOP);
    }
    return t->why[lang];
}

/* Another way to the greatest common divisor than the one just written;
 * NULL for the usual advice. */
static const char *other_euclid(const VmFacts *f, const MissionReport *rep, int par, Lang lang)
{
    if (f->recursive && f->modulos > 0) {
        return lang == LANG_EN
            ? "Iterative Euclid: while (b != 0) { int r = a % b; a = b; b = r; } avoids call-stack depth and uses constant memory."
            : "Euclides iterativo: while (b != 0) { int r = a % b; a = b; b = r; } usa memória fixa, sem empilhar chamadas.";
    }
    if (f->loops > 0 && par > 0 && rep->steps > par * 2) {
        return lang == LANG_EN
            ? "Euclid's algorithm: replace (a, b) with (b, a % b) via a while loop or recursion mdc(b, a % b) to drop steps drastically."
            : "Algoritmo de Euclides: troque (a, b) por (b, a % b) com while ou recursão mdc(b, a % b) para cortar drasticamente os passos.";
    }
    if (f->modulos == 0) {
        return lang == LANG_EN
            ? "With remainder %: a % b skips many subtractions at once, either in a while loop or recursively with return mdc(b, a % b)."
            : "Com resto %: a % b pula várias subtrações de uma vez, tanto com while quanto na recursão return mdc(b, a % b).";
    }
    /* Iterative Euclid with % -> suggest recursion (the default updated t->other) */
    return NULL;
}

/* A mission, what the program just passed did, and another way to try. */
typedef struct {
    const char *id;
    bool (*wrote)(const VmFacts *f);
    const char *other[LANG_COUNT];
} OtherWay;

static bool many_variables(const VmFacts *f) { return f->variables >= 3; }
static bool looped(const VmFacts *f) { return f->loops > 0; }
static bool only_while(const VmFacts *f) { return f->whiles > 0 && f->fors == 0; }
static bool only_recursion(const VmFacts *f) { return f->recursive && f->loops == 0; }
static bool read_once(const VmFacts *f) { return f->ler_calls == 1; }
static bool used_array(const VmFacts *f) { return f->arrays > 0; }
static bool used_ternary(const VmFacts *f) { return f->ternaries > 0; }
static bool recursed(const VmFacts *f) { return f->recursive; }
static bool no_variables(const VmFacts *f) { return f->variables == 0; }
static bool used_calloc(const VmFacts *f) { return f->uses_calloc; }
static bool only_loops(const VmFacts *f) { return !f->recursive && f->loops > 0; }

static const OtherWay other_ways[] = {
    {"acordar", many_variables,
     {"Mais direto: uma só variável int ratos = 2 * 2; deixa o código enxuto quando a conta já é clara.",
      "More direct: one variable int ratos = 2 * 2; keeps the code short when the formula is already clear."}},
    {"racao", looped,
     {"Três variáveis nomeadas (a, b, c): quando são só três depósitos, dar nome a cada leitura deixa a fórmula imediata.",
      "Three named variables (a, b, c): for a fixed count of three depots, naming each reading makes the formula obvious at a glance."}},
    {"ronda", only_while,
     {"Com for (int i = 0; i < n; i++): preserva o valor de n caso você precise da quantidade original depois.",
      "With for (int i = 0; i < n; i++): keeps n intact in case you need the original count afterwards."}},
    {"ronda", only_recursion,
     {"Com laço: for (int i = 0; i < n; i++) soma += ler(); usa pilha constante para qualquer n.",
      "With a loop: for (int i = 0; i < n; i++) soma += ler(); runs in constant stack space for any n."}},
    {"alarme", read_once,
     {"Dois ler() separados (um antes do while e outro no fim): evita atribuição dentro da condição e separa leitura de teste.",
      "Two separate ler() calls (one before the while, one at the end): avoids assignment inside the condition, which some teams prefer."}},
    {"maior", used_array,
     {"Sem vetor: guarde só o maior até agora numa única variável int. Gasta memória fixa O(1) mesmo com milhões de leituras.",
      "Without an array: keep only the best value so far in one int. That uses O(1) memory even for millions of readings."}},
    {"limita", used_ternary,
     {"Com if e return separados: cada limite fica numa linha explícita, facilitando leitura e depuração passo a passo.",
      "Guard clauses with if/return: each bound gets its own clear line, making edge cases effortless to read and debug."}},
    {"salas", recursed,
     {"Com laço for: repita n vezes num contador, usando espaço de pilha fixo mesmo para milhares de salas.",
      "With a for loop: repeat n times with an accumulator, using constant stack space even for thousands of rooms."}},
    {"inverter", only_recursion,
     {"Com vetor: leia em v[0..n-1] e imprima de n - 1 até 0, evitando depender do tamanho da pilha de chamadas.",
      "With an array: read into v[0..n-1] and print backwards from n - 1 to 0, avoiding deep call stacks."}},
    {"troca", no_variables,
     {"Com variável auxiliar int t = *a: funciona mesmo se a e b forem o mesmo endereço e nunca sofre overflow.",
      "With a temporary int t = *a: works even if a and b point to the same address and never risks integer overflow."}},
    {"duplica", used_calloc,
     {"Com malloc(n * sizeof(int)): evita zerar antes a memória que você já vai preencher logo em seguida.",
      "With malloc(n * sizeof(int)): skips zeroing memory you are about to overwrite immediately."}},
    {"pilha", only_recursion,
     {"Com pilha explícita em vetor: empilhar e desempilhar com o índice topo evita estourar a pilha em entradas fundas.",
      "With an explicit array stack: pushing and popping by index topo avoids stack overflow on deeply nested inputs."}},
    {"arvore", only_loops,
     {"Por recursão: return 1 + maior(altura(n->esq), altura(n->dir)); traduz a definição de árvore em poucas linhas.",
      "Recursive height: return 1 + max(altura(n->esq), altura(n->dir)); expresses the tree definition in four lines."}},
    {"degraus", only_loops,
     {"Recursão com memoização (top-down): calcule caminhos(n) sob demanda e guarde cada resultado na tabela na primeira vez.",
      "Top-down recursion with memoization: keep a cache array and compute caminhos(n) on demand, storing each result once."}},
};

const char *teaching_other(const Teaching *t, const Mission *m, const MissionReport *rep, Lang lang)
{
    if (t == NULL) return "";
    if (rep == NULL) return t->other[lang];
    const VmFacts *f = &rep->facts;
    if (is_id(t, "mdc")) {
        const char *other = other_euclid(f, rep, m != NULL ? m->par : 0, lang);
        return other != NULL ? other : t->other[lang];
    }
    for (size_t i = 0; i < sizeof other_ways / sizeof other_ways[0]; i++) {
        if (is_id(t, other_ways[i].id) && other_ways[i].wrote(f)) return other_ways[i].other[lang];
    }
    return t->other[lang];
}

StrId concept_name(Concept c)
{
    static const StrId ids[CONCEPT_COUNT] = {
        S_CONCEPT_VARIABLES, S_CONCEPT_CONDITIONS, S_CONCEPT_LOOPS, S_CONCEPT_FUNCTIONS,
        S_CONCEPT_ARRAYS, S_CONCEPT_POINTERS, S_CONCEPT_HEAP, S_CONCEPT_STRUCTURES,
        S_CONCEPT_ALGORITHMS, S_CONCEPT_THREADS, S_CONCEPT_BITS, S_CONCEPT_CALLBACKS,
        S_CONCEPT_DATA,
    };
    return ids[c];
}
