/* Chapter 11, The Arena: the Arena Allocator. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_arena[MEMORIES_ARENA] = {
    {
        .mode = MEM_LEARN,
        .why = {"Alocar virou uma soma, e devolver tudo, uma atribuição. O que se perde é devolver um pedaço só: serve "
                "quando muita coisa morre junta, como tudo o que vale por um quadro ou por um turno.",
                "Allocating became an addition, and giving everything back, an assignment. What you lose is giving back "
                "a single piece: it suits things that die together, such as whatever lasts one frame or one turn."},
        .mission = {
            .id = "mem_bump", .concept = CONCEPT_HEAP,
            .title = {"Só avançar", "Only forward"},
            .brief = {"Uma arena é uma região grande e um número que diz quanto já foi usado. Rode com F5 e avance com PgDn "
                      "até o fim, olhando a.usado. O inspetor fica em zero: a região é um vetor estático, e malloc nem aparece.",
                      "An arena is a large region and a number that says how much of it is used. Run with F5 and step with "
                      "PgDn to the end, watching a.usado. The inspector stays at zero: the region is a static array, and "
                      "malloc is not even here."},
            .hint = {"Vá até o último passo. Repare que devolver tudo é uma única atribuição.",
                     "Go to the last step. Notice that giving everything back is a single assignment."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "typedef struct {\n"
                       "    char *base;\n"
                       "    int capacidade;\n"
                       "    int usado;\n"
                       "} Arena;\n"
                       "\n"
                       "static char area[64]; // a região: nenhum malloc\n"
                       "\n"
                       "void *pede(Arena *a, int bytes)\n"
                       "{\n"
                       "    if (bytes > a->capacidade - a->usado) {\n"
                       "        return NULL; // não cabe\n"
                       "    }\n"
                       "    void *p = a->base + a->usado;\n"
                       "    a->usado += bytes; // alocar é avançar\n"
                       "    return p;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    Arena a = {area, sizeof(area), 0};\n"
                       "    int *x = pede(&a, 2 * sizeof(int));\n"
                       "    int *y = pede(&a, sizeof(int));\n"
                       "    x[0] = 1;\n"
                       "    x[1] = 2;\n"
                       "    *y = 3;\n"
                       "    printf(\"%d %d\\n\", x[0] + x[1] + *y, a.usado);\n"
                       "    a.usado = 0; // devolve tudo de uma vez\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "typedef struct {\n"
                          "    char *base;\n"
                          "    int capacidade; // capacity\n"
                          "    int usado;      // used\n"
                          "} Arena;\n"
                          "\n"
                          "static char area[64]; // the region: no malloc at all\n"
                          "\n"
                          "void *take(Arena *a, int bytes)\n"
                          "{\n"
                          "    if (bytes > a->capacidade - a->usado) {\n"
                          "        return NULL; // does not fit\n"
                          "    }\n"
                          "    void *p = a->base + a->usado;\n"
                          "    a->usado += bytes; // allocating is moving forward\n"
                          "    return p;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    Arena a = {area, sizeof(area), 0};\n"
                          "    int *x = take(&a, 2 * sizeof(int));\n"
                          "    int *y = take(&a, sizeof(int));\n"
                          "    x[0] = 1;\n"
                          "    x[1] = 2;\n"
                          "    *y = 3;\n"
                          "    printf(\"%d %d\\n\", x[0] + x[1] + *y, a.usado);\n"
                          "    a.usado = 0; // gives everything back at once\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"0 + 5 = 5; 8 + 4 = 12; 12 + 1 = 13; 16 + 8 = 24. Foram pedidos 18 bytes, e 6 viraram enchimento. "
                "Alinhar custa espaço, mas um int fora do múltiplo certo é comportamento indefinido.",
                "0 + 5 = 5; 8 + 4 = 12; 12 + 1 = 13; 16 + 8 = 24. 18 bytes were asked for, and 6 became filler. "
                "Alignment costs space, but an int off its proper multiple is undefined behavior."},
        .mission = {
            .id = "mem_padding", .concept = CONCEPT_HEAP,
            .title = {"Bytes de enchimento", "Filler bytes"},
            .brief = {"Esta arena começa cada pedaço num múltiplo de 4, para que um int possa morar ali. Sem rodar: que número "
                      "o programa mostra?",
                      "This arena starts each piece at a multiple of 4, so that an int can live there. Without running it: "
                      "what number does the program print?"},
            .hint = {"Arredonde usado para cima antes de cada pedido e só então some: 0 + 5, depois 8 + 4...",
                     "Round usado up before each request and only then add: 0 + 5, then 8 + 4..."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int usado = 0;\n"
                       "\n"
                       "int pede(int bytes)\n"
                       "{\n"
                       "    int inicio = (usado + 3) / 4 * 4;\n"
                       "    usado = inicio + bytes;\n"
                       "    return inicio;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    pede(5);\n"
                       "    pede(4);\n"
                       "    pede(1);\n"
                       "    pede(8);\n"
                       "    printf(\"%d\\n\", usado);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int usado = 0; // used\n"
                          "\n"
                          "int take(int bytes)\n"
                          "{\n"
                          "    int start = (usado + 3) / 4 * 4;\n"
                          "    usado = start + bytes;\n"
                          "    return start;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    take(5);\n"
                          "    take(4);\n"
                          "    take(1);\n"
                          "    take(8);\n"
                          "    printf(\"%d\\n\", usado);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Três passos: alinhar, conferir, avançar. Não há busca, então o custo é o mesmo com dez ou com dez mil "
                "pedaços. Para guardar qualquer tipo num compilador real, alinhe por _Alignof(max_align_t) e garanta que "
                "a própria região também esteja alinhada.",
                "Three steps: align, check, move forward. There is no search, so the cost is the same with ten or ten "
                "thousand pieces. To hold any type on a real compiler, align to _Alignof(max_align_t) and make sure the "
                "region itself is aligned too."},
        .mission = {
            .id = "mem_arena_alloc", .concept = CONCEPT_HEAP,
            .title = {"Arena Allocator", "Arena Allocator"},
            .brief = {"Escreva arena_alloc(a, bytes). Cada pedaço começa num múltiplo de 4, contado a partir de base. Se não "
                      "couber até capacidade, devolva NULL e deixe usado como estava. A Arena tem base, capacidade e usado.\n"
                      "A prova mostra onde cada pedaço começou.",
                      "Write arena_alloc(a, bytes). Each piece starts at a multiple of 4, counted from base. If it does not "
                      "fit within capacidade, return NULL and leave usado as it was. The Arena has base, capacidade and usado.\n"
                      "The trial prints where each piece started."},
            .hint = {"int inicio = (a->usado + 3) / 4 * 4; confira inicio + bytes contra a->capacidade antes de mudar "
                     "a->usado.",
                     "int start = (a->usado + 3) / 4 * 4; check start + bytes against a->capacidade before changing a->usado."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"arena.h\"\n"
                       "\n"
                       "void *arena_alloc(Arena *a, int bytes)\n"
                       "{\n"
                       "    // 1. alinhe o início em 4\n"
                       "    // 2. confira se cabe\n"
                       "    // 3. avance e devolva o endereço\n"
                       "    return NULL;\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include \"arena.h\"\n"
                          "\n"
                          "void *arena_alloc(Arena *a, int bytes)\n"
                          "{\n"
                          "    // 1. align the start to 4\n"
                          "    // 2. check that it fits\n"
                          "    // 3. move forward and return the address\n"
                          "    return NULL;\n"
                          "}\n",
            .function = "arena_alloc",
            TRIAL(alloc),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Com marcas, a arena devolve por etapas, da última para a primeira, como a pilha de chamadas. Serve para "
                "rascunho: marque, trabalhe, volte. Os endereços entregues depois da marca morrem, e nenhum aviso "
                "aparece num computador comum.",
                "With marks, the arena gives memory back in stages, last to first, like the call stack. It suits scratch "
                "work: mark, work, go back. The addresses handed out after the mark are dead, and no warning appears on "
                "an ordinary computer."},
        .mission = {
            .id = "mem_marks", .concept = CONCEPT_HEAP,
            .title = {"Marcas no caminho", "Marks along the way"},
            .brief = {"Escreva arena_marca(a), que devolve onde a arena está, e arena_volta(a, marca), que descarta tudo o que "
                      "veio depois da marca. Uma marca negativa ou à frente do uso atual não muda nada. A prova mostra usado a "
                      "cada passo.",
                      "Write arena_marca(a), which returns where the arena is, and arena_volta(a, marca), which discards "
                      "everything that came after the mark. A mark that is negative or ahead of the current use changes "
                      "nothing. The trial prints usado at each step."},
            .hint = {"A marca é o próprio usado. Em arena_volta: if (marca >= 0 && marca <= a->usado) { a->usado = marca; }",
                     "The mark is usado itself. In arena_volta: if (marca >= 0 && marca <= a->usado) { a->usado = marca; }"},
            .starter = "#include \"arena.h\"\n"
                       "\n"
                       "int arena_marca(Arena *a)\n"
                       "{\n"
                       "    // devolva a posição atual\n"
                       "    return 0;\n"
                       "}\n"
                       "\n"
                       "void arena_volta(Arena *a, int marca)\n"
                       "{\n"
                       "    // volte, se a marca for válida\n"
                       "}\n",
            .starter_en = "#include \"arena.h\"\n"
                          "\n"
                          "int arena_marca(Arena *a)\n"
                          "{\n"
                          "    // return the current position\n"
                          "    return 0;\n"
                          "}\n"
                          "\n"
                          "void arena_volta(Arena *a, int marca)\n"
                          "{\n"
                          "    // go back, if the mark is valid\n"
                          "}\n",
            .function = "arena_volta",
            TRIAL(mark),
        },
    },
    {
        .mode = MEM_OPTIMIZE,
        .max_requests = 1,
        .why = {"Um pedido, um free, e os nós ficam vizinhos, o que costuma ajudar o cache. Em troca, não dá para "
                "devolver um nó no meio do caminho. Se eles nascem e morrem em momentos diferentes, malloc por nó ou um "
                "pool servem melhor.",
                "One request, one free, and the nodes sit side by side, which tends to help the cache. In exchange, you "
                "cannot give back one node along the way. If they are born and die at different times, a malloc per node "
                "or a pool suits better."},
        .mission = {
            .id = "mem_one_lease", .concept = CONCEPT_HEAP,
            .title = {"Um aluguel só", "A single lease"},
            .brief = {"O programa monta uma lista e a mostra do último ao primeiro. Está certo, mas cada nó é um malloc e um "
                      "free. Todos os nós morrem juntos: tire-os de uma região só. Use no máximo 1 pedido ao heap.\n"
                      "Entrada 3 1 2 3 → 3 2 1",
                      "The program builds a list and prints it from last to first. It is right, but each node is one malloc "
                      "and one free. All the nodes die together: take them from a single region. Use at most 1 request to the "
                      "heap.\n"
                      "Input 3 1 2 3 → 3 2 1"},
            .hint = {"Peça n * sizeof(struct No) de uma vez. O nó i é &nos[i], e no fim basta um free(nos).",
                     "Ask for n * sizeof(struct Node) at once. Node i is &nodes[i], and at the end a single free(nodes) is "
                     "enough."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "struct No {\n"
                       "    int valor;\n"
                       "    struct No *prox;\n"
                       "};\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    struct No *lista = NULL;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        struct No *novo = malloc(sizeof(struct No));\n"
                       "        if (novo == NULL) {\n"
                       "            return 1;\n"
                       "        }\n"
                       "        novo->valor = ler();\n"
                       "        novo->prox = lista;\n"
                       "        lista = novo;\n"
                       "    }\n"
                       "    for (struct No *p = lista; p != NULL; p = p->prox) {\n"
                       "        printf(\"%d \", p->valor);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    while (lista != NULL) {\n"
                       "        struct No *prox = lista->prox;\n"
                       "        free(lista);\n"
                       "        lista = prox;\n"
                       "    }\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "struct Node {\n"
                          "    int value;\n"
                          "    struct Node *next;\n"
                          "};\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    struct Node *list = NULL;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        struct Node *fresh = malloc(sizeof(struct Node));\n"
                          "        if (fresh == NULL) {\n"
                          "            return 1;\n"
                          "        }\n"
                          "        fresh->value = ler();\n"
                          "        fresh->next = list;\n"
                          "        list = fresh;\n"
                          "    }\n"
                          "    for (struct Node *p = list; p != NULL; p = p->next) {\n"
                          "        printf(\"%d \", p->value);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    while (list != NULL) {\n"
                          "        struct Node *next = list->next;\n"
                          "        free(list);\n"
                          "        list = next;\n"
                          "    }\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_nodes_make, .expect = trial_nodes_expect,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"O pico diz de que tamanho a arena precisa ser: 88 bytes bastam para os três quadros, embora a soma "
                "dos pedidos seja 184. Meça o pico em partidas de verdade e deixe folga. O que precisa durar mais "
                "que um quadro não mora aqui.",
                "The peak says how large the arena must be: 88 bytes are enough for the three frames, although the "
                "requests add up to 184. Measure the peak in real matches and leave some slack. What must outlive a "
                "frame does not live here."},
        .mission = {
            .id = "mem_frames", .concept = CONCEPT_HEAP,
            .title = {"Um quadro de cada vez", "One frame at a time"},
            .brief = {"Um jogo limpa a arena no fim de cada quadro. Sem rodar: quais são os quatro números? Os três "
                      "primeiros dizem quanto cada quadro usou, e o último, o maior uso.",
                      "A game clears the arena at the end of each frame. Without running it: what are the four "
                      "numbers? The first three say how much each frame used, and the last one, the highest use."},
            .hint = {"Cada quadro começa em 0, soma 8 e depois 16 por rato. pico só muda quando usado passa dele.",
                     "Each frame starts at 0, adds 8 and then 16 per rat. pico only changes when usado goes past "
                     "it."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int usado = 0;\n"
                       "static int pico = 0;\n"
                       "\n"
                       "void pede(int bytes)\n"
                       "{\n"
                       "    usado += bytes;\n"
                       "    if (usado > pico) {\n"
                       "        pico = usado;\n"
                       "    }\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int ratos[3] = {3, 5, 2};\n"
                       "    for (int quadro = 0; quadro < 3; quadro++) {\n"
                       "        pede(8);\n"
                       "        for (int i = 0; i < ratos[quadro]; i++) {\n"
                       "            pede(16);\n"
                       "        }\n"
                       "        printf(\"%d \", usado);\n"
                       "        usado = 0; // fim do quadro\n"
                       "    }\n"
                       "    printf(\"%d\\n\", pico);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int usado = 0;\n"
                          "static int pico = 0;\n"
                          "\n"
                          "void take(int bytes)\n"
                          "{\n"
                          "    usado += bytes;\n"
                          "    if (usado > pico) {\n"
                          "        pico = usado;\n"
                          "    }\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int rats[3] = {3, 5, 2};\n"
                          "    for (int frame = 0; frame < 3; frame++) {\n"
                          "        take(8);\n"
                          "        for (int i = 0; i < rats[frame]; i++) {\n"
                          "            take(16);\n"
                          "        }\n"
                          "        printf(\"%d \", usado);\n"
                          "        usado = 0; // end of the frame\n"
                          "    }\n"
                          "    printf(\"%d\\n\", pico);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Na arena, a vida de um pedaço acaba quando o marcador volta, mesmo que o endereço ainda exista. "
                "Uma regra que evita isto: quem marca é quem volta, e só para rascunho próprio. O resultado vai "
                "para uma arena de quem chamou.",
                "In an arena, the life of a piece ends when the marker goes back, even if the address still exists. "
                "A rule that avoids this: whoever marks is the one who goes back, and only for their own scratch "
                "work. The result goes to an arena of the caller's."},
        .mission = {
            .id = "mem_escaped", .concept = CONCEPT_HEAP,
            .title = {"O endereço que escapou", "The address that escaped"},
            .brief = {"dobros devolve um vetor novo, tirado da arena. O programa lê n e n valores, e deve mostrar "
                      "os dobros e, na outra linha, os dobros dos dobros. As duas linhas saem iguais, e a RatVM não "
                      "acusa nada: para ela, a região continua viva.\n"
                      "Entrada 3 1 2 3 → 2 4 6 e 4 8 12",
                      "dobros returns a new array, taken from the arena. The program reads n and n values, and must "
                      "print the doubles and, on the other line, the doubles of the doubles. Both lines come out "
                      "the same, and the RatVM reports nothing: to it, the region is still alive.\n"
                      "Input 3 1 2 3 → 2 4 6 and 4 8 12"},
            .hint = {"Depois de voltar à marca, o pedido seguinte recebe o mesmo lugar. Quem devolve um endereço da "
                     "arena não pode voltar para antes dele.",
                     "After going back to the mark, the next request gets the same place. Whoever returns an "
                     "address from the arena cannot go back to before it."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "static int area[64];\n"
                       "static int usado = 0;\n"
                       "\n"
                       "int *pede(int n)\n"
                       "{\n"
                       "    int *p = area + usado;\n"
                       "    usado += n;\n"
                       "    return p;\n"
                       "}\n"
                       "\n"
                       "int *dobros(int *v, int n)\n"
                       "{\n"
                       "    int marca = usado;\n"
                       "    int *d = pede(n);\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        d[i] = 2 * v[i];\n"
                       "    }\n"
                       "    usado = marca; // devolve o rascunho\n"
                       "    return d;\n"
                       "}\n"
                       "\n"
                       "void mostra(int *v, int n)\n"
                       "{\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        printf(\"%d \", v[i]);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    int *v = pede(n);\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        v[i] = ler();\n"
                       "    }\n"
                       "    int *a = dobros(v, n);\n"
                       "    int *b = dobros(a, n);\n"
                       "    mostra(a, n);\n"
                       "    mostra(b, n);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "static int area[64];\n"
                          "static int usado = 0;\n"
                          "\n"
                          "int *take(int n)\n"
                          "{\n"
                          "    int *p = area + usado;\n"
                          "    usado += n;\n"
                          "    return p;\n"
                          "}\n"
                          "\n"
                          "int *dobros(int *v, int n)\n"
                          "{\n"
                          "    int mark = usado;\n"
                          "    int *d = take(n);\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        d[i] = 2 * v[i];\n"
                          "    }\n"
                          "    usado = mark; // gives the scratch work back\n"
                          "    return d;\n"
                          "}\n"
                          "\n"
                          "void show(int *v, int n)\n"
                          "{\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        printf(\"%d \", v[i]);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    int *v = take(n);\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        v[i] = ler();\n"
                          "    }\n"
                          "    int *a = dobros(v, n);\n"
                          "    int *b = dobros(a, n);\n"
                          "    show(a, n);\n"
                          "    show(b, n);\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_escaped_make, .expect = trial_escaped_expect,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"A arena deixa de ter um limite fixo, e os endereços já entregues não mudam, ao contrário do que "
                "faria realloc. O custo é a sobra no fim de cada bloco. Quando se conhece o pico, uma região só "
                "continua mais simples.",
                "The arena no longer has a fixed limit, and the addresses already handed out do not change, unlike "
                "what realloc would do. The cost is the leftover at the end of each block. When the peak is known, "
                "a single region is still simpler."},
        .mission = {
            .id = "mem_chain", .concept = CONCEPT_HEAP,
            .title = {"Arena que cresce", "An arena that grows"},
            .brief = {"Escreva arena_pede(a, n), que entrega n casas do bloco atual, e arena_solta(a). Se o pedido "
                      "não couber nas 16 casas do bloco, peça outro Bloco a malloc e ligue-o ao anterior por prox. "
                      "arena_solta libera todos os blocos e deixa atual em NULL. n nunca passa de 16.\n"
                      "A prova conta os blocos e soma o que foi escrito.",
                      "Write arena_pede(a, n), which hands out n cells of the current block, and arena_solta(a). If "
                      "the request does not fit in the block's 16 cells, ask malloc for another Bloco and link it "
                      "to the previous one through prox. arena_solta frees every block and leaves atual at NULL. n "
                      "never goes past 16.\n"
                      "The trial counts the blocks and adds up what was written."},
            .hint = {"Se a->atual == NULL ou a->atual->usado + n > 16: novo->prox = a->atual, novo->usado = 0, "
                     "a->atual = novo. Ao soltar, leia prox antes do free.",
                     "If a->atual == NULL or a->atual->usado + n > 16: fresh->prox = a->atual, fresh->usado = 0, "
                     "a->atual = fresh. When releasing, read prox before the free."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"arena.h\"\n"
                       "\n"
                       "int *arena_pede(Arena *a, int n)\n"
                       "{\n"
                       "    // 1. se não couber no bloco atual, comece outro\n"
                       "    // 2. entregue as próximas n casas\n"
                       "    return NULL;\n"
                       "}\n"
                       "\n"
                       "void arena_solta(Arena *a)\n"
                       "{\n"
                       "    // libere bloco por bloco\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include \"arena.h\"\n"
                          "\n"
                          "int *arena_pede(Arena *a, int n)\n"
                          "{\n"
                          "    // 1. if it does not fit in the current block, start another\n"
                          "    // 2. hand out the next n cells\n"
                          "    return NULL;\n"
                          "}\n"
                          "\n"
                          "void arena_solta(Arena *a)\n"
                          "{\n"
                          "    // free block by block\n"
                          "}\n",
            .function = "arena_pede",
            TRIAL(chain),
        },
    },
};
