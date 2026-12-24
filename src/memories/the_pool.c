/* Chapter 12, The Pool: Pool and Slab Allocators. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_pool[MEMORIES_POOL] = {
    {
        .mode = MEM_LEARN,
        .why = {"Pedir e devolver custam o mesmo com 4 ou com 4 mil vagas, e não sobra buraco pequeno demais entre "
                "elas. Serve para muitos objetos do mesmo tamanho que vão e voltam. Se os tamanhos variam, a vaga "
                "precisa ter o do maior, e o resto vira desperdício.",
                "Asking and giving back cost the same with 4 or 4 thousand slots, and no gap between them is too "
                "small to use. It suits many objects of the same size that come and go. If the sizes vary, a slot "
                "must be as large as the largest, and the rest is waste."},
        .mission = {
            .id = "mem_slots", .concept = CONCEPT_HEAP,
            .title = {"Vagas iguais", "Equal slots"},
            .brief = {"Um pool divide a região em vagas do mesmo tamanho. A vaga livre guarda, dentro dela, o "
                      "número da próxima livre: a lista não gasta memória extra. Rode com F5 e avance com PgDn até "
                      "o fim, olhando livre e vagas.",
                      "A pool divides the region into slots of the same size. A free slot holds, inside itself, the "
                      "number of the next free one: the list takes no extra memory. Run with F5 and step with PgDn "
                      "to the end, watching livre and vagas."},
            .hint = {"Pedir tira a primeira da lista, e devolver põe na frente. Nenhum dos dois tem laço.",
                     "Asking takes the first one off the list, and giving back puts it in front. Neither has a "
                     "loop."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "typedef union {\n"
                       "    int prox; // livre: a próxima vaga livre\n"
                       "    int vida; // em uso: os dados do rato\n"
                       "} Vaga;\n"
                       "\n"
                       "static Vaga vagas[4];\n"
                       "static int livre = 0;\n"
                       "\n"
                       "int pede(void)\n"
                       "{\n"
                       "    int v = livre;\n"
                       "    if (v != -1) {\n"
                       "        livre = vagas[v].prox;\n"
                       "    }\n"
                       "    return v;\n"
                       "}\n"
                       "\n"
                       "void devolve(int v)\n"
                       "{\n"
                       "    vagas[v].prox = livre;\n"
                       "    livre = v;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    for (int i = 0; i < 4; i++) {\n"
                       "        vagas[i].prox = i < 3 ? i + 1 : -1;\n"
                       "    }\n"
                       "    int a = pede();\n"
                       "    int b = pede();\n"
                       "    vagas[a].vida = 100;\n"
                       "    vagas[b].vida = 80;\n"
                       "    devolve(a);\n"
                       "    int c = pede(); // recebe a vaga que acabou de voltar\n"
                       "    vagas[c].vida = 60;\n"
                       "    printf(\"%d %d %d\\n\", a, b, c);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "typedef union {\n"
                          "    int prox; // free: the next free slot\n"
                          "    int vida; // in use: the rat's data\n"
                          "} Vaga;\n"
                          "\n"
                          "static Vaga vagas[4];\n"
                          "static int livre = 0;\n"
                          "\n"
                          "int take(void)\n"
                          "{\n"
                          "    int v = livre;\n"
                          "    if (v != -1) {\n"
                          "        livre = vagas[v].prox;\n"
                          "    }\n"
                          "    return v;\n"
                          "}\n"
                          "\n"
                          "void give_back(int v)\n"
                          "{\n"
                          "    vagas[v].prox = livre;\n"
                          "    livre = v;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    for (int i = 0; i < 4; i++) {\n"
                          "        vagas[i].prox = i < 3 ? i + 1 : -1;\n"
                          "    }\n"
                          "    int a = take();\n"
                          "    int b = take();\n"
                          "    vagas[a].vida = 100;\n"
                          "    vagas[b].vida = 80;\n"
                          "    give_back(a);\n"
                          "    int c = take(); // gets the slot that has just come back\n"
                          "    vagas[c].vida = 60;\n"
                          "    printf(\"%d %d %d\\n\", a, b, c);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"A lista livre funciona como uma pilha. Isso costuma ajudar: a vaga devolvida há pouco ainda pode "
                "estar no cache. Também é por isso que um ponteiro antigo logo passa a apontar para o objeto de "
                "outra pessoa.",
                "The free list works as a stack. That tends to help: a slot given back a moment ago may still be in "
                "the cache. It is also why an old pointer soon points at someone else's object."},
        .mission = {
            .id = "mem_last_in", .concept = CONCEPT_HEAP,
            .title = {"A última que voltou", "The last one back"},
            .brief = {"As quatro vagas foram pedidas, e três delas voltaram. Sem rodar: em que ordem elas são "
                      "entregues de novo?",
                      "The four slots were taken, and three of them came back. Without running it: in what order "
                      "are they handed out again?"},
            .hint = {"devolve põe a vaga na frente da lista. A última que voltou é a primeira a sair.",
                     "give_back puts the slot at the front of the list. The last one back is the first one out."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int prox[4] = {1, 2, 3, -1}; // a vaga livre depois desta\n"
                       "static int livre = 0;\n"
                       "\n"
                       "int pede(void)\n"
                       "{\n"
                       "    int vaga = livre;\n"
                       "    if (vaga != -1) {\n"
                       "        livre = prox[vaga];\n"
                       "    }\n"
                       "    return vaga;\n"
                       "}\n"
                       "\n"
                       "void devolve(int vaga)\n"
                       "{\n"
                       "    prox[vaga] = livre;\n"
                       "    livre = vaga;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    for (int i = 0; i < 4; i++) {\n"
                       "        pede();\n"
                       "    }\n"
                       "    devolve(0);\n"
                       "    devolve(2);\n"
                       "    devolve(1);\n"
                       "    int a = pede();\n"
                       "    int b = pede();\n"
                       "    int c = pede();\n"
                       "    printf(\"%d %d %d\\n\", a, b, c);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int prox[4] = {1, 2, 3, -1}; // the free slot after this one\n"
                          "static int livre = 0;\n"
                          "\n"
                          "int take(void)\n"
                          "{\n"
                          "    int slot = livre;\n"
                          "    if (slot != -1) {\n"
                          "        livre = prox[slot];\n"
                          "    }\n"
                          "    return slot;\n"
                          "}\n"
                          "\n"
                          "void give_back(int slot)\n"
                          "{\n"
                          "    prox[slot] = livre;\n"
                          "    livre = slot;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    for (int i = 0; i < 4; i++) {\n"
                          "        take();\n"
                          "    }\n"
                          "    give_back(0);\n"
                          "    give_back(2);\n"
                          "    give_back(1);\n"
                          "    int a = take();\n"
                          "    int b = take();\n"
                          "    int c = take();\n"
                          "    printf(\"%d %d %d\\n\", a, b, c);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Você tem um alocador de custo fixo em poucas linhas. Escolha o pool quando o tamanho é um só e o "
                "máximo é conhecido, como balas, ratos ou nós de uma lista. O máximo é também o seu limite: decida "
                "o que fazer quando ele chega.",
                "You have a fixed-cost allocator in a few lines. Choose a pool when there is one size and the "
                "maximum is known, such as bullets, rats or list nodes. The maximum is also its limit: decide what "
                "to do when it is reached."},
        .mission = {
            .id = "mem_pool", .concept = CONCEPT_HEAP,
            .title = {"Pool Allocator", "Pool Allocator"},
            .brief = {"Escreva pool_abre(p), que deixa as 8 vagas livres, pool_pede(p), que devolve o número de uma "
                      "vaga livre ou -1, e pool_devolve(p, vaga). O Pool tem prox, um número por vaga, e livre, a "
                      "primeira da lista.\n"
                      "Qualquer vaga livre serve. A prova confere que nenhuma tem dois donos.",
                      "Write pool_abre(p), which leaves the 8 slots free, pool_pede(p), which returns the number of "
                      "a free slot or -1, and pool_devolve(p, vaga). The Pool has prox, a number for each slot, and "
                      "livre, the first of the list.\n"
                      "Any free slot will do. The trial checks that none has two owners."},
            .hint = {"Ao abrir, prox[i] = i + 1, e a última recebe -1. Pedir: guarde livre e avance livre para "
                     "prox[livre]. Devolver: prox[vaga] = livre e livre = vaga.",
                     "When opening, prox[i] = i + 1, and the last one gets -1. Asking: keep livre and move livre to "
                     "prox[livre]. Giving back: prox[vaga] = livre and livre = vaga."},
            .starter = "#include \"pool.h\"\n"
                       "\n"
                       "void pool_abre(Pool *p)\n"
                       "{\n"
                       "    // ligue as 8 vagas numa lista\n"
                       "}\n"
                       "\n"
                       "int pool_pede(Pool *p)\n"
                       "{\n"
                       "    // tire a primeira da lista\n"
                       "    return -1;\n"
                       "}\n"
                       "\n"
                       "void pool_devolve(Pool *p, int vaga)\n"
                       "{\n"
                       "    // ponha a vaga de volta\n"
                       "}\n",
            .starter_en = "#include \"pool.h\"\n"
                          "\n"
                          "void pool_abre(Pool *p)\n"
                          "{\n"
                          "    // link the 8 slots into a list\n"
                          "}\n"
                          "\n"
                          "int pool_pede(Pool *p)\n"
                          "{\n"
                          "    // take the first one off the list\n"
                          "    return -1;\n"
                          "}\n"
                          "\n"
                          "void pool_devolve(Pool *p, int vaga)\n"
                          "{\n"
                          "    // put the slot back\n"
                          "}\n",
            .function = "pool_pede",
            TRIAL(pool),
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"É o free duplo do capítulo 08, agora sem ninguém para avisar: o pool é seu, e a RatVM só vê um "
                "vetor. Escolha um único lugar que devolve. Em testes, guarde um sinal de vaga livre e recuse a "
                "segunda devolução.",
                "It is chapter 08's double free, now with no one to warn you: the pool is yours, and the RatVM only "
                "sees an array. Choose a single place that gives slots back. In tests, keep a mark for free slots "
                "and refuse the second return."},
        .mission = {
            .id = "mem_pool_twice", .concept = CONCEPT_HEAP,
            .title = {"Dois ratos, uma vaga", "Two rats, one slot"},
            .brief = {"Um rato com 10 de vida leva dano. Depois nascem dois, com a vida que a entrada diz. Quando o "
                      "primeiro morre, os dois nascem na mesma vaga, e um apaga o outro. Faça cada vaga ter um dono "
                      "só.\n"
                      "Entrada 12 7 9 → 7 9",
                      "A rat with 10 health takes damage. Then two are born, with the health the input says. When "
                      "the first one dies, both are born in the same slot, and one erases the other. Make each slot "
                      "have a single owner.\n"
                      "Input 12 7 9 → 7 9"},
            .hint = {"Siga livre e prox no F4: a vaga foi devolvida duas vezes, e a lista passou a apontar para ela "
                     "mesma.",
                     "Follow livre and prox in F4: the slot was given back twice, and the list now points at "
                     "itself."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int prox[4] = {1, 2, 3, -1}; // a vaga livre depois desta\n"
                       "static int livre = 0;\n"
                       "\n"
                       "int pede(void)\n"
                       "{\n"
                       "    int vaga = livre;\n"
                       "    if (vaga != -1) {\n"
                       "        livre = prox[vaga];\n"
                       "    }\n"
                       "    return vaga;\n"
                       "}\n"
                       "\n"
                       "void devolve(int vaga)\n"
                       "{\n"
                       "    prox[vaga] = livre;\n"
                       "    livre = vaga;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    static int vida[4];\n"
                       "    int rato = pede();\n"
                       "    vida[rato] = 10 - ler();\n"
                       "    if (vida[rato] <= 0) {\n"
                       "        devolve(rato); // morreu no golpe\n"
                       "    }\n"
                       "    // fim do turno: recolhe quem morreu\n"
                       "    if (vida[rato] <= 0) {\n"
                       "        devolve(rato);\n"
                       "    }\n"
                       "    int a = pede();\n"
                       "    int b = pede();\n"
                       "    vida[a] = ler();\n"
                       "    vida[b] = ler();\n"
                       "    printf(\"%d %d\\n\", vida[a], vida[b]);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int prox[4] = {1, 2, 3, -1}; // the free slot after this one\n"
                          "static int livre = 0;\n"
                          "\n"
                          "int take(void)\n"
                          "{\n"
                          "    int slot = livre;\n"
                          "    if (slot != -1) {\n"
                          "        livre = prox[slot];\n"
                          "    }\n"
                          "    return slot;\n"
                          "}\n"
                          "\n"
                          "void give_back(int slot)\n"
                          "{\n"
                          "    prox[slot] = livre;\n"
                          "    livre = slot;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    static int health[4];\n"
                          "    int rat = take();\n"
                          "    health[rat] = 10 - ler();\n"
                          "    if (health[rat] <= 0) {\n"
                          "        give_back(rat); // died from the blow\n"
                          "    }\n"
                          "    // end of the turn: collects the dead\n"
                          "    if (health[rat] <= 0) {\n"
                          "        give_back(rat);\n"
                          "    }\n"
                          "    int a = take();\n"
                          "    int b = take();\n"
                          "    health[a] = ler();\n"
                          "    health[b] = ler();\n"
                          "    printf(\"%d %d\\n\", health[a], health[b]);\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_twice_make, .expect = trial_twice_expect,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Vagas pequenas gastam em controle, e as grandes, em sobra interna. O melhor tamanho depende dos "
                "pedidos, e não há um número bom para todo programa. Anote os tamanhos que o seu pede de verdade e "
                "faça esta conta com eles. Se há dois grupos bem diferentes, dois pools costumam gastar menos que "
                "um.",
                "Small slots spend on bookkeeping, and large ones, on internal waste. The best size depends on the "
                "requests, and no number is good for every program. Record the sizes yours really asks for and do "
                "this sum with them. If there are two very different groups, two pools usually spend less than one."},
        .mission = {
            .id = "mem_slot_size", .concept = CONCEPT_FUNCTIONS,
            .title = {"O tamanho da vaga", "The size of the slot"},
            .brief = {"Um pool entrega vagas de um só tamanho, e um pedido grande toma várias seguidas. Cada vaga "
                      "custa o seu tamanho mais 4 bytes de controle. Escreva custo(pedidos, n, vaga), o total de "
                      "bytes gastos com todos os pedidos, e melhor_vaga(pedidos, n, opcoes, m), a opção que gasta "
                      "menos. No empate, vale a que vem antes.\n"
                      "Para 10 e 20 com vagas de 16: 3 vagas, 60 bytes.",
                      "A pool hands out slots of a single size, and a large request takes several in a row. Each "
                      "slot costs its size plus 4 bytes of bookkeeping. Write custo(pedidos, n, vaga), the total "
                      "bytes spent on all the requests, and melhor_vaga(pedidos, n, opcoes, m), the option that "
                      "spends the least. On a tie, the earlier one counts.\n"
                      "For 10 and 20 with slots of 16: 3 slots, 60 bytes."},
            .hint = {"As vagas de um pedido são (bytes + vaga - 1) / vaga. melhor_vaga chama custo para cada opção "
                     "e guarda a menor.",
                     "The slots of a request are (bytes + vaga - 1) / vaga. melhor_vaga calls custo for each option "
                     "and keeps the lowest."},
            .starter = "#include \"vagas.h\"\n"
                       "\n"
                       "int custo(const int *pedidos, int n, int vaga)\n"
                       "{\n"
                       "    return 0;\n"
                       "}\n"
                       "\n"
                       "int melhor_vaga(const int *pedidos, int n, const int *opcoes, int m)\n"
                       "{\n"
                       "    return opcoes[0];\n"
                       "}\n",
            .function = "custo",
            TRIAL(slot_size),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Preencher primeiro as páginas mais baixas junta os objetos e deixa as outras vazias, prontas para "
                "voltar ao sistema. Um slab serve quando há vários tamanhos fixos e cada um cresce por páginas. "
                "Para um tamanho só e um máximo conhecido, o pool simples basta.",
                "Filling the lowest pages first keeps the objects together and leaves the others empty, ready to go "
                "back to the system. A slab suits several fixed sizes, each growing by pages. For a single size and "
                "a known maximum, the plain pool is enough."},
        .mission = {
            .id = "mem_slab", .concept = CONCEPT_HEAP,
            .title = {"Slab: um bit por vaga", "Slab: one bit per slot"},
            .brief = {"Este slab tem 3 páginas de 8 vagas, e cada página diz em 8 bits quais estão em uso. Escreva "
                      "slab_pede(s), que toma a primeira vaga livre da primeira página com espaço e devolve página "
                      "* 8 + vaga, ou -1, e slab_devolve(s, vaga).\n"
                      "A prova mostra as vagas e, no fim, quantas páginas estão vazias.",
                      "This slab has 3 pages of 8 slots, and each page says in 8 bits which ones are in use. Write "
                      "slab_pede(s), which takes the first free slot of the first page with room and returns page * "
                      "8 + slot, or -1, and slab_devolve(s, vaga).\n"
                      "The trial prints the slots and, at the end, how many pages are empty."},
            .hint = {"O bit v está ligado se s->usadas[p] >> v & 1. Ligue com |= 1u << v e desligue com &= ~(1u << "
                     "v).",
                     "Bit v is on if s->usadas[p] >> v & 1. Turn it on with |= 1u << v and off with &= ~(1u << v)."},
            .starter = "#include \"slab.h\"\n"
                       "\n"
                       "int slab_pede(Slab *s)\n"
                       "{\n"
                       "    // 1. ache a primeira página com um bit em zero\n"
                       "    // 2. ligue o bit e devolva o número da vaga\n"
                       "    return -1;\n"
                       "}\n"
                       "\n"
                       "void slab_devolve(Slab *s, int vaga)\n"
                       "{\n"
                       "    // desligue o bit da vaga\n"
                       "}\n",
            .starter_en = "#include \"slab.h\"\n"
                          "\n"
                          "int slab_pede(Slab *s)\n"
                          "{\n"
                          "    // 1. find the first page with a bit at zero\n"
                          "    // 2. turn the bit on and return the slot's number\n"
                          "    return -1;\n"
                          "}\n"
                          "\n"
                          "void slab_devolve(Slab *s, int vaga)\n"
                          "{\n"
                          "    // turn the slot's bit off\n"
                          "}\n",
            .function = "slab_pede",
            TRIAL(slab),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Por isso os alocadores alinham as suas páginas: no free, uma máscara leva do bloco às anotações da "
                "página, sem busca e sem cabeçalho em cada bloco. O mimalloc acha o começo do segmento assim. A "
                "máscara só vale para potências de dois, e arredondar os pedidos para elas pode quase dobrar o "
                "gasto. As classes do capítulo 14 suavizam isso.",
                "This is why allocators align their pages: on free, a mask goes from the block to the page's "
                "records, with no search and no header in each block. mimalloc finds the start of the segment this "
                "way. The mask only works for powers of two, and rounding requests up to them can almost double the "
                "spending. The classes of chapter 14 soften that."},
        .mission = {
            .id = "mem_keith", .concept = CONCEPT_FUNCTIONS,
            .title = {"O Alocador de Keith", "Keith's Allocator"},
            .brief = {"Keith não escreve cabeçalhos: tudo o que ele precisa saber está no endereço. As páginas têm "
                      "4096 bytes e começam em múltiplos de 4096, e as vagas têm tamanhos em potências de dois. "
                      "Escreva:\n"
                      "- potencia(bytes): a menor potência de dois em que o pedido cabe, e no mínimo 16.\n"
                      "- pagina(endereco): onde começa a página dele.\n"
                      "- vaga(endereco, tamanho): o número da vaga dentro da página, mesmo que o endereço seja do "
                      "meio dela.",
                      "Keith writes no headers: everything he needs to know is in the address. The pages have 4096 "
                      "bytes and start at multiples of 4096, and the slots have sizes in powers of two. Write:\n"
                      "- potencia(bytes): the smallest power of two the request fits in, and at least 16.\n"
                      "- pagina(endereco): where its page starts.\n"
                      "- vaga(endereco, tamanho): the number of the slot within the page, even if the address is in "
                      "the middle of it."},
            .hint = {"4096 - 1 tem os 12 bits de baixo ligados. endereco & ~4095 apaga a posição dentro da página, "
                     "e endereco & 4095 fica só com ela.",
                     "4096 - 1 has the 12 lower bits on. endereco & ~4095 erases the position within the page, and "
                     "endereco & 4095 keeps only that."},
            .starter = "#include \"keith.h\"\n"
                       "\n"
                       "int potencia(int bytes)\n"
                       "{\n"
                       "    return 16;\n"
                       "}\n"
                       "\n"
                       "int pagina(int endereco)\n"
                       "{\n"
                       "    return 0;\n"
                       "}\n"
                       "\n"
                       "int vaga(int endereco, int tamanho)\n"
                       "{\n"
                       "    return 0;\n"
                       "}\n",
            .function = "potencia",
            TRIAL(keith),
        },
    },
};
