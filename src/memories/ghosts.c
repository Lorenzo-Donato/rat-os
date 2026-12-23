/* Chapter 08, Ghost Bytes: leaks, dangling pointers and double free. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "memories/exercises.h"

/* --- saída antecipada ----------------------------------------------------------- */

static void early_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 4, 5, 6}}, {4, {3, 4, -1, 6}}, {2, {1, -9}}, {3, {2, 0, 0}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 18), case_pick(rng, 0, 1) == 0 ? -4 : 0, 40);
    }
}

static void early_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        if (in->v[i] < 0) {
            snprintf(out, size, "-1\n");
            return;
        }
        sum += (int)in->v[i];
    }
    snprintf(out, size, "%d\n", sum);
}

/* --- dois donos ----------------------------------------------------------------- */

static void owners_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {2, 1, 2}}, {2, {1, 0}}, {4, {3, 5, 5, 5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 18), -30, 60);
    }
}

/* The original's sum, and the copy's after its first mark got 100. */
static void owners_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "%d %d\n", sum, sum + 100);
}

/* --- fileiras ------------------------------------------------------------------- */

/* How many rows; then, for each, its length and its numbers. */
static void rows_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{7, {2, 2, 3, 4, 2, 5, 1}}, {3, {1, 1, 8}}, {7, {3, 1, 1, 1, 2, 1, 3}}};
    if (!FIXED(cases, i, in)) {
        int rows = case_pick(rng, 1, 4);
        case_add(in, rows);
        for (int r = 0; r < rows; r++) {
            int n = case_pick(rng, 1, 4);
            case_add(in, n);
            for (int k = 0; k < n; k++) {
                case_add(in, case_pick(rng, -9, 30));
            }
        }
    }
}

static void rows_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t sum[4] = {0};
    int at = 1;
    for (int r = 0; r < in->v[0]; r++) {
        int n = (int)in->v[at++];
        for (int k = 0; k < n; k++) {
            sum[r] += in->v[at++];
        }
    }
    case_print(sum, (int)in->v[0], out, size);
}

const MemoryExercise memories_ghosts[MEMORIES_GHOSTS] = {
    {
        .mode = MEM_PREDICT,
        .ask = ASK_LINE,
        .why = {"q ainda guarda o endereço de um bloco que já terminou: é um ponteiro pendente. A RatVM para ali. No "
                "GCC, sem um sanitizador, o programa poderia mostrar 5, outro número ou cair.",
                "q still holds the address of a block that has ended: it is a dangling pointer. The RatVM stops there. "
                "With GCC and no sanitizer, the program could print 5, another number or crash."},
        .mission = {
            .id = "mem_ghost", .concept = CONCEPT_HEAP,
            .title = {"O fantasma do bloco", "The ghost of the block"},
            .brief = {"Esta máquina para na primeira linha que usa memória de forma errada. Sem rodar: em que linha este "
                      "programa para? Use os números ao lado do código.",
                      "This machine stops at the first line that misuses memory. Without running it: on which line does this "
                      "program stop? Use the numbers beside the code."},
            .hint = {"p recebeu NULL, mas e q? Quais linhas tocam no bloco depois do free?",
                     "p was set to NULL, but what about q? Which lines touch the block after the free?"},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *p = malloc(sizeof(int));\n"
                       "    int *q = p;\n"
                       "    *p = 5;\n"
                       "    free(p);\n"
                       "    p = NULL;\n"
                       "    printf(\"%d\\n\", *q);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *p = malloc(sizeof(int));\n"
                          "    int *q = p;\n"
                          "    *p = 5;\n"
                          "    free(p);\n"
                          "    p = NULL;\n"
                          "    printf(\"%d\\n\", *q);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"O vazamento quase sempre está no caminho de erro, que é o menos testado. Liberar antes de cada return "
                "resolve. Reunir a saída num só lugar evita esquecer de novo.",
                "The leak is nearly always on the error path, the least tested one. Freeing before each return solves "
                "it. Bringing the exit into one place avoids forgetting again."},
        .mission = {
            .id = "mem_early_exit", .concept = CONCEPT_HEAP,
            .title = {"Saída de emergência", "Emergency exit"},
            .brief = {"O programa lê n números e mostra a soma. Se algum for negativo, mostra -1 e termina ali. A resposta sai "
                      "certa, mas um dos caminhos esquece a memória. Corrija.\n"
                      "Entrada 3 4 -1 6 → -1",
                      "The program reads n numbers and prints the sum. If one of them is negative, it prints -1 and ends "
                      "there. The answer is right, but one of the paths forgets the memory. Repair it.\n"
                      "Input 3 4 -1 6 → -1"},
            .hint = {"Todo return entre o malloc e o último free é uma porta de saída. O que falta antes da porta do meio?",
                     "Every return between malloc and the last free is a way out. What is missing before the one in the "
                     "middle?"},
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
                       "    int soma = 0;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        v[i] = ler();\n"
                       "        if (v[i] < 0) {\n"
                       "            printf(\"-1\\n\");\n"
                       "            return 0;\n"
                       "        }\n"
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
                          "    int sum = 0;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        v[i] = ler();\n"
                          "        if (v[i] < 0) {\n"
                          "            printf(\"-1\\n\");\n"
                          "            return 0;\n"
                          "        }\n"
                          "        sum += v[i];\n"
                          "    }\n"
                          "    printf(\"%d\\n\", sum);\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .make = early_make, .expect = early_expect,
            .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Tirar um dos free calaria o erro, mas as fichas continuariam dividindo as marcas. Cada bloco precisa de "
                "um dono só, o responsável pelo free. Quando dois objetos devem viver separados, copie o conteúdo.",
                "Removing one free would silence the error, but the records would still share their marks. Each block "
                "needs a single owner, responsible for its free. When two objects must live apart, copy the contents."},
        .mission = {
            .id = "mem_two_owners", .concept = CONCEPT_HEAP,
            .title = {"Dois donos", "Two owners"},
            .brief = {"A ficha b devia ser uma cópia independente de a: somar 100 à primeira marca de b não pode mudar a. O "
                      "programa mostra a soma das marcas de a e a de b. Hoje as duas dividem um bloco e ele é liberado duas "
                      "vezes. Corrija.\n"
                      "Entrada 2 1 2 → 3 103",
                      "Record b should be an independent copy of a: adding 100 to the first mark of b must not change a. The "
                      "program prints the sum of the marks of a and that of b. Today both share one block, and it is freed "
                      "twice. Repair it.\n"
                      "Input 2 1 2 → 3 103"},
            .hint = {"b = a copia o ponteiro, não o que ele aponta. Dê a b um bloco próprio com malloc e copie as marcas uma "
                     "a uma.",
                     "b = a copies the pointer, not what it points to. Give b a block of its own with malloc and copy the "
                     "marks one by one."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "typedef struct {\n"
                       "    int *marcas;\n"
                       "    int n;\n"
                       "} Ficha;\n"
                       "\n"
                       "int soma(Ficha f)\n"
                       "{\n"
                       "    int s = 0;\n"
                       "    for (int i = 0; i < f.n; i++) {\n"
                       "        s += f.marcas[i];\n"
                       "    }\n"
                       "    return s;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    Ficha a;\n"
                       "    a.n = ler();\n"
                       "    a.marcas = malloc(a.n * sizeof(int));\n"
                       "    if (a.marcas == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    for (int i = 0; i < a.n; i++) {\n"
                       "        a.marcas[i] = ler();\n"
                       "    }\n"
                       "    Ficha b = a;\n"
                       "    b.marcas[0] += 100;\n"
                       "    printf(\"%d %d\\n\", soma(a), soma(b));\n"
                       "    free(a.marcas);\n"
                       "    free(b.marcas);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "typedef struct {\n"
                          "    int *marks;\n"
                          "    int n;\n"
                          "} Record;\n"
                          "\n"
                          "int sum(Record r)\n"
                          "{\n"
                          "    int s = 0;\n"
                          "    for (int i = 0; i < r.n; i++) {\n"
                          "        s += r.marks[i];\n"
                          "    }\n"
                          "    return s;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    Record a;\n"
                          "    a.n = ler();\n"
                          "    a.marks = malloc(a.n * sizeof(int));\n"
                          "    if (a.marks == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    for (int i = 0; i < a.n; i++) {\n"
                          "        a.marks[i] = ler();\n"
                          "    }\n"
                          "    Record b = a;\n"
                          "    b.marks[0] += 100;\n"
                          "    printf(\"%d %d\\n\", sum(a), sum(b));\n"
                          "    free(a.marks);\n"
                          "    free(b.marks);\n"
                          "    return 0;\n"
                          "}\n",
            .make = owners_make, .expect = owners_expect,
            .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Conte os pedidos: tantos malloc quantas forem as fileiras, e um único free. Pôr o par dentro do laço "
                "resolve. Outra saída é um bloco só, reaproveitado, que cresce quando uma fileira não couber.",
                "Count the requests: as many mallocs as there are rows, and a single free. Putting the pair inside the "
                "loop solves it. Another way is a single block, reused, that grows when a row does not fit."},
        .mission = {
            .id = "mem_loop_leak", .concept = CONCEPT_HEAP,
            .title = {"Uma fileira por volta", "One row per turn"},
            .brief = {"Para cada fileira, o programa lê o tamanho e os números, e mostra a soma. Há um free no fim, mas quase "
                      "tudo vaza. Corrija.\n"
                      "Entrada 2 2 3 4 2 5 1 → 7 6",
                      "For each row, the program reads its length and its numbers, and prints the sum. There is one free at "
                      "the end, but nearly everything leaks. Repair it.\n"
                      "Input 2 2 3 4 2 5 1 → 7 6"},
            .hint = {"Cada volta guarda um endereço novo por cima do anterior. O free precisa acontecer na mesma volta do "
                     "malloc.",
                     "Each turn writes a new address over the previous one. The free must happen in the same turn as the "
                     "malloc."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int fileiras = ler();\n"
                       "    int *fileira = NULL;\n"
                       "    for (int f = 0; f < fileiras; f++) {\n"
                       "        int n = ler();\n"
                       "        fileira = malloc(n * sizeof(int));\n"
                       "        if (fileira == NULL) {\n"
                       "            return 1;\n"
                       "        }\n"
                       "        int soma = 0;\n"
                       "        for (int i = 0; i < n; i++) {\n"
                       "            fileira[i] = ler();\n"
                       "            soma += fileira[i];\n"
                       "        }\n"
                       "        printf(\"%d \", soma);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    free(fileira);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int rows = ler();\n"
                          "    int *row = NULL;\n"
                          "    for (int r = 0; r < rows; r++) {\n"
                          "        int n = ler();\n"
                          "        row = malloc(n * sizeof(int));\n"
                          "        if (row == NULL) {\n"
                          "            return 1;\n"
                          "        }\n"
                          "        int sum = 0;\n"
                          "        for (int i = 0; i < n; i++) {\n"
                          "            row[i] = ler();\n"
                          "            sum += row[i];\n"
                          "        }\n"
                          "        printf(\"%d \", sum);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    free(row);\n"
                          "    return 0;\n"
                          "}\n",
            .make = rows_make, .expect = rows_expect,
            .need = NEED_HEAP,
        },
    },
};
