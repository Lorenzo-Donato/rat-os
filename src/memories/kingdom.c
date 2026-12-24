/* Chapter 13, Memory Kingdom: Stack, Free List and Buddy Allocators. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_kingdom[MEMORIES_KINGDOM] = {
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"A pilha devolve um pedaço de cada vez, o que a arena não faz, e continua sem busca. Em troca, "
                "exige a ordem inversa. Combina com etapas dentro de etapas: abrir, usar, fechar. Se a ordem das "
                "devoluções é livre, você precisa de outro alocador.",
                "A stack gives back one piece at a time, which the arena does not do, and still has no search. In "
                "exchange, it demands reverse order. It suits stages within stages: open, use, close. If the "
                "returns come in any order, you need another allocator."},
        .mission = {
            .id = "mem_stack_order", .concept = CONCEPT_HEAP,
            .title = {"Só o de cima", "Only the top one"},
            .brief = {"Um alocador de pilha só aceita de volta o último pedaço. devolve responde 1 se aceitou e 0 "
                      "se recusou. Sem rodar: o que o programa mostra?",
                      "A stack allocator only takes back the last piece. give_back answers 1 if it accepted and 0 "
                      "if it refused. Without running it: what does the program print?"},
            .hint = {"Compare onde o pedaço termina com topo antes de cada devolução.",
                     "Compare where the piece ends with topo before each return."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int topo = 0;\n"
                       "\n"
                       "int pede(int bytes)\n"
                       "{\n"
                       "    int inicio = topo;\n"
                       "    topo += bytes;\n"
                       "    return inicio;\n"
                       "}\n"
                       "\n"
                       "int devolve(int inicio, int bytes)\n"
                       "{\n"
                       "    if (inicio + bytes != topo) {\n"
                       "        return 0; // não é o último\n"
                       "    }\n"
                       "    topo = inicio;\n"
                       "    return 1;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int a = pede(16);\n"
                       "    int b = pede(32);\n"
                       "    int c = pede(8);\n"
                       "    printf(\"%d \", devolve(b, 32));\n"
                       "    printf(\"%d \", devolve(c, 8));\n"
                       "    printf(\"%d \", devolve(b, 32));\n"
                       "    printf(\"%d\\n\", topo - a);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int topo = 0;\n"
                          "\n"
                          "int take(int bytes)\n"
                          "{\n"
                          "    int start = topo;\n"
                          "    topo += bytes;\n"
                          "    return start;\n"
                          "}\n"
                          "\n"
                          "int give_back(int start, int bytes)\n"
                          "{\n"
                          "    if (start + bytes != topo) {\n"
                          "        return 0; // not the last one\n"
                          "    }\n"
                          "    topo = start;\n"
                          "    return 1;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int a = take(16);\n"
                          "    int b = take(32);\n"
                          "    int c = take(8);\n"
                          "    printf(\"%d \", give_back(b, 32));\n"
                          "    printf(\"%d \", give_back(c, 8));\n"
                          "    printf(\"%d \", give_back(b, 32));\n"
                          "    printf(\"%d\\n\", topo - a);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"O cabeçalho é o truque de quase todo alocador geral: alguns bytes antes do seu ponteiro contam o "
                "que free precisa saber. Ele custa espaço em cada pedaço, e quem escreve antes do começo do bloco o "
                "estraga.",
                "The header is the trick of almost every general allocator: a few bytes before your pointer tell "
                "free what it needs to know. It costs space in each piece, and whoever writes before the start of "
                "the block ruins it."},
        .mission = {
            .id = "mem_stack_alloc", .concept = CONCEPT_HEAP,
            .title = {"Stack Allocator", "Stack Allocator"},
            .brief = {"Escreva pilha_pede(p, n) e pilha_devolve(p). Cada pedaço de n casas ocupa n + 1: a primeira "
                      "é o cabeçalho, que guarda o valor anterior de ultimo. Assim, devolver não precisa saber o "
                      "tamanho. Se não couber nas 64 casas, devolva NULL sem mudar nada. Com a pilha vazia, "
                      "pilha_devolve não faz nada.\n"
                      "A prova mostra topo a cada passo.",
                      "Write pilha_pede(p, n) and pilha_devolve(p). Each piece of n cells takes n + 1: the first is "
                      "the header, which keeps the previous value of ultimo. That way, giving back needs no size. "
                      "If it does not fit in the 64 cells, return NULL and change nothing. With an empty stack, "
                      "pilha_devolve does nothing.\n"
                      "The trial prints topo at each step."},
            .hint = {"Pedir: dados[topo] = ultimo; ultimo = topo; topo += n + 1; o endereço é o da casa depois do "
                     "cabeçalho. Devolver: topo = ultimo; ultimo = dados[ultimo].",
                     "Asking: dados[topo] = ultimo; ultimo = topo; topo += n + 1; the address is the cell after the "
                     "header. Giving back: topo = ultimo; ultimo = dados[ultimo]."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"pilha.h\"\n"
                       "\n"
                       "int *pilha_pede(Pilha *p, int n)\n"
                       "{\n"
                       "    // 1. confira se n + 1 casas cabem\n"
                       "    // 2. escreva o cabeçalho e avance topo\n"
                       "    return NULL;\n"
                       "}\n"
                       "\n"
                       "void pilha_devolve(Pilha *p)\n"
                       "{\n"
                       "    // volte ao começo do último pedaço\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include \"pilha.h\"\n"
                          "\n"
                          "int *pilha_pede(Pilha *p, int n)\n"
                          "{\n"
                          "    // 1. check that n + 1 cells fit\n"
                          "    // 2. write the header and move topo\n"
                          "    return NULL;\n"
                          "}\n"
                          "\n"
                          "void pilha_devolve(Pilha *p)\n"
                          "{\n"
                          "    // go back to the start of the last piece\n"
                          "}\n",
            .function = "pilha_pede",
            TRIAL(stack),
        },
    },
    {
        .mode = MEM_LEARN,
        .why = {"A lista livre atende tamanhos e vidas diferentes, e é a base de um alocador geral. O preço é a "
                "busca e os buracos: há 40 bytes livres, em dois pedaços, e nenhum serve a quem pede 32.",
                "A free list serves different sizes and lives, and it is the base of a general allocator. The price "
                "is the search and the gaps: 40 bytes are free, in two pieces, and neither serves a request for 32."},
        .mission = {
            .id = "mem_split", .concept = CONCEPT_HEAP,
            .title = {"Dividir um espaço", "Splitting a gap"},
            .brief = {"Uma lista livre sabe o tamanho de cada bloco e se ele está livre. Aqui, 64 bytes começam "
                      "como um bloco só, e cada pedido corta o que precisa. Rode com F5 e avance com PgDn até o "
                      "fim, olhando blocos.",
                      "A free list knows the size of each block and whether it is free. Here, 64 bytes start as a "
                      "single block, and each request cuts what it needs. Run with F5 and step with PgDn to the "
                      "end, watching blocos."},
            .hint = {"No fim, o bloco de 16 está livre outra vez, mas um pedido de 32 não caberia nele nem na sobra "
                     "de 24.",
                     "At the end, the block of 16 is free again, but a request for 32 would fit neither in it nor "
                     "in the leftover 24."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "typedef struct {\n"
                       "    int tamanho;\n"
                       "    int livre;\n"
                       "} Bloco;\n"
                       "\n"
                       "static Bloco blocos[4] = {{64, 1}};\n"
                       "static int n = 1;\n"
                       "\n"
                       "int pede(int bytes)\n"
                       "{\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        if (blocos[i].livre && blocos[i].tamanho >= bytes) {\n"
                       "            int sobra = blocos[i].tamanho - bytes;\n"
                       "            blocos[i].tamanho = bytes;\n"
                       "            blocos[i].livre = 0;\n"
                       "            if (sobra > 0) { // o que sobra vira outro bloco\n"
                       "                blocos[n].tamanho = sobra;\n"
                       "                blocos[n].livre = 1;\n"
                       "                n++;\n"
                       "            }\n"
                       "            return i;\n"
                       "        }\n"
                       "    }\n"
                       "    return -1;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int a = pede(16);\n"
                       "    int b = pede(24);\n"
                       "    blocos[a].livre = 1; // devolve o primeiro\n"
                       "    printf(\"%d %d\\n\", a, b);\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        printf(\"%d:%d \", blocos[i].tamanho, blocos[i].livre);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "typedef struct {\n"
                          "    int tamanho;\n"
                          "    int livre;\n"
                          "} Bloco;\n"
                          "\n"
                          "static Bloco blocos[4] = {{64, 1}};\n"
                          "static int n = 1;\n"
                          "\n"
                          "int take(int bytes)\n"
                          "{\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        if (blocos[i].livre && blocos[i].tamanho >= bytes) {\n"
                          "            int rest = blocos[i].tamanho - bytes;\n"
                          "            blocos[i].tamanho = bytes;\n"
                          "            blocos[i].livre = 0;\n"
                          "            if (rest > 0) { // the leftover becomes another block\n"
                          "                blocos[n].tamanho = rest;\n"
                          "                blocos[n].livre = 1;\n"
                          "                n++;\n"
                          "            }\n"
                          "            return i;\n"
                          "        }\n"
                          "    }\n"
                          "    return -1;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int a = take(16);\n"
                          "    int b = take(24);\n"
                          "    blocos[a].livre = 1; // gives the first one back\n"
                          "    printf(\"%d %d\\n\", a, b);\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        printf(\"%d:%d \", blocos[i].tamanho, blocos[i].livre);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"O primeiro que serve costuma parar cedo. O melhor olha tudo, preserva os espaços grandes e deixa "
                "sobras pequenas, às vezes inúteis. Nenhum vence sempre: depende dos tamanhos que o seu programa "
                "pede. Meça com os pedidos dele.",
                "First fit tends to stop early. Best fit looks at everything, preserves the large gaps and leaves "
                "small leftovers, sometimes useless ones. Neither always wins: it depends on the sizes your program "
                "asks for. Measure with its own requests."},
        .mission = {
            .id = "mem_fits", .concept = CONCEPT_HEAP,
            .title = {"O primeiro ou o melhor", "The first or the best"},
            .brief = {"Dados os tamanhos de n espaços livres, escreva primeiro(livres, n, bytes), que devolve o "
                      "índice do primeiro espaço em que o pedido cabe, e melhor(livres, n, bytes), o do menor "
                      "espaço em que ele cabe. Em caso de empate, vale o que vem antes. Se nenhum serve, devolva "
                      "-1.\n"
                      "Para 24 em 16 64 24 32: 1 e 2.",
                      "Given the sizes of n free gaps, write primeiro(livres, n, bytes), which returns the index of "
                      "the first gap the request fits in, and melhor(livres, n, bytes), that of the smallest gap it "
                      "fits in. On a tie, the earlier one counts. If none will do, return -1.\n"
                      "For 24 in 16 64 24 32: 1 and 2."},
            .hint = {"primeiro pode parar no primeiro que serve. melhor precisa olhar todos e guardar o índice do "
                     "menor até ali.",
                     "primeiro can stop at the first one that will do. melhor must look at all of them and keep the "
                     "index of the smallest so far."},
            .starter = "#include \"livres.h\"\n"
                       "\n"
                       "int primeiro(int *livres, int n, int bytes)\n"
                       "{\n"
                       "    // o primeiro em que bytes cabe\n"
                       "    return -1;\n"
                       "}\n"
                       "\n"
                       "int melhor(int *livres, int n, int bytes)\n"
                       "{\n"
                       "    // o menor em que bytes cabe\n"
                       "    return -1;\n"
                       "}\n",
            .starter_en = "#include \"livres.h\"\n"
                          "\n"
                          "int primeiro(int *livres, int n, int bytes)\n"
                          "{\n"
                          "    // the first one bytes fits in\n"
                          "    return -1;\n"
                          "}\n"
                          "\n"
                          "int melhor(int *livres, int n, int bytes)\n"
                          "{\n"
                          "    // the smallest one bytes fits in\n"
                          "    return -1;\n"
                          "}\n",
            .function = "primeiro",
            TRIAL(fits),
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Sem juntar vizinhos, a memória vira farelo: há bytes de sobra, e nenhum pedido maior cabe. Juntar "
                "na hora custa um pouco em cada free. Alguns alocadores adiam essa conta para quando falta espaço.",
                "Without joining neighbors, memory turns to crumbs: there are bytes to spare, and no larger request "
                "fits. Joining right away costs a little on every free. Some allocators put that work off until "
                "space runs short."},
        .mission = {
            .id = "mem_coalesce", .concept = CONCEPT_HEAP,
            .title = {"Vizinhos livres", "Free neighbors"},
            .brief = {"O programa lê os tamanhos de n blocos em uso e a ordem em que alguns voltam. Depois de cada "
                      "volta, mostra o maior espaço livre. Blocos livres vizinhos deviam virar um só, mas isso às "
                      "vezes falha.\n"
                      "Entrada 2 16 24, depois 2 0 1 → 16 40",
                      "The program reads the sizes of n blocks in use and the order in which some come back. After "
                      "each one, it prints the largest free gap. Free neighbors should become one block, but that "
                      "sometimes fails.\n"
                      "Input 2 16 24, then 2 0 1 → 16 40"},
            .hint = {"devolve só olha para o vizinho de depois. Junte também com o de antes, e nesse caso é o bloco "
                     "i que some.",
                     "give_back only looks at the neighbor after it. Join with the one before as well, and in that "
                     "case block i is the one that goes away."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "typedef struct {\n"
                       "    int inicio;\n"
                       "    int tamanho;\n"
                       "    int livre;\n"
                       "} Bloco;\n"
                       "\n"
                       "static Bloco blocos[8];\n"
                       "static int n;\n"
                       "\n"
                       "void tira(int i) // o bloco i deixa de existir\n"
                       "{\n"
                       "    n--;\n"
                       "    for (int k = i; k < n; k++) {\n"
                       "        blocos[k] = blocos[k + 1];\n"
                       "    }\n"
                       "}\n"
                       "\n"
                       "void devolve(int inicio)\n"
                       "{\n"
                       "    int i = 0;\n"
                       "    while (blocos[i].inicio != inicio) {\n"
                       "        i++;\n"
                       "    }\n"
                       "    blocos[i].livre = 1;\n"
                       "    if (i + 1 < n && blocos[i + 1].livre) {\n"
                       "        blocos[i].tamanho += blocos[i + 1].tamanho;\n"
                       "        tira(i + 1);\n"
                       "    }\n"
                       "}\n"
                       "\n"
                       "int maior(void)\n"
                       "{\n"
                       "    int m = 0;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        if (blocos[i].livre && blocos[i].tamanho > m) {\n"
                       "            m = blocos[i].tamanho;\n"
                       "        }\n"
                       "    }\n"
                       "    return m;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int inicios[8];\n"
                       "    int fim = 0;\n"
                       "    n = ler();\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        inicios[i] = fim;\n"
                       "        blocos[i].inicio = fim;\n"
                       "        blocos[i].tamanho = ler();\n"
                       "        blocos[i].livre = 0;\n"
                       "        fim += blocos[i].tamanho;\n"
                       "    }\n"
                       "    int voltas = ler();\n"
                       "    for (int i = 0; i < voltas; i++) {\n"
                       "        devolve(inicios[ler()]);\n"
                       "        printf(\"%d \", maior());\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "typedef struct {\n"
                          "    int inicio;\n"
                          "    int tamanho;\n"
                          "    int livre;\n"
                          "} Bloco;\n"
                          "\n"
                          "static Bloco blocos[8];\n"
                          "static int n;\n"
                          "\n"
                          "void drop(int i) // block i ceases to exist\n"
                          "{\n"
                          "    n--;\n"
                          "    for (int k = i; k < n; k++) {\n"
                          "        blocos[k] = blocos[k + 1];\n"
                          "    }\n"
                          "}\n"
                          "\n"
                          "void give_back(int inicio)\n"
                          "{\n"
                          "    int i = 0;\n"
                          "    while (blocos[i].inicio != inicio) {\n"
                          "        i++;\n"
                          "    }\n"
                          "    blocos[i].livre = 1;\n"
                          "    if (i + 1 < n && blocos[i + 1].livre) {\n"
                          "        blocos[i].tamanho += blocos[i + 1].tamanho;\n"
                          "        drop(i + 1);\n"
                          "    }\n"
                          "}\n"
                          "\n"
                          "int largest(void)\n"
                          "{\n"
                          "    int m = 0;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        if (blocos[i].livre && blocos[i].tamanho > m) {\n"
                          "            m = blocos[i].tamanho;\n"
                          "        }\n"
                          "    }\n"
                          "    return m;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int inicios[8];\n"
                          "    int end = 0;\n"
                          "    n = ler();\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        inicios[i] = end;\n"
                          "        blocos[i].inicio = end;\n"
                          "        blocos[i].tamanho = ler();\n"
                          "        blocos[i].livre = 0;\n"
                          "        end += blocos[i].tamanho;\n"
                          "    }\n"
                          "    int returns = ler();\n"
                          "    for (int i = 0; i < returns; i++) {\n"
                          "        give_back(inicios[ler()]);\n"
                          "        printf(\"%d \", largest());\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_coalesce_make, .expect = trial_coalesce_expect,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"A diferença, 103 bytes, é fragmentação interna: espaço perdido dentro dos blocos. Um pedido de 65 "
                "bytes quase dobra de tamanho. Em troca, dividir e juntar viram contas simples. Se você escolhe os "
                "tamanhos, prefira os que cabem justos.",
                "The difference, 103 bytes, is internal fragmentation: space lost inside the blocks. A request for "
                "65 bytes almost doubles in size. In exchange, splitting and joining become simple sums. If you "
                "choose the sizes, prefer those that fit exactly."},
        .mission = {
            .id = "mem_round_up", .concept = CONCEPT_HEAP,
            .title = {"Potências de dois", "Powers of two"},
            .brief = {"Um alocador buddy só entrega blocos de 16, 32, 64, 128... Sem rodar: quantos bytes foram "
                      "pedidos e quantos foram entregues?",
                      "A buddy allocator only hands out blocks of 16, 32, 64, 128... Without running it: how many "
                      "bytes were asked for, and how many were handed out?"},
            .hint = {"Arredonde cada pedido para a potência de dois seguinte. 64 já é uma: fica como está. 65 não "
                     "cabe nela.",
                     "Round each request up to the next power of two. 64 already is one: it stays as it is. 65 does "
                     "not fit in it."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int bloco(int bytes)\n"
                       "{\n"
                       "    int tamanho = 16;\n"
                       "    while (tamanho < bytes) {\n"
                       "        tamanho *= 2;\n"
                       "    }\n"
                       "    return tamanho;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int pedidos[4] = {20, 64, 65, 100};\n"
                       "    int pedido = 0;\n"
                       "    int entregue = 0;\n"
                       "    for (int i = 0; i < 4; i++) {\n"
                       "        pedido += pedidos[i];\n"
                       "        entregue += bloco(pedidos[i]);\n"
                       "    }\n"
                       "    printf(\"%d %d\\n\", pedido, entregue);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int block(int bytes)\n"
                          "{\n"
                          "    int size = 16;\n"
                          "    while (size < bytes) {\n"
                          "        size *= 2;\n"
                          "    }\n"
                          "    return size;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int requests[4] = {20, 64, 65, 100};\n"
                          "    int asked = 0;\n"
                          "    int given = 0;\n"
                          "    for (int i = 0; i < 4; i++) {\n"
                          "        asked += requests[i];\n"
                          "        given += block(requests[i]);\n"
                          "    }\n"
                          "    printf(\"%d %d\\n\", asked, given);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Pegar o menor bloco que serve poupa os grandes para quem precisa deles. Cada divisão deixa um "
                "parceiro livre, e é ele que o próximo exercício vai procurar na devolução. Dividir custa no máximo "
                "um passo por tamanho: numa região de 1 GB com blocos de 4 KB, são 18.",
                "Taking the smallest block that will do saves the large ones for whoever needs them. Each split "
                "leaves a free buddy, and that is the one the next exercise will look for on the way back. "
                "Splitting costs at most one step per size: in a region of 1 GB with blocks of 4 KB, that is 18."},
        .mission = {
            .id = "mem_buddy_split", .concept = CONCEPT_HEAP,
            .title = {"Dividir ao meio", "Splitting in half"},
            .brief = {"Escreva buddy_pede(livres, bytes). O pedido sobe para a potência de dois seguinte, e no "
                      "mínimo 16. Entre os blocos livres em que ele cabe, pegue o menor e, no empate, o que vem "
                      "antes. Enquanto o bloco tiver o dobro do necessário, parta-o: a metade da frente segue, e a "
                      "de trás fica livre. Devolva o byte em que ele começa, ou -1. Juntar fica para o próximo "
                      "exercício.\n"
                      "livres[i] é o tamanho do bloco livre que começa no byte i * 16, ou 0.\n"
                      "Com 256 bytes livres, pedir 60 dá 0 e deixa livres 64:64 e 128:128.",
                      "Write buddy_pede(livres, bytes). The request goes up to the next power of two, and at least "
                      "16. Among the free blocks it fits in, take the smallest and, on a tie, the earlier one. "
                      "While the block is twice what is needed or more, split it: the front half goes on, and the "
                      "back half stays free. Return the byte where it starts, or -1. Joining is left for the next "
                      "exercise.\n"
                      "livres[i] is the size of the free block that starts at byte i * 16, or 0.\n"
                      "With 256 bytes free, asking for 60 gives 0 and leaves 64:64 and 128:128 free."},
            .hint = {"Zere a entrada do bloco escolhido. Depois, enquanto tamanho > preciso, divida tamanho por 2 e "
                     "anote a metade de trás em livres[(inicio + tamanho) / 16].",
                     "Zero the entry of the chosen block. Then, while the size is greater than needed, divide it by "
                     "2 and record the back half in livres[(start + size) / 16]."},
            .starter = "#include \"buddy.h\"\n"
                       "\n"
                       "int buddy_pede(int *livres, int bytes)\n"
                       "{\n"
                       "    // 1. arredonde para uma potência de dois\n"
                       "    // 2. ache o menor bloco livre que serve\n"
                       "    // 3. parta ao meio até chegar ao tamanho\n"
                       "    return -1;\n"
                       "}\n",
            .starter_en = "#include \"buddy.h\"\n"
                          "\n"
                          "int buddy_pede(int *livres, int bytes)\n"
                          "{\n"
                          "    // 1. round up to a power of two\n"
                          "    // 2. find the smallest free block that will do\n"
                          "    // 3. split in half until it is the right size\n"
                          "    return -1;\n"
                          "}\n",
            .function = "buddy_pede",
            TRIAL(buddy_split),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Um XOR acha o parceiro, sem busca, e juntar leva no máximo um passo por tamanho. Dois vizinhos que "
                "não nasceram da mesma divisão não se juntam, mesmo livres. O buddy serve bem a blocos grandes em "
                "potências de dois. O Linux usa um para páginas de memória.",
                "One XOR finds the buddy, with no search, and joining takes at most one step per size. Two "
                "neighbors that did not come from the same split do not join, even when free. A buddy allocator "
                "suits large blocks in powers of two. Linux uses one for memory pages."},
        .mission = {
            .id = "mem_buddy", .concept = CONCEPT_HEAP,
            .title = {"O parceiro", "The buddy"},
            .brief = {"Escreva buddy_devolve(livres, inicio, tamanho). Se o parceiro do bloco também está livre e "
                      "inteiro, os dois viram um bloco com o dobro do tamanho, que procura o seu próprio parceiro, "
                      "até 256 bytes. No fim, anote em livres onde o bloco começa.\n"
                      "livres[i] é o tamanho do bloco livre que começa no byte i * 16, ou 0.",
                      "Write buddy_devolve(livres, inicio, tamanho). If the block's buddy is also free and whole, "
                      "the two become one block of twice the size, which looks for its own buddy, up to 256 bytes. "
                      "At the end, record in livres where the block starts.\n"
                      "livres[i] is the size of the free block that starts at byte i * 16, or 0."},
            .hint = {"O parceiro começa em inicio ^ tamanho. Ele serve se livres[parceiro / 16] == tamanho. Ao "
                     "juntar, zere a entrada dele, e o novo começo é o menor dos dois.",
                     "The buddy starts at inicio ^ tamanho. It will do if livres[buddy / 16] == tamanho. When "
                     "joining, zero its entry, and the new start is the smaller of the two."},
            .starter = "#include \"buddy.h\"\n"
                       "\n"
                       "void buddy_devolve(int *livres, int inicio, int tamanho)\n"
                       "{\n"
                       "    // enquanto o parceiro estiver livre e tiver o mesmo tamanho, junte os dois\n"
                       "    livres[inicio / 16] = tamanho;\n"
                       "}\n",
            .starter_en = "#include \"buddy.h\"\n"
                          "\n"
                          "void buddy_devolve(int *livres, int inicio, int tamanho)\n"
                          "{\n"
                          "    // while the buddy is free and has the same size, join the two\n"
                          "    livres[inicio / 16] = tamanho;\n"
                          "}\n",
            .function = "buddy_devolve",
            TRIAL(buddy),
        },
    },
};
