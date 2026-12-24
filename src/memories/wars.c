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
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"O C guarda as matrizes linha por linha, então o índice da direita deve ser o do laço de dentro. "
                "Num mapa pequeno, que cabe inteiro no cache, a diferença quase some. Num grande, a mesma soma pode "
                "levar várias vezes mais tempo, sem mudar uma conta sequer.",
                "C keeps matrices row by row, so the index on the right should be that of the inner loop. In a "
                "small map, which fits whole in the cache, the difference almost disappears. In a large one, the "
                "same sum can take several times longer, without changing a single calculation."},
        .mission = {
            .id = "mem_rows", .concept = CONCEPT_ARRAYS,
            .title = {"Linhas ou colunas", "Rows or columns"},
            .brief = {"Um mapa de 16 por 16 inteiros é lido inteiro duas vezes: linha por linha e coluna por "
                      "coluna. O programa conta quantas vezes a leitura muda de linha de cache, com linhas de 64 "
                      "bytes. Sem rodar: quais são os dois números?",
                      "A map of 16 by 16 integers is read whole twice: row by row and column by column. The program "
                      "counts how many times the reading moves to another cache line, with lines of 64 bytes. "
                      "Without running it: what are the two numbers?"},
            .hint = {"Uma linha do mapa tem 16 inteiros de 4 bytes: exatamente uma linha de cache. Ao descer uma "
                     "coluna, cada leitura cai numa linha do mapa diferente.",
                     "A row of the map has 16 integers of 4 bytes: exactly one cache line. Going down a column, "
                     "each read falls on a different row of the map."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int ultima;\n"
                       "static int trocas;\n"
                       "\n"
                       "void toca(int linha, int coluna)\n"
                       "{\n"
                       "    int endereco = (linha * 16 + coluna) * 4;\n"
                       "    if (endereco / 64 != ultima) {\n"
                       "        ultima = endereco / 64;\n"
                       "        trocas++;\n"
                       "    }\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    for (int modo = 0; modo < 2; modo++) {\n"
                       "        ultima = -1;\n"
                       "        trocas = 0;\n"
                       "        for (int i = 0; i < 16; i++) {\n"
                       "            for (int j = 0; j < 16; j++) {\n"
                       "                if (modo == 0) {\n"
                       "                    toca(i, j);\n"
                       "                } else {\n"
                       "                    toca(j, i);\n"
                       "                }\n"
                       "            }\n"
                       "        }\n"
                       "        printf(\"%d \", trocas);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int last;\n"
                          "static int moves;\n"
                          "\n"
                          "void touch(int row, int column)\n"
                          "{\n"
                          "    int address = (row * 16 + column) * 4;\n"
                          "    if (address / 64 != last) {\n"
                          "        last = address / 64;\n"
                          "        moves++;\n"
                          "    }\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    for (int mode = 0; mode < 2; mode++) {\n"
                          "        last = -1;\n"
                          "        moves = 0;\n"
                          "        for (int i = 0; i < 16; i++) {\n"
                          "            for (int j = 0; j < 16; j++) {\n"
                          "                if (mode == 0) {\n"
                          "                    touch(i, j);\n"
                          "                } else {\n"
                          "                    touch(j, i);\n"
                          "                }\n"
                          "            }\n"
                          "        }\n"
                          "        printf(\"%d \", moves);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Vetores separados ganham quando o laço lê um ou dois campos de muitos objetos. Se cada volta usa o "
                "objeto inteiro, a struct ganha, porque tudo chega junto. O cache do seu PC tem milhares de linhas "
                "e várias opções de lugar para cada uma, mas o princípio é este. Para medir de verdade no Linux, "
                "use perf stat.",
                "Separate arrays win when the loop reads one or two fields of many objects. If each turn uses the "
                "whole object, the struct wins, because everything arrives together. Your PC's cache has thousands "
                "of lines and several possible places for each, but this is the principle. To measure for real on "
                "Linux, use perf stat."},
        .mission = {
            .id = "mem_cache", .concept = CONCEPT_ARRAYS,
            .title = {"Um cache em miniatura", "A cache in miniature"},
            .brief = {"Escreva faltas(enderecos, n, casas): quantas leituras precisam ir à memória. O cache começa "
                      "vazio e tem casas lugares, no máximo 8. Cada lugar guarda uma linha de 64 bytes, e a linha L "
                      "só pode ficar no lugar L % casas, onde expulsa quem estava lá.\n"
                      "A prova usa a sua função para comparar um vetor de structs com vetores separados.",
                      "Write faltas(enderecos, n, casas): how many reads must go to memory. The cache starts empty "
                      "and has casas places, 8 at most. Each place holds one line of 64 bytes, and line L can only "
                      "be in place L % casas, where it pushes out whoever was there.\n"
                      "The trial uses your function to compare an array of structs with separate arrays."},
            .hint = {"Guarde num vetor o número da linha que está em cada lugar. Comece com -1, porque a linha 0 "
                     "existe. A linha de um endereço é endereco / 64.",
                     "Keep in an array the number of the line in each place. Start with -1, because line 0 exists. "
                     "The line of an address is endereco / 64."},
            .starter = "#include \"cache.h\"\n"
                       "\n"
                       "int faltas(const int *enderecos, int n, int casas)\n"
                       "{\n"
                       "    // guarde a linha que está em cada lugar\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include \"cache.h\"\n"
                          "\n"
                          "int faltas(const int *enderecos, int n, int casas)\n"
                          "{\n"
                          "    // keep the line that is in each place\n"
                          "    return 0;\n"
                          "}\n",
            .function = "faltas",
            TRIAL(cache),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Com 32 bytes por rato, uma linha de cache de 64 traz 2 ratos, e a maior parte são letras do nome. "
                "Em SoA, ela traz 16 valores de x. O ganho aparece com centenas ou milhares de entidades e laços "
                "que usam poucos campos. O preço é cuidar de vários vetores com o mesmo índice. Com uma dúzia de "
                "ratos, a struct é mais clara e ninguém nota a diferença.",
                "With 32 bytes per rat, a cache line of 64 brings 2 rats, and most of it is letters of the name. In "
                "SoA, it brings 16 values of x. The gain shows with hundreds or thousands of entities and loops "
                "that use few fields. The price is looking after several arrays with the same index. With a dozen "
                "rats, the struct is clearer and nobody notices the difference."},
        .mission = {
            .id = "mem_soa", .concept = CONCEPT_STRUCTURES,
            .title = {"De AoS para SoA", "From AoS to SoA"},
            .brief = {"Um vetor de structs (AoS) guarda cada rato inteiro. Uma struct de vetores (SoA) guarda todos "
                      "os x juntos e todas as vidas juntas. Escreva:\n"
                      "- separa(v, n, r): copia x e vida dos n ratos para os vetores de r e anota n em r->n. O nome "
                      "fica onde está, porque o laço do jogo não o usa.\n"
                      "- anda(r, dx): soma dx ao x de cada rato com vida maior que zero.",
                      "An array of structs (AoS) keeps each rat whole. A struct of arrays (SoA) keeps all the x "
                      "together and all the healths together. Write:\n"
                      "- separa(v, n, r): copies x and vida of the n rats to the arrays of r and records n in r->n. "
                      "The name stays where it is, because the game loop does not use it.\n"
                      "- anda(r, dx): adds dx to the x of each rat with vida greater than zero."},
            .hint = {"O rato i passa a ser o índice i em todos os vetores: r->x[i] e r->vida[i] são do mesmo rato.",
                     "Rat i becomes the index i in every array: r->x[i] and r->vida[i] belong to the same rat."},
            .starter = "#include \"ratos.h\"\n"
                       "\n"
                       "void separa(const Rato *v, int n, Ratos *r)\n"
                       "{\n"
                       "    // cada campo vai para o seu vetor\n"
                       "}\n"
                       "\n"
                       "void anda(Ratos *r, int dx)\n"
                       "{\n"
                       "    // só os vivos andam\n"
                       "}\n",
            .starter_en = "#include \"ratos.h\"\n"
                          "\n"
                          "void separa(const Rato *v, int n, Ratos *r)\n"
                          "{\n"
                          "    // each field goes to its own array\n"
                          "}\n"
                          "\n"
                          "void anda(Ratos *r, int dx)\n"
                          "{\n"
                          "    // only the living walk\n"
                          "}\n",
            .function = "separa",
            TRIAL(soa),
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Não há arranjo melhor em geral: há o que combina com o acesso. Laços que passam por todos e usam "
                "poucos campos pedem vetores separados. Buscar um rato e usar tudo dele pede a struct. Muitos jogos "
                "misturam os dois: os campos usados a cada quadro em vetores, e o resto numa struct. Conte os seus "
                "laços antes de escolher.",
                "No layout is better in general: there is the one that matches the access. Loops that go through "
                "everyone and use few fields call for separate arrays. Looking up one rat and using all of it calls "
                "for the struct. Many games mix the two: the fields used in every frame in arrays, and the rest in "
                "a struct. Count your loops before choosing."},
        .mission = {
            .id = "mem_one_rat", .concept = CONCEPT_STRUCTURES,
            .title = {"Quando a struct ganha", "When the struct wins"},
            .brief = {"Cada rato tem 8 campos inteiros, e há 100 ratos. O programa conta linhas de cache de 64 "
                      "bytes em dois trabalhos: ler um campo de todos e ler os 8 campos de um só. Cada resultado "
                      "traz primeiro o vetor de structs, depois os vetores separados. Sem rodar: quais são os "
                      "quatro números?",
                      "Each rat has 8 integer fields, and there are 100 rats. The program counts cache lines of 64 "
                      "bytes in two jobs: reading one field of all of them, and reading the 8 fields of a single "
                      "one. Each result shows the array of structs first, then the separate arrays. Without running "
                      "it: what are the four numbers?"},
            .hint = {"Uma struct de 32 bytes ocupa meia linha. Num vetor separado, 16 inteiros cabem numa linha, e "
                     "100 pedem um pouco mais que 6. Já os 8 campos de um rato ficam em 8 vetores distantes.",
                     "A struct of 32 bytes takes half a line. In a separate array, 16 integers fit in a line, and "
                     "100 need a little more than 6. As for the 8 fields of one rat, they are in 8 distant arrays."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int ultima;\n"
                       "static int linhas;\n"
                       "\n"
                       "void toca(int endereco)\n"
                       "{\n"
                       "    if (endereco / 64 != ultima) {\n"
                       "        ultima = endereco / 64;\n"
                       "        linhas++;\n"
                       "    }\n"
                       "}\n"
                       "\n"
                       "int conta(void)\n"
                       "{\n"
                       "    int n = linhas;\n"
                       "    linhas = 0;\n"
                       "    ultima = -1;\n"
                       "    return n;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    conta(); // começa do zero\n"
                       "    for (int i = 0; i < 100; i++) {\n"
                       "        toca(i * 32); // structs de 32 bytes\n"
                       "    }\n"
                       "    printf(\"%d \", conta());\n"
                       "    for (int i = 0; i < 100; i++) {\n"
                       "        toca(i * 4); // um vetor só desse campo\n"
                       "    }\n"
                       "    printf(\"%d \", conta());\n"
                       "    for (int campo = 0; campo < 8; campo++) {\n"
                       "        toca(10 * 32 + campo * 4); // o rato 10, inteiro\n"
                       "    }\n"
                       "    printf(\"%d \", conta());\n"
                       "    for (int campo = 0; campo < 8; campo++) {\n"
                       "        toca(campo * 400 + 10 * 4); // cada campo no seu vetor\n"
                       "    }\n"
                       "    printf(\"%d\\n\", conta());\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int last;\n"
                          "static int lines;\n"
                          "\n"
                          "void touch(int address)\n"
                          "{\n"
                          "    if (address / 64 != last) {\n"
                          "        last = address / 64;\n"
                          "        lines++;\n"
                          "    }\n"
                          "}\n"
                          "\n"
                          "int count(void)\n"
                          "{\n"
                          "    int n = lines;\n"
                          "    lines = 0;\n"
                          "    last = -1;\n"
                          "    return n;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    count(); // starts from zero\n"
                          "    for (int i = 0; i < 100; i++) {\n"
                          "        touch(i * 32); // structs of 32 bytes\n"
                          "    }\n"
                          "    printf(\"%d \", count());\n"
                          "    for (int i = 0; i < 100; i++) {\n"
                          "        touch(i * 4); // an array of this field alone\n"
                          "    }\n"
                          "    printf(\"%d \", count());\n"
                          "    for (int field = 0; field < 8; field++) {\n"
                          "        touch(10 * 32 + field * 4); // rat 10, whole\n"
                          "    }\n"
                          "    printf(\"%d \", count());\n"
                          "    for (int field = 0; field < 8; field++) {\n"
                          "        touch(field * 400 + 10 * 4); // each field in its own array\n"
                          "    }\n"
                          "    printf(\"%d\\n\", count());\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Mantidos juntos, os vivos passam pelo cache sem buracos, e o laço nem precisa perguntar quem vive. "
                "Trocar com o último custa o mesmo com 10 ou com 1000 ratos, mas muda a ordem e os índices: quem "
                "guardou um índice de antes aponta para outro rato. Se outros pontos do programa guardam índices, "
                "use um número fixo por rato, como aqui, ou deixe os mortos no lugar.",
                "Kept together, the living pass through the cache with no gaps, and the loop does not even have to "
                "ask who is alive. Swapping with the last costs the same with 10 or with 1000 rats, but changes the "
                "order and the indexes: whoever kept an old index now points at another rat. If other parts of the "
                "program keep indexes, use a fixed number for each rat, as here, or leave the dead in place."},
        .mission = {
            .id = "mem_dense", .concept = CONCEPT_ARRAYS,
            .title = {"Sem lugares vazios", "No empty places"},
            .brief = {"Os vetores guardam o número e a vida de cada rato. Quando muitos morrem, o laço perde tempo "
                      "passando por eles. Escreva enterra(r), que tira todos os ratos com vida 0 ou menos, deixa os "
                      "vivos nas primeiras r->n posições e devolve quantos saíram. A ordem dos vivos não importa, "
                      "mas numero e vida de cada um devem continuar no mesmo índice.",
                      "The arrays keep the number and the health of each rat. When many die, the loop wastes time "
                      "going through them. Write enterra(r), which removes every rat with vida 0 or less, leaves "
                      "the living in the first r->n positions and returns how many left. The order of the living "
                      "does not matter, but numero and vida of each one must stay at the same index."},
            .hint = {"Copie o último rato para o lugar do morto e diminua r->n. Não avance i nessa volta: quem veio "
                     "do fim também pode estar morto.",
                     "Copy the last rat to the dead one's place and decrease r->n. Do not advance i on that turn: "
                     "the one that came from the end may be dead too."},
            .starter = "#include \"vivos.h\"\n"
                       "\n"
                       "int enterra(Vivos *r)\n"
                       "{\n"
                       "    return 0;\n"
                       "}\n",
            .function = "enterra",
            TRIAL(dense),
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
