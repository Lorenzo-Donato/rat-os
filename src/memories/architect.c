/* Chapter 16, The Architect: building an allocator. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_architect[MEMORIES_ARCHITECT] = {
    {
        .mode = MEM_BUILD,
        .why = {"É assim que free sabe o tamanho sem você dizer. Num computador de 64 bits, use blocos múltiplos de "
                "_Alignof(max_align_t), em geral 16, para que qualquer tipo possa morar neles.",
                "This is how free knows the size without being told. On a 64-bit computer, use blocks in multiples "
                "of _Alignof(max_align_t), usually 16, so that any type can live in them."},
        .mission = {
            .id = "mem_header", .concept = CONCEPT_HEAP,
            .title = {"Antes do ponteiro", "Before the pointer"},
            .brief = {"O seu malloc vai morar em heap, com um bloco depois do outro, e um Cabecalho de 8 bytes "
                      "antes de cada um. Escreva arredonda(bytes), o múltiplo de 8 seguinte; cabecalho(p), o "
                      "endereço do cabeçalho do bloco p; e vizinho(c), o do cabeçalho seguinte.\n"
                      "A prova monta blocos e mostra onde cada um termina.",
                      "Your malloc will live in heap, one block after another, with an 8-byte Cabecalho before "
                      "each. Write arredonda(bytes), the next multiple of 8; cabecalho(p), the address of the "
                      "header of block p; and vizinho(c), that of the next header.\n"
                      "The trial lays out blocks and prints where each one ends."},
            .hint = {"Some e subtraia em bytes, com char *: (Cabecalho *)((char *)p - sizeof(Cabecalho)). O vizinho "
                     "está depois do cabeçalho e de c->tamanho bytes.",
                     "Add and subtract in bytes, with char *: (Cabecalho *)((char *)p - sizeof(Cabecalho)). The "
                     "neighbor comes after the header and c->tamanho bytes."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"heap.h\"\n"
                       "\n"
                       "int arredonda(int bytes)\n"
                       "{\n"
                       "    return bytes;\n"
                       "}\n"
                       "\n"
                       "Cabecalho *cabecalho(void *p)\n"
                       "{\n"
                       "    return NULL;\n"
                       "}\n"
                       "\n"
                       "Cabecalho *vizinho(Cabecalho *c)\n"
                       "{\n"
                       "    return NULL;\n"
                       "}\n",
            .function = "arredonda",
            TRIAL(header),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Com menos de 16 bytes de sobra, não caberiam um cabeçalho e um bloco, então quem pediu leva o "
                "resto. Percorrer tudo é simples e serve a poucos blocos. Alocadores reais mantêm listas só dos "
                "livres, separadas por tamanho.",
                "With less than 16 bytes left, a header and a block would not fit, so whoever asked gets the rest. "
                "Walking through everything is simple and suits a few blocks. Real allocators keep lists of the "
                "free ones alone, separated by size."},
        .mission = {
            .id = "mem_my_malloc", .concept = CONCEPT_HEAP,
            .title = {"meu_malloc", "meu_malloc"},
            .brief = {"Escreva meu_malloc(bytes). Arredonde o pedido para um múltiplo de 8 e percorra os blocos "
                      "desde o começo de heap até o primeiro livre em que ele caiba. Se sobrarem 16 bytes ou mais, "
                      "corte: a sobra vira um bloco livre, com o seu cabeçalho. Se nenhum servir, devolva NULL.\n"
                      "A prova mostra em que byte cada bloco começa.",
                      "Write meu_malloc(bytes). Round the request to a multiple of 8 and walk the blocks from the "
                      "start of heap to the first free one it fits in. If 16 bytes or more are left over, cut: the "
                      "leftover becomes a free block, with its own header. If none will do, return NULL.\n"
                      "The trial prints the byte where each block starts."},
            .hint = {"O heap acaba no byte 256. Ao cortar, a sobra começa 8 + tamanho bytes depois do cabeçalho "
                     "atual e guarda sobra - 8 bytes. Devolva c + 1.",
                     "The heap ends at byte 256. When cutting, the leftover starts 8 + size bytes after the current "
                     "header and holds rest - 8 bytes. Return c + 1."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"heap.h\"\n"
                       "\n"
                       "void *meu_malloc(int bytes)\n"
                       "{\n"
                       "    // 1. arredonde para um múltiplo de 8\n"
                       "    // 2. ande de cabeçalho em cabeçalho até um bloco livre que sirva\n"
                       "    // 3. corte a sobra, marque como usado e devolva o endereço\n"
                       "    return NULL;\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include \"heap.h\"\n"
                          "\n"
                          "void *meu_malloc(int bytes)\n"
                          "{\n"
                          "    // 1. round to a multiple of 8\n"
                          "    // 2. go from header to header until a free block that will do\n"
                          "    // 3. cut the leftover, mark it as used and return the address\n"
                          "    return NULL;\n"
                          "}\n",
            .function = "meu_malloc",
            TRIAL(malloc),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Percorrer tudo a cada free é lento com muitos blocos. Guardar o tamanho também no fim de cada "
                "bloco permite olhar para trás num passo só. O dlmalloc e a glibc usam uma variação disso.",
                "Going through everything on each free is slow with many blocks. Keeping the size at the end of "
                "each block as well lets you look back in a single step. dlmalloc and glibc use a variation of "
                "this."},
        .mission = {
            .id = "mem_my_free", .concept = CONCEPT_HEAP,
            .title = {"meu_free", "meu_free"},
            .brief = {"Escreva meu_free(p). NULL não faz nada. Senão, marque o bloco como livre e junte blocos "
                      "livres vizinhos num só, dos dois lados. O bloco que some deixa também os 8 bytes do "
                      "cabeçalho dele.\n"
                      "A prova mostra a região depois de cada devolução: L é livre, U é em uso.",
                      "Write meu_free(p). NULL does nothing. Otherwise, mark the block as free and join free "
                      "neighbors into one, on both sides. The block that goes away also leaves the 8 bytes of its "
                      "header.\n"
                      "The trial prints the region after each return: L is free, U is in use."},
            .hint = {"Não dá para andar para trás. Percorra heap desde o começo: enquanto um bloco livre tiver um "
                     "vizinho livre, some 8 + o tamanho do vizinho ao dele.",
                     "You cannot walk backwards. Go through heap from the start: while a free block has a free "
                     "neighbor, add 8 + the neighbor's size to its own."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"heap.h\"\n"
                       "\n"
                       "void meu_free(void *p)\n"
                       "{\n"
                       "    // 1. ache o cabeçalho e marque como livre\n"
                       "    // 2. junte os vizinhos livres\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include \"heap.h\"\n"
                          "\n"
                          "void meu_free(void *p)\n"
                          "{\n"
                          "    // 1. find the header and mark it as free\n"
                          "    // 2. join the free neighbors\n"
                          "}\n",
            .function = "meu_free",
            TRIAL(free),
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Pedir, copiar, devolver, nessa ordem: assim uma recusa não estraga nada. É a promessa que o "
                "realloc do C faz. O custo é ter os dois blocos ao mesmo tempo. Um alocador real tenta antes "
                "crescer no lugar, tomando o vizinho livre.",
                "Ask, copy, give back, in that order: that way a refusal ruins nothing. It is the promise C's "
                "realloc makes. The cost is having both blocks at the same time. A real allocator first tries to "
                "grow in place, taking the free neighbor."},
        .mission = {
            .id = "mem_my_realloc", .concept = CONCEPT_HEAP,
            .title = {"A mudança recusada", "The refused move"},
            .brief = {"meu_realloc muda um bloco de tamanho usando meu_malloc e meu_free, que já funcionam. Quando "
                      "não há espaço para o novo bloco, ela devolve NULL, e quem chamou deveria continuar com o "
                      "antigo intacto. Não é o que acontece: a prova soma o conteúdo depois e acha outro número.",
                      "meu_realloc changes a block's size using meu_malloc and meu_free, which already work. When "
                      "there is no room for the new block, it returns NULL, and the caller should still have the "
                      "old one intact. That is not what happens: the trial adds up the contents afterwards and "
                      "finds another number."},
            .hint = {"Só devolva o bloco antigo depois de ter o novo e de copiar para ele. Copie o menor dos dois "
                     "tamanhos.",
                     "Only give the old block back after you have the new one and have copied into it. Copy the "
                     "smaller of the two sizes."},
            .starter = "#include <stdlib.h>\n"
                       "#include <string.h>\n"
                       "#include \"heap.h\"\n"
                       "\n"
                       "void *meu_realloc(void *p, int bytes)\n"
                       "{\n"
                       "    Cabecalho *antigo = (Cabecalho *)((char *)p - sizeof(Cabecalho));\n"
                       "    int copia = antigo->tamanho < bytes ? antigo->tamanho : bytes;\n"
                       "    meu_free(p);\n"
                       "    void *novo = meu_malloc(bytes);\n"
                       "    if (novo == NULL) {\n"
                       "        return NULL;\n"
                       "    }\n"
                       "    memcpy(novo, p, copia);\n"
                       "    return novo;\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include <string.h>\n"
                          "#include \"heap.h\"\n"
                          "\n"
                          "void *meu_realloc(void *p, int bytes)\n"
                          "{\n"
                          "    Cabecalho *old = (Cabecalho *)((char *)p - sizeof(Cabecalho));\n"
                          "    int count = old->tamanho < bytes ? old->tamanho : bytes;\n"
                          "    meu_free(p);\n"
                          "    void *fresh = meu_malloc(bytes);\n"
                          "    if (fresh == NULL) {\n"
                          "        return NULL;\n"
                          "    }\n"
                          "    memcpy(fresh, p, count);\n"
                          "    return fresh;\n"
                          "}\n",
            .function = "meu_realloc",
            TRIAL(realloc),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Você tem um alocador geral. Agora sabe o que perguntar antes de escolher um: quais tamanhos, quais "
                "vidas, quantas threads, qual prazo. O malloc do sistema responde bem à maioria dos programas. "
                "Troque-o quando uma medida mostrar que ele é o problema.",
                "You have a general allocator. Now you know what to ask before choosing one: which sizes, which "
                "lives, how many threads, which deadline. The system's malloc answers most programs well. Replace "
                "it when a measurement shows that it is the problem."},
        .mission = {
            .id = "mem_architect", .concept = CONCEPT_HEAP,
            .title = {"O seu alocador", "Your allocator"},
            .brief = {"Escreva meu_malloc e meu_free sobre os 256 bytes de heap, do jeito que quiser. A região "
                      "começa em zero. Haverá até 3 blocos vivos, de até 24 bytes, em endereços múltiplos de 4. "
                      "Depois de muitas trocas, todos voltam, e um pedido de 200 bytes precisa caber. Com ele vivo, "
                      "um de 100 deve receber NULL.\n"
                      "A prova confere se os blocos se misturam.",
                      "Write meu_malloc and meu_free over the 256 bytes of heap, however you like. The region "
                      "starts at zero. There will be up to 3 live blocks, of up to 24 bytes, at addresses that are "
                      "multiples of 4. After many swaps, all of them come back, and a request for 200 bytes must "
                      "fit. While it is alive, one for 100 must get NULL.\n"
                      "The trial checks whether the blocks get mixed up."},
            .hint = {"Junte o que você escreveu neste capítulo. Um cabeçalho com tamanho 0 no começo de heap diz "
                     "que é a primeira vez: é a hora de criar o bloco de 248 bytes livres.",
                     "Put together what you wrote in this chapter. A header with size 0 at the start of heap says "
                     "it is the first time: that is when to create the free block of 248 bytes."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"heap.h\"\n"
                       "\n"
                       "void *meu_malloc(int bytes)\n"
                       "{\n"
                       "    // na primeira vez, prepare a região\n"
                       "    return NULL;\n"
                       "}\n"
                       "\n"
                       "void meu_free(void *p)\n"
                       "{\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include \"heap.h\"\n"
                          "\n"
                          "void *meu_malloc(int bytes)\n"
                          "{\n"
                          "    // the first time, prepare the region\n"
                          "    return NULL;\n"
                          "}\n"
                          "\n"
                          "void meu_free(void *p)\n"
                          "{\n"
                          "}\n",
            .function = "meu_malloc",
            TRIAL(architect),
        },
    },
};
