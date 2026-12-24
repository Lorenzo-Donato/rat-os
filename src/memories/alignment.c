/* Chapter 10, Perfect Alignment: padding, alignment and fragmentation. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_align[MEMORIES_ALIGN] = {
    {
        .mode = MEM_LEARN,
        .why = {"O processador lê mais depressa, e às vezes só lê, dados alinhados. O preço são esses bytes vazios. "
                "Em poucos objetos não importa. Em um milhão, 12 bytes no lugar de 8 são 4 MB a mais, e menos "
                "objetos cabem no cache.",
                "The processor reads aligned data faster, and sometimes it only reads aligned data. The price is "
                "these empty bytes. In a few objects it does not matter. In a million, 12 bytes instead of 8 are 4 "
                "MB more, and fewer objects fit in the cache."},
        .mission = {
            .id = "mem_holes", .concept = CONCEPT_STRUCTURES,
            .title = {"Os espaços vazios", "The empty spaces"},
            .brief = {"Um int prefere morar num endereço múltiplo de 4, e o compilador deixa espaços vazios para "
                      "isso. Rode e compare a posição de cada campo com o tamanho dos que vieram antes.",
                      "An int prefers to live at an address that is a multiple of 4, and the compiler leaves empty "
                      "spaces for that. Run it and compare the position of each field with the size of the ones "
                      "before it."},
            .hint = {"Depois de tipo, 3 bytes ficam vazios para valor cair no 4. No fim, mais 3, para o próximo "
                     "Rato de um vetor também cair certo.",
                     "After kind, 3 bytes stay empty so that value falls on 4. At the end, 3 more, so that the next "
                     "Rat of an array falls right too."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "typedef struct {\n"
                       "    char tipo;\n"
                       "    int valor;\n"
                       "    char vivo;\n"
                       "} Rato;\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    Rato r = {1, 500, 1};\n"
                       "    char *base = (char *)&r;\n"
                       "    printf(\"%d \", (int)((char *)&r.tipo - base));\n"
                       "    printf(\"%d \", (int)((char *)&r.valor - base));\n"
                       "    printf(\"%d\\n\", (int)((char *)&r.vivo - base));\n"
                       "    printf(\"%d bytes\\n\", (int)sizeof(Rato)); // 1 + 4 + 1 seriam 6\n"
                       "    printf(\"%d\\n\", (int)_Alignof(Rato)); // o do campo mais exigente\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "typedef struct {\n"
                          "    char kind;\n"
                          "    int value;\n"
                          "    char alive;\n"
                          "} Rat;\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    Rat r = {1, 500, 1};\n"
                          "    char *base = (char *)&r;\n"
                          "    printf(\"%d \", (int)((char *)&r.kind - base));\n"
                          "    printf(\"%d \", (int)((char *)&r.value - base));\n"
                          "    printf(\"%d\\n\", (int)((char *)&r.alive - base));\n"
                          "    printf(\"%d bytes\\n\", (int)sizeof(Rat)); // 1 + 4 + 1 would be 6\n"
                          "    printf(\"%d\\n\", (int)_Alignof(Rat)); // that of the most demanding field\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Do maior para o menor costuma gastar menos. Faça isso em structs que existem aos milhares. Nas "
                "outras, a ordem que ajuda a ler vale mais. E não mude a ordem de uma struct que já foi gravada em "
                "arquivo ou que outra biblioteca conhece.",
                "From largest to smallest usually takes less. Do it in structs that exist by the thousands. In the "
                "others, the order that helps reading is worth more. And do not change the order of a struct "
                "already written to a file or known by another library."},
        .mission = {
            .id = "mem_reorder", .concept = CONCEPT_STRUCTURES,
            .title = {"A ordem dos campos", "The order of the fields"},
            .brief = {"As duas structs têm os mesmos campos em outra ordem. Quais são os dois tamanhos?",
                      "The two structs have the same fields in another order. What are the two sizes?"},
            .hint = {"Ponha cada campo na próxima posição múltipla do tamanho dele. No fim, arredonde o total para "
                     "um múltiplo de 4.",
                     "Put each field at the next position that is a multiple of its size. At the end, round the "
                     "total up to a multiple of 4."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "typedef struct {\n"
                       "    char a;\n"
                       "    int b;\n"
                       "    char c;\n"
                       "    int d;\n"
                       "    short e;\n"
                       "} Espalhada;\n"
                       "\n"
                       "typedef struct {\n"
                       "    int b;\n"
                       "    int d;\n"
                       "    short e;\n"
                       "    char a;\n"
                       "    char c;\n"
                       "} Arrumada;\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    printf(\"%d %d\\n\", (int)sizeof(Espalhada), (int)sizeof(Arrumada));\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "typedef struct {\n"
                          "    char a;\n"
                          "    int b;\n"
                          "    char c;\n"
                          "    int d;\n"
                          "    short e;\n"
                          "} Scattered;\n"
                          "\n"
                          "typedef struct {\n"
                          "    int b;\n"
                          "    int d;\n"
                          "    short e;\n"
                          "    char a;\n"
                          "    char c;\n"
                          "} Tidy;\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    printf(\"%d %d\\n\", (int)sizeof(Scattered), (int)sizeof(Tidy));\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Quase todo alocador tem esta conta. A versão com & só vale para potências de dois, e é por isso "
                "que os alinhamentos são potências de dois. A versão com divisão vale para qualquer a, e o "
                "compilador já a melhora quando a é constante.",
                "Almost every allocator has this calculation. The version with & only works for powers of two, and "
                "that is why alignments are powers of two. The version with division works for any a, and the "
                "compiler already improves it when a is constant."},
        .mission = {
            .id = "mem_align_up", .concept = CONCEPT_FUNCTIONS,
            .title = {"O próximo múltiplo", "The next multiple"},
            .brief = {"Escreva alinha(n, a): o menor múltiplo de a que não é menor que n. a é sempre uma potência "
                      "de dois, e n não é negativo.\n"
                      "alinha(13, 8) é 16, e alinha(16, 8) é 16.",
                      "Write alinha(n, a): the smallest multiple of a that is not less than n. a is always a power "
                      "of two, and n is not negative.\n"
                      "alinha(13, 8) is 16, and alinha(16, 8) is 16."},
            .hint = {"Some a - 1 e jogue fora o que passar do múltiplo, com uma divisão ou com & ~(a - 1).",
                     "Add a - 1 and throw away what goes past the multiple, with a division or with & ~(a - 1)."},
            .starter = "int alinha(int n, int a)\n"
                       "{\n"
                       "    return n;\n"
                       "}\n",
            .function = "alinha",
            TRIAL(align_up),
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Num PC comum a leitura desalinhada muitas vezes funciona, um pouco mais devagar. Em C é "
                "comportamento indefinido, e há processadores que param. memcpy resolve sem custo: com um tamanho "
                "pequeno e fixo, o compilador a troca por uma leitura só.",
                "On a common PC the misaligned read often works, a little slower. In C it is undefined behavior, "
                "and there are processors that stop. memcpy solves it at no cost: with a small fixed size, the "
                "compiler replaces it with a single read."},
        .mission = {
            .id = "mem_misaligned", .concept = CONCEPT_POINTERS,
            .title = {"O int no lugar errado", "The int in the wrong place"},
            .brief = {"Uma mensagem chega em 5 bytes: um de tipo e quatro de um int. O programa lê os 5 e devia "
                      "mostrar o tipo e o valor. A máquina recusa a leitura do int.\n"
                      "Entrada 7 232 3 0 0 → 7 1000",
                      "A message arrives in 5 bytes: one for the kind and four for an int. The program reads the 5 "
                      "and should print the kind and the value. The machine refuses to read the int.\n"
                      "Input 7 232 3 0 0 → 7 1000"},
            .hint = {"O int começa no byte 1, que não é múltiplo de 4. Copie os quatro bytes para um int de "
                     "verdade, com memcpy.",
                     "The int starts at byte 1, which is not a multiple of 4. Copy the four bytes into a real int, "
                     "with memcpy."},
            .starter = "#include <stdio.h>\n"
                       "#include <string.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    char mensagem[5];\n"
                       "    for (int i = 0; i < 5; i++) {\n"
                       "        mensagem[i] = ler();\n"
                       "    }\n"
                       "    int *valor = (int *)(mensagem + 1);\n"
                       "    printf(\"%d %d\\n\", mensagem[0], *valor);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <string.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    char message[5];\n"
                          "    for (int i = 0; i < 5; i++) {\n"
                          "        message[i] = ler();\n"
                          "    }\n"
                          "    int *value = (int *)(message + 1);\n"
                          "    printf(\"%d %d\\n\", message[0], *value);\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_misaligned_make, .expect = trial_misaligned_expect,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Os bytes vazios têm lixo, e duas structs iguais podem diferir neles. Com memcmp o erro seria "
                "intermitente, o pior tipo. O mesmo vale para gravar a struct inteira num arquivo: vai lixo junto. "
                "Compare e grave campo a campo.",
                "The empty bytes hold garbage, and two equal structs may differ in them. With memcmp the error "
                "would come and go, the worst kind. The same goes for writing the whole struct to a file: garbage "
                "goes along. Compare and write field by field."},
        .mission = {
            .id = "mem_compare_holes", .concept = CONCEPT_HEAP,
            .title = {"Iguais por fora", "Equal on the outside"},
            .brief = {"O programa lê dois ratos, cada um com tipo e valor, e devia mostrar 1 se são iguais e 0 se "
                      "não. Ele compara todos os bytes das duas structs, e a máquina acusa a leitura de algo que "
                      "ninguém escreveu.\n"
                      "Entrada 1 50 1 50 → 1",
                      "The program reads two rats, each with a kind and a value, and should print 1 if they are "
                      "equal and 0 if not. It compares every byte of the two structs, and the machine reports a "
                      "read of something nobody wrote.\n"
                      "Input 1 50 1 50 → 1"},
            .hint = {"Entre tipo e valor há 3 bytes que não são de campo nenhum. Compare os campos.",
                     "Between kind and value there are 3 bytes that belong to no field. Compare the fields."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "typedef struct {\n"
                       "    char tipo;\n"
                       "    int valor;\n"
                       "} Rato;\n"
                       "\n"
                       "int iguais(const Rato *a, const Rato *b)\n"
                       "{\n"
                       "    const char *x = (const char *)a;\n"
                       "    const char *y = (const char *)b;\n"
                       "    for (int i = 0; i < (int)sizeof(Rato); i++) {\n"
                       "        if (x[i] != y[i]) {\n"
                       "            return 0;\n"
                       "        }\n"
                       "    }\n"
                       "    return 1;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    Rato *r = malloc(2 * sizeof(Rato));\n"
                       "    if (r == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    for (int i = 0; i < 2; i++) {\n"
                       "        r[i].tipo = ler();\n"
                       "        r[i].valor = ler();\n"
                       "    }\n"
                       "    printf(\"%d\\n\", iguais(&r[0], &r[1]));\n"
                       "    free(r);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "typedef struct {\n"
                          "    char kind;\n"
                          "    int value;\n"
                          "} Rat;\n"
                          "\n"
                          "int equal(const Rat *a, const Rat *b)\n"
                          "{\n"
                          "    const char *x = (const char *)a;\n"
                          "    const char *y = (const char *)b;\n"
                          "    for (int i = 0; i < (int)sizeof(Rat); i++) {\n"
                          "        if (x[i] != y[i]) {\n"
                          "            return 0;\n"
                          "        }\n"
                          "    }\n"
                          "    return 1;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    Rat *r = malloc(2 * sizeof(Rat));\n"
                          "    if (r == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    for (int i = 0; i < 2; i++) {\n"
                          "        r[i].kind = ler();\n"
                          "        r[i].value = ler();\n"
                          "    }\n"
                          "    printf(\"%d\\n\", equal(&r[0], &r[1]));\n"
                          "    free(r);\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_compare_holes_make, .expect = trial_compare_holes_expect,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Gravar a struct inteira é uma linha, e serve a um arquivo temporário lido pelo mesmo programa. Ela "
                "leva junto o lixo dos espaços vazios, a ordem de bytes da máquina e o arranjo do compilador. Se o "
                "arquivo vai durar ou mudar de máquina, grave campo a campo e comece por um número de versão. "
                "Ponteiros nunca vão: o endereço não vale na próxima execução.",
                "Writing the whole struct is one line, and suits a temporary file read by the same program. It "
                "carries along the garbage in the empty spaces, the machine's byte order and the compiler's layout. "
                "If the file will last or change machines, write field by field and start with a version number. "
                "Pointers never go: the address means nothing in the next run."},
        .mission = {
            .id = "mem_save", .concept = CONCEPT_STRUCTURES,
            .title = {"Gravar e voltar", "Save and come back"},
            .brief = {"Um Rato ocupa 12 bytes na memória, com espaços vazios. No arquivo ele deve ocupar 7: tipo "
                      "(1), vida (4) e nivel (2), nesta ordem, com o byte que vale menos primeiro.\n"
                      "Escreva grava(r, saida), que devolve quantos bytes escreveu, e le(entrada, r), que refaz o "
                      "rato. vida e nivel podem ser negativos.",
                      "A Rato takes 12 bytes in memory, with empty spaces. In the file it must take 7: tipo (1), "
                      "vida (4) and nivel (2), in this order, with the least significant byte first.\n"
                      "Write grava(r, saida), which returns how many bytes it wrote, and le(entrada, r), which "
                      "rebuilds the rat. vida and nivel may be negative."},
            .hint = {"Para gravar, use deslocamentos de 0, 8, 16 e 24 bits. Para ler, junte com | os bytes & 255. "
                     "Em nivel, guarde os dois bytes juntos numa variável short, e o sinal volta sozinho.",
                     "To save, use shifts of 0, 8, 16 and 24 bits. To load, join the bytes & 255 with |. For nivel, "
                     "keep the two bytes together in a short variable, and the sign comes back on its own."},
            .starter = "#include \"rato.h\"\n"
                       "\n"
                       "int grava(const Rato *r, char *saida)\n"
                       "{\n"
                       "    // tipo, vida e nivel, sem os espaços vazios\n"
                       "    return 0;\n"
                       "}\n"
                       "\n"
                       "void le(const char *entrada, Rato *r)\n"
                       "{\n"
                       "    // o caminho de volta\n"
                       "}\n",
            .starter_en = "#include \"rato.h\"\n"
                          "\n"
                          "int grava(const Rato *r, char *saida)\n"
                          "{\n"
                          "    // tipo, vida and nivel, without the empty spaces\n"
                          "    return 0;\n"
                          "}\n"
                          "\n"
                          "void le(const char *entrada, Rato *r)\n"
                          "{\n"
                          "    // the way back\n"
                          "}\n",
            .function = "grava",
            TRIAL(save),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Em C, aligned_alloc(a, bytes) faz isto, com bytes múltiplo de a, e free devolve. No Windows o par "
                "é _aligned_malloc e _aligned_free. malloc já serve para os tipos comuns. Peça mais só com motivo: "
                "instruções vetoriais, linhas de cache ou páginas.",
                "In C, aligned_alloc(a, bytes) does this, with bytes a multiple of a, and free gives it back. On "
                "Windows the pair is _aligned_malloc and _aligned_free. malloc already serves the common types. Ask "
                "for more only with a reason: vector instructions, cache lines or pages."},
        .mission = {
            .id = "mem_aligned_region", .concept = CONCEPT_POINTERS,
            .title = {"Um endereço sob medida", "An address made to order"},
            .brief = {"Às vezes 4 não basta: uma linha de cache pede 64. Escreva pede_alinhado(r, bytes, a): o "
                      "primeiro endereço livre da região que seja múltiplo de a, com espaço para bytes. Depois, "
                      "usado conta tudo até o fim do bloco, com o que se pulou. Se não cabe, devolva -1 e não mude "
                      "nada.\n"
                      "A região começa em base, que não precisa ser múltiplo de nada. a é potência de dois.\n"
                      "Com base 100 e nada usado: pedir 8 com a = 16 dá 112, e usado passa a 20.",
                      "Sometimes 4 is not enough: a cache line asks for 64. Write pede_alinhado(r, bytes, a): the "
                      "first free address of the region that is a multiple of a, with room for bytes. After that, "
                      "usado counts everything up to the end of the block, with what was skipped. If it does not "
                      "fit, return -1 and change nothing.\n"
                      "The region starts at base, which does not have to be a multiple of anything. a is a power of "
                      "two.\n"
                      "With base 100 and nothing used: asking for 8 with a = 16 gives 112, and usado becomes 20."},
            .hint = {"Arredonde base + usado, e não usado sozinho. O que importa é o endereço final.",
                     "Round base + usado, and not usado alone. What matters is the final address."},
            .starter = "#include \"regiao.h\"\n"
                       "\n"
                       "int pede_alinhado(Regiao *r, int bytes, int a)\n"
                       "{\n"
                       "    return -1;\n"
                       "}\n",
            .function = "pede_alinhado",
            TRIAL(aligned_region),
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Isto é fragmentação externa: há espaço, mas em pedaços. A interna é o que sobra dentro de um bloco "
                "maior que o pedido. Tamanhos iguais acabam com a externa e aumentam a interna. Não há alocador sem "
                "nenhuma das duas, só trocas diferentes.",
                "This is external fragmentation: there is room, but in pieces. Internal fragmentation is what is "
                "left inside a block larger than the request. Equal sizes end the external kind and increase the "
                "internal one. No allocator is free of both, there are only different trade-offs."},
        .mission = {
            .id = "mem_external", .concept = CONCEPT_ARRAYS,
            .title = {"Livre, mas não junto", "Free, but not together"},
            .brief = {"O mapa tem uma casa para cada 8 bytes: 1 está em uso e 0 está livre. O programa mostra os "
                      "bytes livres, o maior trecho livre e quantos pedidos de 24 bytes ainda cabem. Quais são os "
                      "três números?",
                      "The map has a cell for each 8 bytes: 1 is in use and 0 is free. The program prints the free "
                      "bytes, the largest free stretch and how many requests of 24 bytes still fit. What are the "
                      "three numbers?"},
            .hint = {"Cada pedido de 24 precisa de 3 casas seguidas. Um trecho de 2 não serve, mesmo que haja outro "
                     "de 2.",
                     "Each request of 24 needs 3 cells in a row. A stretch of 2 is no use, even if there is another "
                     "one of 2."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int mapa[16] = {1, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0};\n"
                       "    int livres = 0;\n"
                       "    int maior = 0;\n"
                       "    int cabem = 0;\n"
                       "    int trecho = 0;\n"
                       "    for (int i = 0; i < 16; i++) {\n"
                       "        trecho = mapa[i] == 0 ? trecho + 1 : 0;\n"
                       "        livres += mapa[i] == 0;\n"
                       "        if (trecho > maior) {\n"
                       "            maior = trecho;\n"
                       "        }\n"
                       "        if (trecho > 0 && trecho % 3 == 0) {\n"
                       "            cabem++;\n"
                       "        }\n"
                       "    }\n"
                       "    printf(\"%d %d %d\\n\", livres * 8, maior * 8, cabem);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int map[16] = {1, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0};\n"
                          "    int open = 0;\n"
                          "    int largest = 0;\n"
                          "    int fit = 0;\n"
                          "    int stretch = 0;\n"
                          "    for (int i = 0; i < 16; i++) {\n"
                          "        stretch = map[i] == 0 ? stretch + 1 : 0;\n"
                          "        open += map[i] == 0;\n"
                          "        if (stretch > largest) {\n"
                          "            largest = stretch;\n"
                          "        }\n"
                          "        if (stretch > 0 && stretch % 3 == 0) {\n"
                          "            fit++;\n"
                          "        }\n"
                          "    }\n"
                          "    printf(\"%d %d %d\\n\", open * 8, largest * 8, fit);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Um bit por bloco é a anotação mais barata que existe: com blocos de 4096 bytes, 4 bytes de mapa "
                "cuidam de 128 KB. Vizinhos livres já aparecem juntos, sem código para uni-los. Em troca, pedir "
                "percorre o mapa, e quem devolve precisa lembrar o tamanho. Sistemas de arquivos usam mapas assim "
                "para o disco.",
                "One bit per block is the cheapest record there is: with blocks of 4096 bytes, 4 bytes of map take "
                "care of 128 KB. Free neighbors already show up together, with no code to join them. In exchange, "
                "asking walks the map, and whoever gives back must remember the size. File systems use maps like "
                "this for the disk."},
        .mission = {
            .id = "mem_fragmented", .concept = CONCEPT_HEAP,
            .title = {"A Memória Fragmentada", "The Fragmented Memory"},
            .brief = {"A região tem 32 blocos, e um inteiro sem sinal cuida de todos: o bit i ligado diz que o "
                      "bloco i está em uso. Escreva pede_blocos(mapa, n), que toma os primeiros n blocos livres em "
                      "sequência e devolve o número do primeiro, ou -1 se não há tantos juntos, e "
                      "devolve_blocos(mapa, inicio, n), que os libera. n vai de 1 a 32.\n"
                      "A prova mostra o mapa em quatro números, um para cada 8 blocos.",
                      "The region has 32 blocks, and one unsigned integer takes care of them all: bit i turned on "
                      "says that block i is in use. Write pede_blocos(mapa, n), which takes the first n free blocks "
                      "in a row and returns the number of the first, or -1 if there are not that many together, and "
                      "devolve_blocos(mapa, inicio, n), which frees them. n goes from 1 to 32.\n"
                      "The trial prints the map as four numbers, one for each 8 blocks."},
            .hint = {"Uma máscara com n bits ligados é (1u << n) - 1, mas deslocar 32 bits não vale em C: trate n "
                     "== 32 à parte, com ~0u. Leve a máscara a cada início possível, até 32 - n, e use & para saber "
                     "se há alguém ali.",
                     "A mask with n bits on is (1u << n) - 1, but shifting by 32 bits is not valid in C: treat n == "
                     "32 apart, with ~0u. Move the mask to each possible start, up to 32 - n, and use & to know "
                     "whether anyone is there."},
            .starter = "#include \"blocos.h\"\n"
                       "\n"
                       "int pede_blocos(unsigned int *mapa, int n)\n"
                       "{\n"
                       "    // procure n bits desligados em sequência\n"
                       "    return -1;\n"
                       "}\n"
                       "\n"
                       "void devolve_blocos(unsigned int *mapa, int inicio, int n)\n"
                       "{\n"
                       "    // desligue os n bits a partir de inicio\n"
                       "}\n",
            .starter_en = "#include \"blocos.h\"\n"
                          "\n"
                          "int pede_blocos(unsigned int *mapa, int n)\n"
                          "{\n"
                          "    // look for n bits turned off in a row\n"
                          "    return -1;\n"
                          "}\n"
                          "\n"
                          "void devolve_blocos(unsigned int *mapa, int inicio, int n)\n"
                          "{\n"
                          "    // turn off the n bits from inicio on\n"
                          "}\n",
            .function = "pede_blocos",
            TRIAL(fragmented),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Compactar acaba com a fragmentação externa, e custa copiar tudo. Só dá certo porque o programa "
                "fala dos blocos pelo número, e não pelo endereço. Em C, os ponteiros ficam com quem pediu, e "
                "malloc não pode mover nada. Linguagens com coletor de lixo podem.",
                "Compacting ends external fragmentation, and it costs copying everything. It only works because the "
                "program refers to the blocks by number, and not by address. In C the pointers stay with whoever "
                "asked, and malloc cannot move anything. Languages with a garbage collector can."},
        .mission = {
            .id = "mem_compact", .concept = CONCEPT_STRUCTURES,
            .title = {"Fechar os buracos", "Closing the holes"},
            .brief = {"A região tem blocos vivos e mortos, em ordem de inicio, com buracos no meio. Escreva "
                      "compacta(memoria, blocos, n): empurra os bytes dos vivos para o começo, sem espaço entre "
                      "eles e na mesma ordem. Corrija o inicio de cada vivo e devolva quantos bytes ficaram em uso. "
                      "Não mexa nos mortos.",
                      "The region has live and dead blocks, in order of inicio, with holes between them. Write "
                      "compacta(memoria, blocos, n): it pushes the bytes of the live ones to the beginning, with no "
                      "space between them and in the same order. Fix the inicio of each live one and return how "
                      "many bytes are in use. Leave the dead ones alone. inicio is the start, tamanho the size and "
                      "vivo says it is alive."},
            .hint = {"Um marcador diz onde vai o próximo vivo. Os blocos só andam para trás: um laço que copia do "
                     "começo basta.",
                     "A marker says where the next live one goes. The blocks only move back: a loop that copies "
                     "from the start is enough."},
            .starter = "#include \"blocos.h\"\n"
                       "\n"
                       "int compacta(char *memoria, Bloco *blocos, int n)\n"
                       "{\n"
                       "    return 0;\n"
                       "}\n",
            .function = "compacta",
            TRIAL(compact),
        },
    },
};
