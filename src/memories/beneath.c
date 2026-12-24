/* Chapter 02, Beneath the Stack: static memory, the stack and the heap. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_stack[MEMORIES_STACK] = {
    {
        .mode = MEM_LEARN,
        .why = {"Estática: dura o programa inteiro, com tamanho fixo. Pilha: dura o bloco, é barata, com pouco "
                "espaço. Heap: dura até o free, com o tamanho que você pedir. Comece pela pilha, e só passe ao heap "
                "quando o tamanho ou a duração pedirem.",
                "Static: lasts the whole program, with a fixed size. Stack: lasts the block, is cheap, with little "
                "room. Heap: lasts until free, with the size you ask for. Start with the stack, and only go to the "
                "heap when the size or the lifetime calls for it."},
        .mission = {
            .id = "mem_places", .concept = CONCEPT_HEAP,
            .title = {"Três moradas", "Three homes"},
            .brief = {"Uma variável estática, uma local e um bloco do heap. Rode e acompanhe no F3: quem aparece, "
                      "quando, e quem some sozinho.",
                      "A static variable, a local one and a block on the heap. Run it and follow with F3: who shows "
                      "up, when, and who goes away on its own."},
            .hint = {"Pare no passo em que visita está rodando e no passo seguinte à volta dela.",
                     "Stop at the step where visita is running and at the step after it returns."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "static int visitas = 0; // estática: vive do começo ao fim\n"
                       "\n"
                       "int *visita(int valor)\n"
                       "{\n"
                       "    int dobro = 2 * valor; // pilha: some quando visita volta\n"
                       "    int *lembranca = malloc(sizeof(int)); // heap: dura até o free\n"
                       "    if (lembranca != NULL) {\n"
                       "        *lembranca = dobro;\n"
                       "    }\n"
                       "    visitas++;\n"
                       "    return lembranca;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *a = visita(5);\n"
                       "    int *b = visita(8);\n"
                       "    if (a != NULL && b != NULL) {\n"
                       "        printf(\"%d %d %d\\n\", visitas, *a, *b);\n"
                       "    }\n"
                       "    free(a);\n"
                       "    free(b);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "static int visits = 0; // static: lives from start to end\n"
                          "\n"
                          "int *visita(int value)\n"
                          "{\n"
                          "    int twice = 2 * value; // stack: gone when visita returns\n"
                          "    int *memory = malloc(sizeof(int)); // heap: lasts until free\n"
                          "    if (memory != NULL) {\n"
                          "        *memory = twice;\n"
                          "    }\n"
                          "    visits++;\n"
                          "    return memory;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *a = visita(5);\n"
                          "    int *b = visita(8);\n"
                          "    if (a != NULL && b != NULL) {\n"
                          "        printf(\"%d %d %d\\n\", visits, *a, *b);\n"
                          "    }\n"
                          "    free(a);\n"
                          "    free(b);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Uma static dentro da função guarda estado entre as chamadas. É prática para contadores e reservas "
                "fixas. O preço: há uma só para o programa todo. Duas threads, ou dois usos ao mesmo tempo, mexem "
                "na mesma. Quando cada uso precisa do seu estado, receba-o por parâmetro.",
                "A static inside the function keeps state between calls. It is handy for counters and fixed "
                "reserves. The price: there is a single one for the whole program. Two threads, or two uses at "
                "once, touch the same one. When each use needs its own state, take it as a parameter."},
        .mission = {
            .id = "mem_static_count", .concept = CONCEPT_FUNCTIONS,
            .title = {"Quem lembra", "Who remembers"},
            .brief = {"conta tem duas variáveis, e só uma é static. O programa a chama três vezes. Quais são os "
                      "seis números?",
                      "count has two variables, and only one is static. The program calls it three times. What are "
                      "the six numbers?"},
            .hint = {"O valor inicial de uma static é dado uma vez, antes de tudo. O de uma local, a cada chamada.",
                     "The initial value of a static is given once, before everything. That of a local, at each "
                     "call."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "void conta(void)\n"
                       "{\n"
                       "    static int total = 10;\n"
                       "    int vez = 10;\n"
                       "    total++;\n"
                       "    vez++;\n"
                       "    printf(\"%d %d \", total, vez);\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    conta();\n"
                       "    conta();\n"
                       "    conta();\n"
                       "    printf(\"\\n\");\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "void count(void)\n"
                          "{\n"
                          "    static int total = 10;\n"
                          "    int turn = 10;\n"
                          "    total++;\n"
                          "    turn++;\n"
                          "    printf(\"%d %d \", total, turn);\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    count();\n"
                          "    count();\n"
                          "    count();\n"
                          "    printf(\"\\n\");\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Aqui a RatVM para na hora. Em C, isso é comportamento indefinido, e às vezes parece funcionar até "
                "a chamada seguinte ocupar o lugar. Com o tamanho conhecido, prefira que quem chama passe o vetor: "
                "não há free a esquecer. Use malloc se só a função souber o tamanho.",
                "Here the RatVM stops right away. In C this is undefined behavior, and it sometimes seems to work "
                "until the next call takes the place. With a known size, prefer that the caller passes the array: "
                "there is no free to forget. Use malloc if only the function knows the size."},
        .mission = {
            .id = "mem_dead_frame", .concept = CONCEPT_FUNCTIONS,
            .title = {"O quarto desmontado", "The room taken down"},
            .brief = {"quadrados devia entregar os quadrados de 1 a 5 vezes um número. O programa lê o número e "
                      "mostra os cinco. A máquina para na primeira leitura do resultado.\n"
                      "Entrada 2 → 2 8 18 32 50",
                      "quadrados should hand over the squares of 1 to 5 times a number. The program reads the "
                      "number and prints the five. The machine stops at the first read of the result.\n"
                      "Input 2 → 2 8 18 32 50"},
            .hint = {"v mora no quadro de quadrados, que acaba no return. Alguém que viva mais precisa ser o dono: "
                     "quem chama, ou o heap.",
                     "v lives in the frame of quadrados, which ends at the return. Someone who lives longer must "
                     "own it: the caller, or the heap."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int *quadrados(int vezes)\n"
                       "{\n"
                       "    int v[5];\n"
                       "    for (int i = 0; i < 5; i++) {\n"
                       "        v[i] = vezes * (i + 1) * (i + 1);\n"
                       "    }\n"
                       "    return v;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *q = quadrados(ler());\n"
                       "    for (int i = 0; i < 5; i++) {\n"
                       "        printf(\"%d \", q[i]);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int *quadrados(int times)\n"
                          "{\n"
                          "    int v[5];\n"
                          "    for (int i = 0; i < 5; i++) {\n"
                          "        v[i] = times * (i + 1) * (i + 1);\n"
                          "    }\n"
                          "    return v;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *q = quadrados(ler());\n"
                          "    for (int i = 0; i < 5; i++) {\n"
                          "        printf(\"%d \", q[i]);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_dead_frame_make, .expect = trial_dead_frame_expect,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_LINE,
        .why = {"Cada chamada deixa um quadro na pilha, com os parâmetros e as locais. Num PC a pilha costuma ter "
                "de 1 a 8 MB, e estourá-la derruba o programa. Recursão vai bem quando a profundidade é pequena, "
                "como numa árvore equilibrada. Para uma lista longa, use um laço.",
                "Each call leaves a frame on the stack, with the parameters and the locals. On a PC the stack "
                "usually has 1 to 8 MB, and overflowing it brings the program down. Recursion does well when the "
                "depth is small, as in a balanced tree. For a long list, use a loop."},
        .mission = {
            .id = "mem_deep", .concept = CONCEPT_FUNCTIONS,
            .title = {"Fundo demais", "Too deep"},
            .brief = {"desce chama a si mesma até n chegar a 0, e cada chamada espera a de dentro terminar. A RatVM "
                      "aceita até 48 chamadas aninhadas. A primeira descida cabe, e a segunda não. Em que linha a "
                      "máquina para?",
                      "descend calls itself until n gets to 0, and each call waits for the inner one to end. The "
                      "RatVM accepts up to 48 nested calls. The first descent fits, and the second does not. On "
                      "which line does the machine stop?"},
            .hint = {"Não é na linha da main: quem pede a chamada que não cabe é a própria desce.",
                     "It is not on the line in main: the one asking for the call that does not fit is descend "
                     "itself."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int desce(int n)\n"
                       "{\n"
                       "    if (n == 0) {\n"
                       "        return 0;\n"
                       "    }\n"
                       "    return 1 + desce(n - 1);\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    printf(\"%d\\n\", desce(30));\n"
                       "    printf(\"%d\\n\", desce(300));\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int descend(int n)\n"
                          "{\n"
                          "    if (n == 0) {\n"
                          "        return 0;\n"
                          "    }\n"
                          "    return 1 + descend(n - 1);\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    printf(\"%d\\n\", descend(30));\n"
                          "    printf(\"%d\\n\", descend(300));\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Memória estática não falha durante a execução: ou o programa cabe, ou nem começa. Por isso é comum "
                "em aparelhos pequenos e em sistemas críticos. Ela custa um limite escolhido antes, e fica ocupada "
                "mesmo quando ninguém usa.",
                "Static memory does not fail at run time: either the program fits, or it does not even start. That "
                "is why it is common in small devices and in critical systems. It costs a limit chosen beforehand, "
                "and it stays taken even when nobody uses it."},
        .mission = {
            .id = "mem_history", .concept = CONCEPT_ARRAYS,
            .title = {"Memória fixa", "Fixed memory"},
            .brief = {"O aparelho da entrada não tem heap. Escreva duas funções que lembram os 8 últimos valores, "
                      "em memória estática:\n"
                      "- registra(valor) guarda mais um. Com 8 guardados, o mais velho dá o lugar.\n"
                      "- lembra(k) devolve o valor de k registros atrás: 0 é o último. Se ele não existe ou já foi "
                      "esquecido, devolve -1.",
                      "The device at the entrance has no heap. Write two functions that remember the last 8 values, "
                      "in static memory:\n"
                      "- registra(valor) keeps one more. With 8 kept, the oldest gives up its place.\n"
                      "- lembra(k) returns the value from k records ago: 0 is the last one. If it does not exist or "
                      "was already forgotten, it returns -1."},
            .hint = {"Um vetor static de 8 e um contador static de registros. O registro número t vai para a "
                     "posição t % 8.",
                     "A static array of 8 and a static counter of records. Record number t goes to position t % 8."},
            .starter = "void registra(int valor)\n"
                       "{\n"
                       "}\n"
                       "\n"
                       "int lembra(int k)\n"
                       "{\n"
                       "    return -1;\n"
                       "}\n",
            .function = "registra",
            TRIAL(history),
        },
    },
    {
        .mode = MEM_OPTIMIZE,
        .max_requests = 1,
        .why = {"Reservar na pilha é só mover um marcador, e a devolução é automática. Para um rascunho pequeno, de "
                "tamanho conhecido, que morre com a função, não há motivo para usar o heap. Um rascunho de "
                "megabytes é outra história: a pilha pode não aguentar.",
                "Reserving on the stack only moves a marker, and giving back is automatic. For a small scratch area "
                "of known size, that dies with the function, there is no reason to use the heap. A scratch area of "
                "megabytes is another story: the stack may not hold it."},
        .mission = {
            .id = "mem_scratch", .concept = CONCEPT_HEAP,
            .title = {"Rascunho na pilha", "Scratch on the stack"},
            .brief = {"O programa lê n e n números, e mostra a soma dos dígitos de cada um. Está certo, mas pede ao "
                      "heap um rascunho por número. Faça com um pedido no máximo.\n"
                      "Entrada 2 123 40 → 6 4",
                      "The program reads n and n numbers, and prints the sum of the digits of each one. It is "
                      "right, but asks the heap for a scratch area per number. Do it with one request at most.\n"
                      "Input 2 123 40 → 6 4"},
            .hint = {"Um int tem no máximo 10 dígitos: o tamanho do rascunho é pequeno e conhecido.",
                     "An int has at most 10 digits: the size of the scratch area is small and known."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int soma_digitos(int x)\n"
                       "{\n"
                       "    int *digitos = malloc(10 * sizeof(int));\n"
                       "    if (digitos == NULL) {\n"
                       "        return -1;\n"
                       "    }\n"
                       "    int n = 0;\n"
                       "    int soma = 0;\n"
                       "    while (x > 0) {\n"
                       "        digitos[n] = x % 10;\n"
                       "        n++;\n"
                       "        x /= 10;\n"
                       "    }\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        soma += digitos[i];\n"
                       "    }\n"
                       "    free(digitos);\n"
                       "    return soma;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        printf(\"%d \", soma_digitos(ler()));\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int digit_sum(int x)\n"
                          "{\n"
                          "    int *digits = malloc(10 * sizeof(int));\n"
                          "    if (digits == NULL) {\n"
                          "        return -1;\n"
                          "    }\n"
                          "    int n = 0;\n"
                          "    int sum = 0;\n"
                          "    while (x > 0) {\n"
                          "        digits[n] = x % 10;\n"
                          "        n++;\n"
                          "        x /= 10;\n"
                          "    }\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        sum += digits[i];\n"
                          "    }\n"
                          "    free(digits);\n"
                          "    return sum;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        printf(\"%d \", digit_sum(ler()));\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_scratch_make, .expect = trial_scratch_expect,
        },
    },
};
