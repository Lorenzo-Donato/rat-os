/* Chapter 15, Allocation Wars: benchmarking, cache and performance. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_wars[MEMORIES_WARS] = {
    {
        .mode = MEM_LEARN,
        .why = {"21 visitas contra 3, com esta carga. Se os blocos livres viessem primeiro, a lista faria 6. Um "
                "resultado vale para a carga medida: teste com os tamanhos e a ordem do seu programa, repita, e "
                "anote a máquina e o compilador.",
                "21 visits against 3, with this load. If the free blocks came first, the list would make 6. A "
                "result holds for the load that was measured: test with your program's sizes and order, repeat, and "
                "write down the machine and the compiler."},
        .mission = {
            .id = "mem_same_load", .concept = CONCEPT_HEAP,
            .title = {"A mesma carga", "The same load"},
            .brief = {"Para comparar alocadores, dê a todos os mesmos pedidos e conte a mesma coisa. Aqui, três "
                      "pedidos vão a uma lista em que os cinco primeiros blocos estão ocupados, e a um pool. Rode "
                      "com F5 e avance com PgDn até o fim.",
                      "To compare allocators, give them all the same requests and count the same thing. Here, three "
                      "requests go to a list whose first five blocks are taken, and to a pool. Run with F5 and step "
                      "with PgDn to the end."},
            .hint = {"visitas conta quantos blocos a busca olhou. O pool olha um por pedido.",
                     "visits counts how many blocks the search looked at. The pool looks at one per request."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int livre[8] = {0, 0, 0, 0, 0, 1, 1, 1};\n"
                       "\n"
                       "int busca(void)\n"
                       "{\n"
                       "    int visitas = 1;\n"
                       "    int i = 0;\n"
                       "    while (!livre[i]) {\n"
                       "        i++;\n"
                       "        visitas++;\n"
                       "    }\n"
                       "    livre[i] = 0;\n"
                       "    return visitas;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int lista = 0;\n"
                       "    int pool = 0;\n"
                       "    for (int pedido = 0; pedido < 3; pedido++) {\n"
                       "        lista += busca();\n"
                       "        pool += 1; // sempre a primeira da lista livre\n"
                       "    }\n"
                       "    printf(\"%d %d\\n\", lista, pool);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int livre[8] = {0, 0, 0, 0, 0, 1, 1, 1};\n"
                          "\n"
                          "int search(void)\n"
                          "{\n"
                          "    int visits = 1;\n"
                          "    int i = 0;\n"
                          "    while (!livre[i]) {\n"
                          "        i++;\n"
                          "        visits++;\n"
                          "    }\n"
                          "    livre[i] = 0;\n"
                          "    return visits;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int list = 0;\n"
                          "    int pool = 0;\n"
                          "    for (int request = 0; request < 3; request++) {\n"
                          "        list += search();\n"
                          "        pool += 1; // always the first of the free list\n"
                          "    }\n"
                          "    printf(\"%d %d\\n\", list, pool);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Os mesmos 16 valores custam 8 linhas ou 1. Pools e arenas ajudam porque juntam o que é usado "
                "junto. O vetor separado ganha quando você percorre um campo de todos. Quando usa todos os campos "
                "de um rato por vez, a struct é que fica junta.",
                "The same 16 values cost 8 lines or 1. Pools and arenas help because they keep together what is "
                "used together. The separate array wins when you walk one field of everybody. When you use every "
                "field of one rat at a time, it is the struct that stays together."},
        .mission = {
            .id = "mem_lines", .concept = CONCEPT_HEAP,
            .title = {"Linhas de cache", "Cache lines"},
            .brief = {"O processador traz a memória em linhas, aqui de 64 bytes. O programa conta quantas linhas "
                      "são tocadas ao ler a vida de 16 ratos: primeiro com structs de 32 bytes, depois com um vetor "
                      "só de vidas, de 4 bytes cada. Sem rodar: quais são os dois números?",
                      "The processor brings memory in lines, 64 bytes each here. The program counts how many lines "
                      "are touched when reading the health of 16 rats: first with structs of 32 bytes, then with an "
                      "array of healths alone, 4 bytes each. Without running it: what are the two numbers?"},
            .hint = {"Quantas structs de 32 bytes cabem numa linha de 64? E quantos inteiros de 4?",
                     "How many 32-byte structs fit in a line of 64? And how many 4-byte integers?"},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int linhas(int distancia)\n"
                       "{\n"
                       "    int tocadas = 0;\n"
                       "    int ultima = -1;\n"
                       "    for (int i = 0; i < 16; i++) {\n"
                       "        int linha = i * distancia / 64;\n"
                       "        if (linha != ultima) {\n"
                       "            tocadas++;\n"
                       "            ultima = linha;\n"
                       "        }\n"
                       "    }\n"
                       "    return tocadas;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    printf(\"%d \", linhas(32));\n"
                       "    printf(\"%d\\n\", linhas(4));\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int lines(int distance)\n"
                          "{\n"
                          "    int touched = 0;\n"
                          "    int last = -1;\n"
                          "    for (int i = 0; i < 16; i++) {\n"
                          "        int line = i * distance / 64;\n"
                          "        if (line != last) {\n"
                          "            touched++;\n"
                          "            last = line;\n"
                          "        }\n"
                          "    }\n"
                          "    return touched;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    printf(\"%d \", lines(32));\n"
                          "    printf(\"%d\\n\", lines(4));\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_OPTIMIZE,
        .max_steps = 4500,
        .why = {"De um custo que cresce com os vivos para um custo fixo, trocando 256 bytes por tempo. Com 5 ratos, "
                "ninguém notaria, e a versão simples é mais fácil de ler. Otimize depois de medir, no lugar em que "
                "a medida apontar.",
                "From a cost that grows with the living to a fixed one, trading 256 bytes for time. With 5 rats, no "
                "one would notice, and the simple version is easier to read. Optimize after measuring, where the "
                "measurement points."},
        .mission = {
            .id = "mem_scan", .concept = CONCEPT_HEAP,
            .title = {"Milhares de ratos", "Thousands of rats"},
            .brief = {"O jogo cria e destrói ratos sem parar. cria_rato devolve uma vaga de 0 a 63, ou -1 se não "
                      "há, e está certa, mas percorre o vetor desde o começo a cada nascimento. Faça as duas "
                      "funções custarem o mesmo com 1 ou com 64 ratos.\n"
                      "Qualquer vaga livre serve.",
                      "The game creates and destroys rats all the time. cria_rato returns a slot from 0 to 63, or "
                      "-1 if there is none, and it is right, but walks the array from the start at every birth. "
                      "Make both functions cost the same with 1 or with 64 rats.\n"
                      "Any free slot will do."},
            .hint = {"Guarde as vagas devolvidas numa pilha: destroi_rato empilha, e cria_rato desempilha. Se a "
                     "pilha estiver vazia, entregue a próxima vaga nunca usada.",
                     "Keep the returned slots on a stack: destroi_rato pushes, and cria_rato pops. If the stack is "
                     "empty, hand out the next slot never used."},
            .starter = "#include \"ratos.h\"\n"
                       "\n"
                       "static int ativo[MAX_RATOS];\n"
                       "\n"
                       "int cria_rato(void)\n"
                       "{\n"
                       "    for (int i = 0; i < MAX_RATOS; i++) {\n"
                       "        if (!ativo[i]) {\n"
                       "            ativo[i] = 1;\n"
                       "            return i;\n"
                       "        }\n"
                       "    }\n"
                       "    return -1;\n"
                       "}\n"
                       "\n"
                       "void destroi_rato(int vaga)\n"
                       "{\n"
                       "    ativo[vaga] = 0;\n"
                       "}\n",
            .function = "cria_rato",
            TRIAL(scan),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"A média desta carga seria 15, um custo que nunca aconteceu. A mediana mostra o caso comum, e o "
                "pior mostra o susto. Num relatório, o comum basta. Num jogo, a alocação de 90 é um quadro perdido, "
                "e um alocador mais lento e regular pode ser a escolha certa.",
                "The mean of this load would be 15, a cost that never happened. The median shows the usual case, "
                "and the worst shows the scare. In a report, the usual is enough. In a game, the allocation of 90 "
                "is a lost frame, and a slower, steadier allocator may be the right choice."},
        .mission = {
            .id = "mem_worst", .concept = CONCEPT_HEAP,
            .title = {"O comum e o pior", "The usual and the worst"},
            .brief = {"Leia n e os custos de n alocações. Mostre a mediana e o maior custo. A mediana é o valor na "
                      "posição (n - 1) / 2 da lista em ordem crescente, contando de 0.\n"
                      "Entrada 7 3 2 3 90 2 3 3 → 3 90",
                      "Read n and the costs of n allocations. Print the median and the highest cost. The median is "
                      "the value at position (n - 1) / 2 of the list in increasing order, counting from 0.\n"
                      "Input 7 3 2 3 90 2 3 3 → 3 90"},
            .hint = {"Ordene uma cópia dos custos. O maior fica na última posição, n - 1. n não passa de 22.",
                     "Sort a copy of the costs. The highest is at the last position, n - 1. n does not go past 22."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    // leia os custos, ordene e mostre a mediana e o maior\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    // read the costs, sort them and print the median and the highest\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_worst_make, .expect = trial_worst_expect,
        },
    },
};
