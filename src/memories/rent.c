/* Chapter 04, Memory for Rent: malloc. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "memories/exercises.h"

/* --- quatro ------------------------------------------------------------------- */

static void four_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {10, 20, 30, 40}}, {4, {0, 0, 0, 1}}, {4, {-3, 7, -3, 9}}};
    if (!FIXED(cases, i, in)) {
        for (int k = 0; k < 4; k++) {
            case_add(in, case_pick(rng, -99, 99));
        }
    }
}

static void four_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d %d %d %d\n", (int)in->v[3], (int)in->v[2], (int)in->v[1], (int)in->v[0]);
}

/* --- sizeof ------------------------------------------------------------------- */

static void sum_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 5, 6, 7}}, {2, {1, 9}}, {6, {5, 1, 2, 3, 4, 5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -30, 60);
    }
}

static void sum_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "%d\n", sum);
}

/* --- recusa ------------------------------------------------------------------- */

static const VmFile refusal_files[] = {
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "int *reservar(int n, int valor);\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    int valor = ler();\n"
                "    int *v = reservar(n, valor);\n"
                "    if (v == NULL) {\n"
                "        printf(\"NULL\\n\");\n"
                "        return 0;\n"
                "    }\n"
                "    int soma = 0;\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        soma += v[i];\n"
                "    }\n"
                "    printf(\"%d\\n\", soma);\n"
                "    free(v);\n"
                "    return 0;\n"
                "}\n"},
};

/* Far from the heap's 16 KB on both sides: what fits is not the lesson. */
static void refusal_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {3, 5}}, {2, {50000, 1}}, {2, {1, -8}}, {2, {9000, 0}}};
    if (!FIXED(cases, i, in)) {
        bool huge = case_pick(rng, 0, 2) == 0;
        case_add(in, huge ? case_pick(rng, 8000, 90000) : case_pick(rng, 1, 40));
        case_add(in, case_pick(rng, -20, 20));
    }
}

static void refusal_expect(const MissionInput *in, char *out, size_t size)
{
    if (in->v[0] >= 8000) {
        snprintf(out, size, "NULL\n");
    } else {
        snprintf(out, size, "%d\n", (int)(in->v[0] * in->v[1]));
    }
}

const MemoryExercise memories_rent[MEMORIES_RENT] = {
    {
        .mode = MEM_LEARN,
        .why = {"malloc recebeu uma conta em bytes, 4 * sizeof(int), e devolveu o endereço do primeiro. O bloco viveu do "
                "malloc ao free, sem depender das chaves em que foi criado.",
                "malloc took a size in bytes, 4 * sizeof(int), and returned the address of the first one. The block "
                "lived from malloc to free, whatever braces it was created in."},
        .mission = {
            .id = "mem_lease", .concept = CONCEPT_HEAP,
            .title = {"O primeiro aluguel", "The first lease"},
            .brief = {"Rode com F5 e avance com PgDn até o fim da execução. No inspetor, veja quando os 16 bytes aparecem e "
                      "quando somem. Depois mude a quantidade de inteiros e rode de novo.",
                      "Run with F5 and step with PgDn to the end of the run. In the inspector, watch when the 16 bytes show up "
                      "and when they go away. Then change how many integers there are and run again."},
            .hint = {"O exercício termina quando a execução passa sem erros e você chega ao último passo.",
                     "The exercise ends when the run has no errors and you reach the last step."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    // malloc conta bytes: 4 inteiros de 4 bytes são 16\n"
                       "    int *p = malloc(4 * sizeof(int));\n"
                       "    if (p == NULL) { // o pedido pode ser recusado\n"
                       "        return 1;\n"
                       "    }\n"
                       "    p[0] = 10; // antes disto, a casa guardava lixo\n"
                       "    p[1] = 20;\n"
                       "    p[2] = 30;\n"
                       "    p[3] = 40;\n"
                       "    printf(\"%d\\n\", p[0] + p[3]);\n"
                       "    free(p); // devolve os 16 bytes\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    // malloc counts bytes: 4 integers of 4 bytes are 16\n"
                          "    int *p = malloc(4 * sizeof(int));\n"
                          "    if (p == NULL) { // the request may be refused\n"
                          "        return 1;\n"
                          "    }\n"
                          "    p[0] = 10; // before this, the cell held garbage\n"
                          "    p[1] = 20;\n"
                          "    p[2] = 30;\n"
                          "    p[3] = 40;\n"
                          "    printf(\"%d\\n\", p[0] + p[3]);\n"
                          "    free(p); // gives the 16 bytes back\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_PEAK_BYTES,
        .why = {"6 * 2 + 3 * 4 + 5 = 29. A ordem dos free não importa para o pico, porque os três já existiam antes do "
                "primeiro. Um alocador real ainda gasta alguns bytes a mais por bloco, para as próprias anotações.",
                "6 * 2 + 3 * 4 + 5 = 29. The order of the frees does not change the peak, since all three existed before "
                "the first one. A real allocator also spends a few more bytes per block on its own notes."},
        .mission = {
            .id = "mem_bytes", .concept = CONCEPT_HEAP,
            .title = {"Conta de bytes", "Counting bytes"},
            .brief = {"Sem rodar: no momento de maior uso, quantos bytes este programa tem alocados ao mesmo tempo? Aqui, "
                      "short ocupa 2 bytes e int ocupa 4.",
                      "Without running it: at its busiest moment, how many bytes does this program have allocated at once? "
                      "Here a short takes 2 bytes and an int takes 4."},
            .hint = {"Os três blocos chegam a existir juntos. Calcule cada pedido em bytes e some.",
                     "All three blocks exist together at one point. Work out each request in bytes and add them up."},
            .starter = "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    short *a = malloc(6 * sizeof(short));\n"
                       "    int *b = malloc(3 * sizeof(int));\n"
                       "    char *c = malloc(5);\n"
                       "    free(b);\n"
                       "    free(a);\n"
                       "    free(c);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    short *a = malloc(6 * sizeof(short));\n"
                          "    int *b = malloc(3 * sizeof(int));\n"
                          "    char *c = malloc(5);\n"
                          "    free(b);\n"
                          "    free(a);\n"
                          "    free(c);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Pedir, conferir, escrever, ler e devolver: todo bloco passa por essas cinco etapas. Para só quatro "
                "inteiros, int p[4] na pilha seria mais simples e mais barato. O heap compensa quando o tamanho só se "
                "conhece durante a execução ou o bloco precisa sobreviver à função.",
                "Ask, check, write, read and give back: every block goes through these five stages. For just four "
                "integers, int p[4] on the stack would be simpler and cheaper. The heap pays off when the size is only "
                "known at run time or the block must outlive the function."},
        .mission = {
            .id = "mem_four", .concept = CONCEPT_HEAP,
            .title = {"Quatro inteiros", "Four integers"},
            .brief = {"Aloque quatro inteiros com malloc, guarde neles quatro leituras de ler() e mostre-as da última para a "
                      "primeira, numa linha. Libere a memória no fim.\n"
                      "Entrada 10 20 30 40 → 40 30 20 10",
                      "Allocate four integers with malloc, keep four readings of ler() in them and print them from last to "
                      "first, on one line. Free the memory at the end.\n"
                      "Input 10 20 30 40 → 40 30 20 10"},
            .hint = {"int *p = malloc(4 * sizeof(int)); depois um laço de 0 a 3 com p[i] = ler(); e outro de 3 a 0 com "
                     "printf(\"%d \", p[i]);",
                     "int *p = malloc(4 * sizeof(int)); then a loop from 0 to 3 with p[i] = ler(); and another from 3 to 0 "
                     "with printf(\"%d \", p[i]);"},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    // 1. peça espaço para quatro inteiros\n"
                       "    // 2. confira se o ponteiro não é NULL\n"
                       "    // 3. guarde quatro leituras de ler()\n"
                       "    // 4. mostre da última para a primeira\n"
                       "    // 5. devolva a memória\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    // 1. ask for room for four integers\n"
                          "    // 2. check that the pointer is not NULL\n"
                          "    // 3. keep four readings of ler()\n"
                          "    // 4. print from last to first\n"
                          "    // 5. give the memory back\n"
                          "    return 0;\n"
                          "}\n",
            .make = four_make, .expect = four_expect,
            .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"malloc não sabe que tipo você vai guardar: só conhece bytes. Num computador comum, o pedido curto "
                "poderia parecer funcionar e estragar o bloco vizinho.",
                "malloc does not know which type you will store: it only knows bytes. On an ordinary computer the short "
                "request could seem to work while it damages the block next door."},
        .mission = {
            .id = "mem_sizeof", .concept = CONCEPT_HEAP,
            .title = {"Aluguel curto", "A short lease"},
            .brief = {"O programa lê n e depois n números, guarda tudo no heap e mostra a soma. Mas ele para no meio. Descubra "
                      "o que há de errado no pedido e corrija.\n"
                      "Entrada 3 5 6 7 → 18",
                      "The program reads n and then n numbers, keeps them on the heap and prints the sum. But it stops "
                      "halfway. Find out what is wrong with the request and repair it.\n"
                      "Input 3 5 6 7 → 18"},
            .hint = {"malloc(n) pede n bytes, não n inteiros. Multiplique pelo tamanho de cada elemento.",
                     "malloc(n) asks for n bytes, not n integers. Multiply by the size of each element."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    int *v = malloc(n);\n"
                       "    if (v == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    int soma = 0;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        v[i] = ler();\n"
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
                          "    int *v = malloc(n);\n"
                          "    if (v == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    int sum = 0;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        v[i] = ler();\n"
                          "        sum += v[i];\n"
                          "    }\n"
                          "    printf(\"%d\\n\", sum);\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .make = sum_make, .expect = sum_expect,
            .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Uma função que aloca precisa contar duas coisas a quem chama: se conseguiu e quem libera. Aqui, NULL "
                "responde à primeira, e o combinado do enunciado, à segunda. Sistemas grandes quase nunca recusam, e por "
                "isso esse caso costuma ser esquecido.",
                "A function that allocates has to tell its caller two things: whether it worked and who frees the block. "
                "Here NULL answers the first, and the agreement in the brief answers the second. Large systems hardly "
                "ever refuse, so this case tends to be forgotten."},
        .mission = {
            .id = "mem_refusal", .concept = CONCEPT_HEAP,
            .title = {"Pedido recusado", "Request refused"},
            .brief = {"Escreva reservar(n, valor): ela aloca n inteiros, põe valor em todos e devolve o endereço. Se malloc "
                      "recusar, devolva NULL sem escrever nada. O heap desta máquina tem 16 KB, e alguns pedidos passam disso. "
                      "Quem chama libera o bloco.",
                      "Write reservar(n, valor): it allocates n integers, sets all of them to valor and returns the address. "
                      "If malloc refuses, return NULL and write nothing. This machine has a 16 KB heap, and some requests are "
                      "larger. The caller frees the block."},
            .hint = {"Depois do malloc: if (v == NULL) { return NULL; }. Só então preencha.",
                     "After malloc: if (v == NULL) { return NULL; }. Only then fill it."},
            .starter = "#include <stdlib.h>\n"
                       "\n"
                       "int *reservar(int n, int valor)\n"
                       "{\n"
                       "    // aloque, confira e preencha\n"
                       "    return NULL;\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "\n"
                          "int *reservar(int n, int valor)\n"
                          "{\n"
                          "    // allocate, check and fill\n"
                          "    return NULL;\n"
                          "}\n",
            .function = "reservar",
            FILES(refusal_files),
            .make = refusal_make, .expect = refusal_expect,
        },
    },
};
