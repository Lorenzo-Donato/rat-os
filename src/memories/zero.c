/* Chapter 05, Zero State: calloc. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "memories/exercises.h"

/* k sectors, n rats, and the sector each one lives in. */
static void census_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{7, {3, 5, 0, 2, 0, 1, 0}}, {4, {2, 2, 1, 1}}, {3, {4, 1, 3}}};
    if (!FIXED(cases, i, in)) {
        int sectors = case_pick(rng, 2, 6);
        int rats = case_pick(rng, 1, 18);
        case_add(in, sectors);
        case_add(in, rats);
        for (int k = 0; k < rats; k++) {
            case_add(in, case_pick(rng, 0, sectors - 1));
        }
    }
}

static void census_expect(const MissionInput *in, char *out, size_t size)
{
    int32_t count[8] = {0};
    for (int i = 2; i < in->count; i++) {
        count[in->v[i]]++;
    }
    case_print(count, (int)in->v[0], out, size);
}

const MemoryExercise memories_zero[MEMORIES_ZERO] = {
    {
        .mode = MEM_LEARN,
        .why = {"calloc(3, sizeof(int)) recebe a quantidade e o tamanho separados e entrega os bytes em zero. malloc não "
                "promete nada sobre o conteúdo. Somar em cima do que ninguém escreveu é usar lixo.",
                "calloc(3, sizeof(int)) takes the count and the size apart and hands the bytes over as zero. malloc "
                "promises nothing about the contents. Adding to what nobody wrote is using garbage."},
        .mission = {
            .id = "mem_zeroed", .concept = CONCEPT_HEAP,
            .title = {"Lixo e zeros", "Garbage and zeros"},
            .brief = {"Rode com F5 e avance com PgDn até o fim. Em F3, as casas de sujo aparecem com ? até serem escritas, e "
                      "as de limpo já nascem em 0. Troque sujo[1] = 5 por sujo[1] += 5 e veja o que a máquina diz.",
                      "Run with F5 and step with PgDn to the end. In F3, the cells of dirty show ? until they are written, and "
                      "those of clean start at 0. Change dirty[1] = 5 to dirty[1] += 5 and see what the machine says."},
            .hint = {"Desfaça a troca com Ctrl+Z, rode de novo e vá até o último passo.",
                     "Undo the change with Ctrl+Z, run again and go to the last step."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *sujo = malloc(3 * sizeof(int));  // conteúdo desconhecido\n"
                       "    int *limpo = calloc(3, sizeof(int));  // 12 bytes em zero\n"
                       "    if (sujo == NULL || limpo == NULL) {\n"
                       "        free(sujo);\n"
                       "        free(limpo);\n"
                       "        return 1;\n"
                       "    }\n"
                       "    limpo[1] += 5;  // 0 + 5: já dava para ler\n"
                       "    sujo[1] = 5;    // aqui é preciso escrever primeiro\n"
                       "    printf(\"%d %d\\n\", sujo[1], limpo[0] + limpo[1]);\n"
                       "    free(sujo);\n"
                       "    free(limpo);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *dirty = malloc(3 * sizeof(int));  // unknown contents\n"
                          "    int *clean = calloc(3, sizeof(int));   // 12 bytes of zero\n"
                          "    if (dirty == NULL || clean == NULL) {\n"
                          "        free(dirty);\n"
                          "        free(clean);\n"
                          "        return 1;\n"
                          "    }\n"
                          "    clean[1] += 5;  // 0 + 5: it could already be read\n"
                          "    dirty[1] = 5;   // here you must write first\n"
                          "    printf(\"%d %d\\n\", dirty[1], clean[0] + clean[1]);\n"
                          "    free(dirty);\n"
                          "    free(clean);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"v[0] = 0 + 7 + 1 e v[3] continua 0, então a conta dá 8. O texto termina porque calloc deixou s[2] em 0, "
                "que é o mesmo byte de '\\0'. Com malloc, os dois resultados dependeriam de lixo.",
                "v[0] = 0 + 7 + 1 and v[3] is still 0, so the sum is 8. The text ends because calloc left s[2] at 0, the "
                "same byte as '\\0'. With malloc, both results would depend on garbage."},
        .mission = {
            .id = "mem_zero_end", .concept = CONCEPT_HEAP,
            .title = {"O zero que faltava", "The missing zero"},
            .brief = {"Sem rodar: o que este programa mostra? Repare que ninguém escreve o fim do texto.",
                      "Without running it: what does this program print? Notice that nobody writes the end of the text."},
            .hint = {"Num texto, o byte 0 marca o fim. Quem já deixou esse byte ali? E quanto valem v[1] e v[3]?",
                     "In a text, the byte 0 marks the end. Who already left that byte there? And what are v[1] and v[3]?"},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *v = calloc(4, sizeof(int));\n"
                       "    char *s = calloc(4, 1);\n"
                       "    v[2] = 7;\n"
                       "    v[0] = v[1] + v[2] + 1;\n"
                       "    s[0] = 'o';\n"
                       "    s[1] = 'i';\n"
                       "    printf(\"%d %s\\n\", v[0] + v[3], s);\n"
                       "    free(v);\n"
                       "    free(s);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int *v = calloc(4, sizeof(int));\n"
                          "    char *s = calloc(4, 1);\n"
                          "    v[2] = 7;\n"
                          "    v[0] = v[1] + v[2] + 1;\n"
                          "    s[0] = 'h';\n"
                          "    s[1] = 'i';\n"
                          "    printf(\"%d %s\\n\", v[0] + v[3], s);\n"
                          "    free(v);\n"
                          "    free(s);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Um contador só faz sentido a partir de zero. calloc diz isso no próprio pedido. Se todas as casas forem "
                "preenchidas logo em seguida, malloc evita zerar à toa.",
                "A counter only makes sense starting from zero. calloc says so in the request itself. If every cell is "
                "about to be filled anyway, malloc avoids the wasted zeroing."},
        .mission = {
            .id = "mem_census", .concept = CONCEPT_HEAP,
            .title = {"Censo dos setores", "Census of the sectors"},
            .brief = {"O programa lê a quantidade de setores, a de ratos e o setor de cada rato. Depois mostra quantos ratos "
                      "vivem em cada setor. Ele para na primeira contagem. Corrija.\n"
                      "Entrada 3 5 0 2 0 1 0 → 3 1 1",
                      "The program reads how many sectors there are, how many rats, and the sector of each rat. Then it prints "
                      "how many rats live in each sector. It stops at the first count. Repair it.\n"
                      "Input 3 5 0 2 0 1 0 → 3 1 1"},
            .hint = {"casas[x]++ lê antes de escrever. Os contadores precisam começar em zero: calloc faz isso no próprio "
                     "pedido, e um laço também serve.",
                     "homes[x]++ reads before it writes. The counters must start at zero: calloc does that in the request "
                     "itself, and a loop works too."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int setores = ler();\n"
                       "    int ratos = ler();\n"
                       "    int *casas = malloc(setores * sizeof(int));\n"
                       "    if (casas == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    for (int i = 0; i < ratos; i++) {\n"
                       "        casas[ler()]++;\n"
                       "    }\n"
                       "    for (int i = 0; i < setores; i++) {\n"
                       "        printf(\"%d \", casas[i]);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    free(casas);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int sectors = ler();\n"
                          "    int rats = ler();\n"
                          "    int *homes = malloc(sectors * sizeof(int));\n"
                          "    if (homes == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    for (int i = 0; i < rats; i++) {\n"
                          "        homes[ler()]++;\n"
                          "    }\n"
                          "    for (int i = 0; i < sectors; i++) {\n"
                          "        printf(\"%d \", homes[i]);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    free(homes);\n"
                          "    return 0;\n"
                          "}\n",
            .make = census_make, .expect = census_expect,
            .need = NEED_HEAP,
        },
    },
};
