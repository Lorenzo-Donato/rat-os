/* Chapter 14, Beyond malloc: the ideas of jemalloc, mimalloc and TLSF. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_beyond[MEMORIES_BEYOND] = {
    {
        .mode = MEM_LEARN,
        .why = {"Com classes, um bloco devolvido serve a qualquer pedido futuro da mesma classe, e quase não há "
                "busca. Aqui custou 29 bytes em 163. Serve bem a programas com muitos objetos pequenos. Num "
                "programa que aloca pouco, você dificilmente notaria a diferença.",
                "With classes, a block given back serves any future request of the same class, and there is almost "
                "no search. Here it cost 29 bytes in 163. It suits programs with many small objects. In a program "
                "that allocates little, you would hardly notice the difference."},
        .mission = {
            .id = "mem_by_class", .concept = CONCEPT_HEAP,
            .title = {"Cada tamanho no seu lugar", "Each size in its place"},
            .brief = {"jemalloc e mimalloc não guardam blocos de todos os tamanhos misturados: arredondam cada "
                      "pedido para uma classe, e cada classe tem as suas páginas. Isto é uma simulação da ideia, "
                      "não o código deles. Rode com F5 e avance com PgDn até o fim.",
                      "jemalloc and mimalloc do not keep blocks of every size mixed together: they round each "
                      "request to a class, and each class has its own pages. This is a simulation of the idea, not "
                      "their code. Run with F5 and step with PgDn to the end."},
            .hint = {"Compare pedido e entregue. Os pedidos de 40 e de 33 bytes caem na mesma classe.",
                     "Compare asked and given. The requests for 40 and 33 bytes fall into the same class."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int classes[4] = {16, 32, 48, 64};\n"
                       "static int blocos[4]; // quantos cada classe entregou\n"
                       "\n"
                       "int classe(int bytes)\n"
                       "{\n"
                       "    int c = 0;\n"
                       "    while (classes[c] < bytes) {\n"
                       "        c++;\n"
                       "    }\n"
                       "    return c;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int pedidos[5] = {10, 40, 33, 64, 16};\n"
                       "    int pedido = 0;\n"
                       "    int entregue = 0;\n"
                       "    for (int i = 0; i < 5; i++) {\n"
                       "        int c = classe(pedidos[i]);\n"
                       "        blocos[c]++;\n"
                       "        pedido += pedidos[i];\n"
                       "        entregue += classes[c];\n"
                       "    }\n"
                       "    printf(\"%d %d\\n\", pedido, entregue);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int classes[4] = {16, 32, 48, 64};\n"
                          "static int blocks[4]; // how many each class handed out\n"
                          "\n"
                          "int class_of(int bytes)\n"
                          "{\n"
                          "    int c = 0;\n"
                          "    while (classes[c] < bytes) {\n"
                          "        c++;\n"
                          "    }\n"
                          "    return c;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int requests[5] = {10, 40, 33, 64, 16};\n"
                          "    int asked = 0;\n"
                          "    int given = 0;\n"
                          "    for (int i = 0; i < 5; i++) {\n"
                          "        int c = class_of(requests[i]);\n"
                          "        blocks[c]++;\n"
                          "        asked += requests[i];\n"
                          "        given += classes[c];\n"
                          "    }\n"
                          "    printf(\"%d %d\\n\", asked, given);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Acima de 128 bytes, a sobra nunca chega a 20% do bloco, e poucas classes cobrem todos os tamanhos. "
                "Com potências de dois, ela chegaria perto da metade. Mais classes desperdiçam menos em cada bloco, "
                "mas espalham os objetos por mais páginas.",
                "Above 128 bytes, the leftover never reaches 20% of the block, and a few classes cover every size. "
                "With powers of two, it would come close to half. More classes waste less in each block, but spread "
                "the objects over more pages."},
        .mission = {
            .id = "mem_size_class", .concept = CONCEPT_HEAP,
            .title = {"Quatro por dobra", "Four per doubling"},
            .brief = {"Escreva classe(bytes), que devolve o tamanho entregue. Até 128, é o múltiplo de 16 seguinte. "
                      "Daí em diante, há quatro classes entre cada potência de dois e a próxima: 160, 192, 224, "
                      "256, depois 320, 384, 448, 512, e assim por diante. É o espaçamento do jemalloc, sem a "
                      "classe de 8 bytes que ele também tem.\n"
                      "100 → 112, 129 → 160, 257 → 320",
                      "Write classe(bytes), which returns the size handed out. Up to 128, it is the next multiple "
                      "of 16. From there on, there are four classes between each power of two and the next: 160, "
                      "192, 224, 256, then 320, 384, 448, 512, and so on. It is jemalloc's spacing, without the "
                      "8-byte class it also has.\n"
                      "100 → 112, 129 → 160, 257 → 320"},
            .hint = {"O passo começa em 16 e dobra enquanto bytes for maior que 8 passos. Depois é só arredondar "
                     "para cima, em múltiplos do passo.",
                     "The step starts at 16 and doubles while bytes is larger than 8 steps. After that, just round "
                     "up, in multiples of the step."},
            .starter = "#include \"classes.h\"\n"
                       "\n"
                       "int classe(int bytes)\n"
                       "{\n"
                       "    // descubra o passo e arredonde para cima\n"
                       "    return bytes;\n"
                       "}\n",
            .starter_en = "#include \"classes.h\"\n"
                          "\n"
                          "int classe(int bytes)\n"
                          "{\n"
                          "    // find the step and round up\n"
                          "    return bytes;\n"
                          "}\n",
            .function = "classe",
            TRIAL(class),
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Foram 18 operações e só 2 idas com trava. O estoque ajuda quando várias threads alocam sem parar. "
                "O custo são blocos parados em cada uma. Com uma thread só, ele ainda evita trabalho, mas o ganho "
                "principal, não disputar a trava, desaparece.",
                "There were 18 operations and only 2 trips with a lock. The stock helps when several threads "
                "allocate all the time. The cost is idle blocks in each one. With a single thread, it still saves "
                "work, but the main gain, not competing for the lock, disappears."},
        .mission = {
            .id = "mem_thread_cache", .concept = CONCEPT_HEAP,
            .title = {"Um estoque por thread", "A stock per thread"},
            .brief = {"Num programa com várias threads, a região comum precisa de trava. jemalloc guarda alguns "
                      "blocos em cada thread para ir pouco até ela. Neste modelo, o estoque busca 4 quando está "
                      "vazio e devolve 4 quando tem 8. Sem rodar: quantas idas à região comum houve, e quantos "
                      "blocos ficaram no estoque?",
                      "In a program with several threads, the shared region needs a lock. jemalloc keeps a few "
                      "blocks in each thread so as to go there seldom. In this model, the stock fetches 4 when it "
                      "is empty and returns 4 when it has 8. Without running it: how many trips to the shared "
                      "region were there, and how many blocks stayed in the stock?"},
            .hint = {"Anote o estoque depois de cada chamada. Só há ida quando ele está em 0, num pedido, ou em 8, "
                     "numa devolução.",
                     "Write down the stock after each call. There is a trip only when it is at 0, on a request, or "
                     "at 8, on a return."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int estoque = 0;\n"
                       "static int idas = 0;\n"
                       "\n"
                       "void pede(void)\n"
                       "{\n"
                       "    if (estoque == 0) {\n"
                       "        idas++; // busca 4 na região comum\n"
                       "        estoque = 4;\n"
                       "    }\n"
                       "    estoque--;\n"
                       "}\n"
                       "\n"
                       "void devolve(void)\n"
                       "{\n"
                       "    if (estoque == 8) {\n"
                       "        idas++; // devolve 4 de uma vez\n"
                       "        estoque -= 4;\n"
                       "    }\n"
                       "    estoque++;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    for (int i = 0; i < 6; i++) {\n"
                       "        pede();\n"
                       "    }\n"
                       "    for (int i = 0; i < 6; i++) {\n"
                       "        devolve();\n"
                       "    }\n"
                       "    for (int i = 0; i < 6; i++) {\n"
                       "        pede();\n"
                       "    }\n"
                       "    printf(\"%d %d\\n\", idas, estoque);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int stock = 0;\n"
                          "static int trips = 0;\n"
                          "\n"
                          "void take(void)\n"
                          "{\n"
                          "    if (stock == 0) {\n"
                          "        trips++; // fetches 4 from the shared region\n"
                          "        stock = 4;\n"
                          "    }\n"
                          "    stock--;\n"
                          "}\n"
                          "\n"
                          "void give_back(void)\n"
                          "{\n"
                          "    if (stock == 8) {\n"
                          "        trips++; // returns 4 at once\n"
                          "        stock -= 4;\n"
                          "    }\n"
                          "    stock++;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    for (int i = 0; i < 6; i++) {\n"
                          "        take();\n"
                          "    }\n"
                          "    for (int i = 0; i < 6; i++) {\n"
                          "        give_back();\n"
                          "    }\n"
                          "    for (int i = 0; i < 6; i++) {\n"
                          "        take();\n"
                          "    }\n"
                          "    printf(\"%d %d\\n\", trips, stock);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"A dona usa a sua lista sem trava, e só junta a outra de vez em quando, com uma troca atômica. "
                "Serve a programas em que uma thread aloca e outra libera. Aqui tudo roda numa thread só: num "
                "programa real, mexer em remotas sem operação atômica seria uma corrida de dados.",
                "The owner uses its list without a lock, and only collects the other one now and then, with an "
                "atomic exchange. It suits programs where one thread allocates and another frees. Here everything "
                "runs in a single thread: in a real program, touching remotas without an atomic operation would be "
                "a data race."},
        .mission = {
            .id = "mem_remote", .concept = CONCEPT_HEAP,
            .title = {"Devolvido por outra thread", "Freed by another thread"},
            .brief = {"No mimalloc, cada página pertence a uma thread. Quem é de fora devolve numa lista à parte, "
                      "para não atrapalhar a dona. Este modelo tem uma página de 4 blocos: 0 pede, 1 é a dona "
                      "devolvendo, e 2, outra thread. Ele mostra 1 se o pedido foi atendido e 0 se foi recusado. Há "
                      "recusas com blocos livres.\n"
                      "Entrada 6 0 0 0 0 2 0 → 1 1 1 1 1",
                      "In mimalloc, each page belongs to a thread. Outsiders give back into a separate list, so as "
                      "not to disturb the owner. This model has a page of 4 blocks: 0 asks, 1 is the owner giving "
                      "back, and 2, another thread. It prints 1 if the request was served and 0 if it was refused. "
                      "Some are refused while blocks are free.\n"
                      "Input 6 0 0 0 0 2 0 → 1 1 1 1 1"},
            .hint = {"Quando livres chega a zero, ainda pode haver blocos em remotas. Traga todos de uma vez antes "
                     "de recusar.",
                     "When livres reaches zero, there may still be blocks in remotas. Bring them all over at once "
                     "before refusing."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int livres = 4;   // só a dona da página mexe\n"
                       "static int remotas = 0;  // devolvidos por outras threads\n"
                       "static int usados = 0;\n"
                       "\n"
                       "int pede(void)\n"
                       "{\n"
                       "    if (livres == 0) {\n"
                       "        return 0;\n"
                       "    }\n"
                       "    livres--;\n"
                       "    usados++;\n"
                       "    return 1;\n"
                       "}\n"
                       "\n"
                       "void devolve(int outra_thread)\n"
                       "{\n"
                       "    if (usados == 0) {\n"
                       "        return;\n"
                       "    }\n"
                       "    usados--;\n"
                       "    if (outra_thread) {\n"
                       "        remotas++;\n"
                       "    } else {\n"
                       "        livres++;\n"
                       "    }\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        int x = ler();\n"
                       "        if (x == 0) {\n"
                       "            printf(\"%d \", pede());\n"
                       "        } else {\n"
                       "            devolve(x == 2);\n"
                       "        }\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int livres = 4;   // only the page's owner touches it\n"
                          "static int remotas = 0;  // given back by other threads\n"
                          "static int used = 0;\n"
                          "\n"
                          "int take(void)\n"
                          "{\n"
                          "    if (livres == 0) {\n"
                          "        return 0;\n"
                          "    }\n"
                          "    livres--;\n"
                          "    used++;\n"
                          "    return 1;\n"
                          "}\n"
                          "\n"
                          "void give_back(int other_thread)\n"
                          "{\n"
                          "    if (used == 0) {\n"
                          "        return;\n"
                          "    }\n"
                          "    used--;\n"
                          "    if (other_thread) {\n"
                          "        remotas++;\n"
                          "    } else {\n"
                          "        livres++;\n"
                          "    }\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        int x = ler();\n"
                          "        if (x == 0) {\n"
                          "            printf(\"%d \", take());\n"
                          "        } else {\n"
                          "            give_back(x == 2);\n"
                          "        }\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_remote_make, .expect = trial_remote_expect,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"O pior caso do TLSF é conhecido e pequeno, tanto ao pedir quanto ao devolver. Isso importa em "
                "tempo real: áudio, robôs, controle. Em média, um alocador com estoque por thread pode ser mais "
                "rápido. A pergunta é se você precisa da média ou de um prazo.",
                "TLSF's worst case is known and small, both when asking and when giving back. That matters in real "
                "time: audio, robots, control. On average, an allocator with a stock per thread may be faster. The "
                "question is whether you need the average or a deadline."},
        .mission = {
            .id = "mem_tlsf", .concept = CONCEPT_HEAP,
            .title = {"Dois índices", "Two indexes"},
            .brief = {"O TLSF separa os blocos livres em listas por tamanho e acha a lista certa com contas, sem "
                      "busca. Escreva tlsf_indice(bytes, fl, sl): fl é o maior expoente com 2 elevado a fl até "
                      "bytes, e sl diz em qual das 4 fatias iguais, de 0 a 3, bytes cai entre essa potência e a "
                      "próxima. bytes é 16 ou mais.\n"
                      "460 está entre 256 e 512, em fatias de 64: fl 8, sl 3.",
                      "TLSF separates the free blocks into lists by size and finds the right list with sums, "
                      "without a search. Write tlsf_indice(bytes, fl, sl): fl is the largest exponent with 2 to the "
                      "fl up to bytes, and sl says in which of the 4 equal slices, from 0 to 3, bytes falls between "
                      "that power and the next. bytes is 16 or more.\n"
                      "460 lies between 256 and 512, in slices of 64: fl 8, sl 3."},
            .hint = {"Ache fl deslocando bytes para a direita até sobrar 1. As fatias são os dois bits seguintes: "
                     "(bytes >> (fl - 2)) & 3.",
                     "Find fl by shifting bytes right until 1 is left. The slices are the next two bits: (bytes >> "
                     "(fl - 2)) & 3."},
            .starter = "#include \"tlsf.h\"\n"
                       "\n"
                       "void tlsf_indice(int bytes, int *fl, int *sl)\n"
                       "{\n"
                       "    // 1. fl: a posição do bit mais alto\n"
                       "    // 2. sl: os dois bits logo abaixo dele\n"
                       "    *fl = 0;\n"
                       "    *sl = 0;\n"
                       "}\n",
            .starter_en = "#include \"tlsf.h\"\n"
                          "\n"
                          "void tlsf_indice(int bytes, int *fl, int *sl)\n"
                          "{\n"
                          "    // 1. fl: the position of the highest bit\n"
                          "    // 2. sl: the two bits right below it\n"
                          "    *fl = 0;\n"
                          "    *sl = 0;\n"
                          "}\n",
            .function = "tlsf_indice",
            TRIAL(tlsf),
        },
    },
    {
        .mode = MEM_OPTIMIZE,
        .max_steps = 260,
        .why = {"O custo já não depende de quais listas estão cheias, e é isso que dá ao TLSF o seu prazo fixo. "
                "Muitos processadores acham o primeiro bit com uma instrução. A RatVM conta passos, não ciclos: o "
                "ganho num computador real precisa ser medido nele.",
                "The cost no longer depends on which lists are full, and that is what gives TLSF its fixed "
                "deadline. Many processors find the first bit with one instruction. The RatVM counts steps, not "
                "cycles: the gain on a real computer must be measured there."},
        .mission = {
            .id = "mem_bitmap", .concept = CONCEPT_HEAP,
            .title = {"Um mapa de 32 listas", "A map of 32 lists"},
            .brief = {"O bit i de mapa diz se a lista i tem blocos livres. proxima(mapa, desde) devolve a primeira "
                      "lista com blocos a partir de desde, ou -1. Está certa, mas olha um bit de cada vez. Ache a "
                      "resposta descartando metade do mapa a cada pergunta.",
                      "Bit i of mapa says whether list i has free blocks. proxima(mapa, desde) returns the first "
                      "list with blocks from desde on, or -1. It is right, but looks at one bit at a time. Find the "
                      "answer by discarding half of the map with each question."},
            .hint = {"Apague os bits abaixo de desde: mapa = mapa >> desde << desde. Se os 16 bits de baixo (mapa & "
                     "0xFFFF) são zero, some 16 e desloque. Repita com 8, 4, 2 e 1.",
                     "Clear the bits below desde: mapa = mapa >> desde << desde. If the low 16 bits (mapa & 0xFFFF) "
                     "are zero, add 16 and shift. Repeat with 8, 4, 2 and 1."},
            .starter = "#include \"mapa.h\"\n"
                       "\n"
                       "int proxima(unsigned mapa, int desde)\n"
                       "{\n"
                       "    for (int i = desde; i < 32; i++) {\n"
                       "        if (mapa >> i & 1) {\n"
                       "            return i;\n"
                       "        }\n"
                       "    }\n"
                       "    return -1;\n"
                       "}\n",
            .function = "proxima",
            TRIAL(bitmap),
        },
    },
};
