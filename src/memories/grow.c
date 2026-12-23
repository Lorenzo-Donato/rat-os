/* Chapter 06, Growing Pains: realloc. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "memories/exercises.h"

/* --- endereço antigo ------------------------------------------------------------ */

/* n numbers and then one more. */
static void extra_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {3, 1, 2, 3, 10}}, {3, {1, 5, -5}}, {4, {2, 0, 0, 7}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 18), -30, 60);
        case_add(in, case_pick(rng, -30, 60));
    }
}

static void extra_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "%d\n", sum);
}

/* --- até o zero ----------------------------------------------------------------- */

/* Numbers other than zero, and the zero that ends them. The fourth case is
 * long: growing one place at a time shows its price there. */
static void until_zero_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {7, 8, 9, 0}}, {1, {0}}, {2, {-4, 0}}};
    if (!FIXED(cases, i, in)) {
        int n = i == 3 ? 22 : case_pick(rng, 1, 22);
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, 1, 90));
        }
        case_add(in, 0);
    }
}

static void until_zero_expect(const MissionInput *in, char *out, size_t size)
{
    int n = in->count - 1;
    int used = snprintf(out, size, "%d", n);
    for (int i = n - 1; i >= 0; i--) {
        used += snprintf(out + used, size - (size_t)used, " %d", (int)in->v[i]);
    }
    snprintf(out + used, size - (size_t)used, "\n");
}

/* --- recusa --------------------------------------------------------------------- */

/* n, the size asked for, and n numbers. Some sizes are far beyond the heap. */
static void raise_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {3, 6, 1, 2, 3}}, {4, {2, 50000, 4, 5}}, {3, {1, 9000, -7}}};
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 1, 16);
        case_add(in, n);
        case_add(in, case_pick(rng, 0, 1) == 0 ? case_pick(rng, 8000, 90000) : case_pick(rng, n, 40));
        for (int k = 0; k < n; k++) {
            case_add(in, case_pick(rng, -30, 60));
        }
    }
}

static void raise_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 2; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "%d\n", sum);
}

const MemoryExercise memories_grow[MEMORIES_GROW] = {
    {
        .mode = MEM_LEARN,
        .why = {"realloc devolve onde o bloco está agora. Às vezes ele cresce no lugar, às vezes muda. A RatVM sempre "
                "muda, para que o programa não dependa da sorte. O começo do conteúdo é preservado, e o que foi "
                "acrescentado é lixo.",
                "realloc returns where the block is now. Sometimes it grows in place, sometimes it moves. The RatVM "
                "always moves it, so that the program does not depend on luck. The beginning of the contents is kept, "
                "and what was added is garbage."},
        .mission = {
            .id = "mem_move", .concept = CONCEPT_HEAP,
            .title = {"Mudança de endereço", "Moving out"},
            .brief = {"Rode com F5 e avance com PgDn até o fim. Em F3, compare o endereço do bloco antes e depois do realloc: "
                      "os valores foram junto, o endereço não ficou. F4 mostra o pedido e a devolução.",
                      "Run with F5 and step with PgDn to the end. In F3, compare the block's address before and after realloc: "
                      "the values came along, the address did not stay. F4 shows the request and the release."},
            .hint = {"Vá até o último passo. O inspetor marca o pico: por um instante, os dois blocos existem.",
                     "Go to the last step. The inspector keeps the peak: for a moment, both blocks exist."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *v = malloc(2 * sizeof(int));\n"
                       "    if (v == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    v[0] = 1;\n"
                       "    v[1] = 2;\n"
                       "    int *maior = realloc(v, 4 * sizeof(int));\n"
                       "    if (maior == NULL) { // recusado: v continua valendo\n"
                       "        free(v);\n"
                       "        return 1;\n"
                       "    }\n"
                       "    v = maior; // daqui em diante, só o endereço novo\n"
                       "    v[2] = 3;\n"
                       "    v[3] = 4;\n"
                       "    printf(\"%d\\n\", v[0] + v[1] + v[2] + v[3]);\n"
                       "    free(v);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *v = malloc(2 * sizeof(int));\n"
                          "    if (v == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    v[0] = 1;\n"
                          "    v[1] = 2;\n"
                          "    int *bigger = realloc(v, 4 * sizeof(int));\n"
                          "    if (bigger == NULL) { // refused: v is still good\n"
                          "        free(v);\n"
                          "        return 1;\n"
                          "    }\n"
                          "    v = bigger; // from here on, only the new address\n"
                          "    v[2] = 3;\n"
                          "    v[3] = 4;\n"
                          "    printf(\"%d\\n\", v[0] + v[1] + v[2] + v[3]);\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Ao encolher para dois inteiros, 30 e 40 se perderam. Ao crescer para três, a última casa voltou como "
                "lixo, e o programa só pôde mostrá-la porque escreveu 1 antes.",
                "Shrinking to two integers lost 30 and 40. Growing to three brought the last cell back as garbage, and "
                "the program could only print it because it wrote 1 first."},
        .mission = {
            .id = "mem_shrink", .concept = CONCEPT_HEAP,
            .title = {"Encolher e crescer", "Shrink and grow"},
            .brief = {"Sem rodar: o que este programa mostra? Acompanhe o tamanho do bloco a cada realloc.",
                      "Without running it: what does this program print? Follow the size of the block at each realloc."},
            .hint = {"realloc preserva o começo do bloco, até o menor dos dois tamanhos. O que foi cortado não volta.",
                     "realloc keeps the beginning of the block, up to the smaller of the two sizes. What was cut does not "
                     "come back."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *v = malloc(4 * sizeof(int));\n"
                       "    for (int i = 0; i < 4; i++) {\n"
                       "        v[i] = (i + 1) * 10;\n"
                       "    }\n"
                       "    v = realloc(v, 2 * sizeof(int));\n"
                       "    v = realloc(v, 3 * sizeof(int));\n"
                       "    v[2] = 1;\n"
                       "    printf(\"%d %d %d\\n\", v[0], v[1], v[2]);\n"
                       "    free(v);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *v = malloc(4 * sizeof(int));\n"
                          "    for (int i = 0; i < 4; i++) {\n"
                          "        v[i] = (i + 1) * 10;\n"
                          "    }\n"
                          "    v = realloc(v, 2 * sizeof(int));\n"
                          "    v = realloc(v, 3 * sizeof(int));\n"
                          "    v[2] = 1;\n"
                          "    printf(\"%d %d %d\\n\", v[0], v[1], v[2]);\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Se realloc deu certo, o endereço antigo morreu, mesmo quando o novo é numericamente igual. Vale também "
                "para outros ponteiros que apontavam para dentro do bloco: todos precisam ser refeitos a partir do novo.",
                "If realloc succeeded, the old address is dead, even when the new one happens to be the same number. "
                "This also goes for other pointers into the block: all of them must be rebuilt from the new one."},
        .mission = {
            .id = "mem_stale", .concept = CONCEPT_HEAP,
            .title = {"Carta ao endereço antigo", "Mail to the old address"},
            .brief = {"O programa lê n números, aumenta o bloco para caber mais um e mostra a soma de todos. Mas continua "
                      "escrevendo no endereço de antes da mudança. Corrija.\n"
                      "Entrada 3 1 2 3 10 → 16",
                      "The program reads n numbers, makes the block one larger and prints the sum of all of them. But it keeps "
                      "writing to the address from before the move. Repair it.\n"
                      "Input 3 1 2 3 10 → 16"},
            .hint = {"Depois de conferir que maior não é NULL, faça v = maior; e não use mais o valor antigo.",
                     "After checking that bigger is not NULL, do v = bigger; and never use the old value again."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    int *v = malloc(n * sizeof(int));\n"
                       "    if (v == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        v[i] = ler();\n"
                       "    }\n"
                       "    int *maior = realloc(v, (n + 1) * sizeof(int));\n"
                       "    if (maior == NULL) {\n"
                       "        free(v);\n"
                       "        return 1;\n"
                       "    }\n"
                       "    v[n] = ler();\n"
                       "    int soma = 0;\n"
                       "    for (int i = 0; i <= n; i++) {\n"
                       "        soma += v[i];\n"
                       "    }\n"
                       "    printf(\"%d\\n\", soma);\n"
                       "    free(v);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    int *v = malloc(n * sizeof(int));\n"
                          "    if (v == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        v[i] = ler();\n"
                          "    }\n"
                          "    int *bigger = realloc(v, (n + 1) * sizeof(int));\n"
                          "    if (bigger == NULL) {\n"
                          "        free(v);\n"
                          "        return 1;\n"
                          "    }\n"
                          "    v[n] = ler();\n"
                          "    int sum = 0;\n"
                          "    for (int i = 0; i <= n; i++) {\n"
                          "        sum += v[i];\n"
                          "    }\n"
                          "    printf(\"%d\\n\", sum);\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .make = extra_make, .expect = extra_expect,
            .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Usados, capacidade e endereço: com esses três valores se faz um vetor que cresce. É o que há por dentro "
                "das listas dinâmicas de muitas linguagens.",
                "Used, capacity and address: those three values make an array that grows. It is what is inside the "
                "dynamic lists of many languages."},
        .mission = {
            .id = "mem_until_zero", .concept = CONCEPT_HEAP,
            .title = {"Até o zero", "Until the zero"},
            .brief = {"Leia números com ler() até chegar um 0, sem saber antes quantos são. Mostre a quantidade e depois os "
                      "números, do último ao primeiro, na mesma linha. O bloco deve crescer conforme eles chegam.\n"
                      "Entrada 7 8 9 0 → 3 9 8 7",
                      "Read numbers with ler() until a 0 arrives, without knowing beforehand how many there are. Print the "
                      "count and then the numbers, from last to first, on the same line. The block must grow as they arrive.\n"
                      "Input 7 8 9 0 → 3 9 8 7"},
            .hint = {"Guarde dois números: quantos estão em uso e quantos cabem. Quando usados == cabem, peça um bloco maior "
                     "com realloc antes de escrever. realloc(NULL, bytes) funciona como malloc.",
                     "Keep two numbers: how many are in use and how many fit. When used == room, ask for a larger block with "
                     "realloc before writing. realloc(NULL, bytes) works like malloc."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *v = NULL;\n"
                       "    int usados = 0;\n"
                       "    int cabem = 0;\n"
                       "    int x = ler();\n"
                       "    while (x != 0) {\n"
                       "        // se não couber mais, faça o bloco crescer\n"
                       "        // guarde x\n"
                       "        x = ler();\n"
                       "    }\n"
                       "    printf(\"%d\", usados);\n"
                       "    // mostre do último ao primeiro\n"
                       "    printf(\"\\n\");\n"
                       "    free(v);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *v = NULL;\n"
                          "    int used = 0;\n"
                          "    int room = 0;\n"
                          "    int x = ler();\n"
                          "    while (x != 0) {\n"
                          "        // if there is no room left, make the block grow\n"
                          "        // keep x\n"
                          "        x = ler();\n"
                          "    }\n"
                          "    printf(\"%d\", used);\n"
                          "    // print from last to first\n"
                          "    printf(\"\\n\");\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .make = until_zero_make, .expect = until_zero_expect,
            .need = NEED_GROWTH,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Uma recusa de realloc não mexe no bloco antigo: ele continua seu, com tudo dentro. Por isso a resposta "
                "vai primeiro para um ponteiro à parte.",
                "When realloc refuses, it does not touch the old block: it is still yours, with everything in it. That "
                "is why the answer goes to a separate pointer first."},
        .mission = {
            .id = "mem_raise", .concept = CONCEPT_HEAP,
            .title = {"O aumento negado", "The raise denied"},
            .brief = {"O programa lê n, um novo tamanho e n números. Tenta aumentar o bloco e mostra a soma dos n números. "
                      "Quando o aumento é recusado, a soma ainda tem de sair e nada pode vazar. Corrija.\n"
                      "Entrada 2 50000 4 5 → 9",
                      "The program reads n, a new size and n numbers. It tries to enlarge the block and prints the sum of the "
                      "n numbers. When the raise is refused, the sum must still come out and nothing may leak. Repair it.\n"
                      "Input 2 50000 4 5 → 9"},
            .hint = {"v = realloc(v, ...) apaga o único endereço do bloco antigo quando a resposta é NULL. Receba a resposta "
                     "em outro ponteiro e só troque v se ela for válida.",
                     "v = realloc(v, ...) wipes the only address of the old block when the answer is NULL. Take the answer in "
                     "another pointer and only change v if it is valid."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    int tamanho = ler();\n"
                       "    int *v = malloc(n * sizeof(int));\n"
                       "    if (v == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        v[i] = ler();\n"
                       "    }\n"
                       "    v = realloc(v, tamanho * sizeof(int));\n"
                       "    int soma = 0;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        soma += v[i];\n"
                       "    }\n"
                       "    printf(\"%d\\n\", soma);\n"
                       "    free(v);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    int size = ler();\n"
                          "    int *v = malloc(n * sizeof(int));\n"
                          "    if (v == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        v[i] = ler();\n"
                          "    }\n"
                          "    v = realloc(v, size * sizeof(int));\n"
                          "    int sum = 0;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        sum += v[i];\n"
                          "    }\n"
                          "    printf(\"%d\\n\", sum);\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .make = raise_make, .expect = raise_expect,
            .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_OPTIMIZE,
        .max_requests = 6,
        .why = {"Dobrando, n números custam cerca de log2(n) pedidos, e cada um é copiado poucas vezes em média. O preço "
                "é sobra: até metade do bloco pode ficar vazia. Se o máximo é conhecido e pequeno, um único pedido desse "
                "tamanho é ainda mais simples.",
                "With doubling, n numbers cost about log2(n) requests, and each one is copied a few times on average. "
                "The price is slack: up to half of the block may sit empty. If the maximum is known and small, a single "
                "request of that size is simpler still."},
        .mission = {
            .id = "mem_doubling", .concept = CONCEPT_HEAP,
            .title = {"Menos mudanças", "Fewer moves"},
            .brief = {"Este programa já dá a resposta certa, mas pede memória a cada número. Com 22 números, são 22 pedidos e "
                      "22 cópias. Reduza para no máximo 6 pedidos.\n"
                      "Entrada 7 8 9 0 → 3 9 8 7",
                      "This program already gives the right answer, but it asks for memory at every number. With 22 numbers, "
                      "that is 22 requests and 22 copies. Bring it down to 6 requests at most.\n"
                      "Input 7 8 9 0 → 3 9 8 7"},
            .hint = {"Peça espaço a mais: quando encher, dobre a capacidade em vez de somar 1. De 1 em diante são 1, 2, 4, 8, "
                     "16 e 32.",
                     "Ask for spare room: when it fills up, double the capacity instead of adding 1. Starting from 1, that is "
                     "1, 2, 4, 8, 16 and 32."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *v = NULL;\n"
                       "    int usados = 0;\n"
                       "    int cabem = 0;\n"
                       "    int x = ler();\n"
                       "    while (x != 0) {\n"
                       "        if (usados == cabem) {\n"
                       "            cabem = cabem + 1;\n"
                       "            int *maior = realloc(v, cabem * sizeof(int));\n"
                       "            if (maior == NULL) {\n"
                       "                free(v);\n"
                       "                return 1;\n"
                       "            }\n"
                       "            v = maior;\n"
                       "        }\n"
                       "        v[usados] = x;\n"
                       "        usados++;\n"
                       "        x = ler();\n"
                       "    }\n"
                       "    printf(\"%d\", usados);\n"
                       "    for (int i = usados - 1; i >= 0; i--) {\n"
                       "        printf(\" %d\", v[i]);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    free(v);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *v = NULL;\n"
                          "    int used = 0;\n"
                          "    int room = 0;\n"
                          "    int x = ler();\n"
                          "    while (x != 0) {\n"
                          "        if (used == room) {\n"
                          "            room = room + 1;\n"
                          "            int *bigger = realloc(v, room * sizeof(int));\n"
                          "            if (bigger == NULL) {\n"
                          "                free(v);\n"
                          "                return 1;\n"
                          "            }\n"
                          "            v = bigger;\n"
                          "        }\n"
                          "        v[used] = x;\n"
                          "        used++;\n"
                          "        x = ler();\n"
                          "    }\n"
                          "    printf(\"%d\", used);\n"
                          "    for (int i = used - 1; i >= 0; i--) {\n"
                          "        printf(\" %d\", v[i]);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .make = until_zero_make, .expect = until_zero_expect,
            .need = NEED_HEAP,
        },
    },
};
