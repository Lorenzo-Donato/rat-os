/* Chapter 07, Letting Go: free and the life of a block. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "memories/exercises.h"

static const VmFile release_files[] = {
    {"lista.h", "struct No {\n"
                "    int valor;\n"
                "    struct No *prox;\n"
                "};\n"
                "void soltar(struct No *lista);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"lista.h\"\n"
                "int main(void)\n"
                "{\n"
                "    int n = ler();\n"
                "    int soma = 0;\n"
                "    struct No *lista = NULL;\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        struct No *novo = malloc(sizeof(struct No));\n"
                "        if (novo == NULL) {\n"
                "            return 1;\n"
                "        }\n"
                "        novo->valor = ler();\n"
                "        novo->prox = lista;\n"
                "        lista = novo;\n"
                "        soma += novo->valor;\n"
                "    }\n"
                "    soltar(lista);\n"
                "    printf(\"%d\\n\", soma);\n"
                "    return 0;\n"
                "}\n"},
};

static void release_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 1, 2, 3}}, {1, {0}}, {2, {1, 9}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -30, 60);
    }
}

static void release_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "%d\n", sum);
}

const MemoryExercise memories_letgo[MEMORIES_LETGO] = {
    {
        .mode = MEM_LEARN,
        .why = {"free encerra o bloco, não os ponteiros: cada cópia do endereço continua com o mesmo número. Pôr NULL "
                "ajuda a perceber o erro cedo, mas só no ponteiro que você lembrou de limpar. free(NULL) não faz nada.",
                "free ends the block, not the pointers: every copy of the address still holds the same number. Setting "
                "NULL helps catch the mistake early, but only in the pointer you remembered to clear. free(NULL) does "
                "nothing."},
        .mission = {
            .id = "mem_lifetime", .concept = CONCEPT_HEAP,
            .title = {"Uma vida inteira", "A whole life"},
            .brief = {"Rode com F5 e avance com PgDn até o fim. Em F3, veja que nome e apelido apontam para o mesmo bloco e "
                      "que um único free encerra os dois. Experimente apagar apelido = NULL e mostrá-lo depois do free.",
                      "Run with F5 and step with PgDn to the end. In F3, see that name and nick point to the same block and "
                      "that a single free ends both. Try removing nick = NULL and printing it after the free."},
            .hint = {"Para concluir, o programa precisa terminar sem erros, e você, chegar ao último passo.",
                     "To finish, the program must end without errors and you must reach the last step."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "#include <string.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    char *nome = malloc(5); // \"rato\" e o \\0\n"
                       "    if (nome == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    strcpy(nome, \"rato\");\n"
                       "    char *apelido = nome; // outro ponteiro, o mesmo bloco\n"
                       "    printf(\"%s\\n\", apelido);\n"
                       "    free(nome); // o bloco termina para os dois\n"
                       "    nome = NULL;\n"
                       "    apelido = NULL;\n"
                       "    free(nome); // free(NULL) não faz nada\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "#include <string.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    char *name = malloc(4); // \"rat\" and the \\0\n"
                          "    if (name == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    strcpy(name, \"rat\");\n"
                          "    char *nick = name; // another pointer, the same block\n"
                          "    printf(\"%s\\n\", nick);\n"
                          "    free(name); // the block ends for both\n"
                          "    name = NULL;\n"
                          "    nick = NULL;\n"
                          "    free(name); // free(NULL) does nothing\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_LEAKED_BYTES,
        .why = {"Os blocos de i = 1 e i = 3 vazam: 4 + 12 = 16. O ponteiro p morre a cada volta, mas o bloco não. Sem o "
                "endereço, não há mais como chamar free.",
                "The blocks from i = 1 and i = 3 leak: 4 + 12 = 16. The pointer p dies at each turn, but the block does "
                "not. Without the address, there is no way left to call free."},
        .mission = {
            .id = "mem_left_behind", .concept = CONCEPT_HEAP,
            .title = {"O que ficou para trás", "Left behind"},
            .brief = {"Sem rodar: quando o programa termina, quantos bytes continuam alocados sem que ninguém possa mais "
                      "liberá-los? Um int ocupa 4 bytes.",
                      "Without running it: when the program ends, how many bytes are still allocated with nobody left to free "
                      "them? An int takes 4 bytes."},
            .hint = {"Faça uma tabela com i, bytes pedidos e se houve free. Some as linhas sem free.",
                     "Make a table with i, the bytes asked for and whether there was a free. Add up the rows without one."},
            .starter = "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    for (int i = 1; i <= 4; i++) {\n"
                       "        int *p = malloc(i * sizeof(int));\n"
                       "        p[0] = i;\n"
                       "        if (i % 2 == 0) {\n"
                       "            free(p);\n"
                       "        }\n"
                       "    }\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    for (int i = 1; i <= 4; i++) {\n"
                          "        int *p = malloc(i * sizeof(int));\n"
                          "        p[0] = i;\n"
                          "        if (i % 2 == 0) {\n"
                          "            free(p);\n"
                          "        }\n"
                          "    }\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Quem libera uma estrutura precisa percorrê-la antes de destruir o caminho. São n nós e n chamadas a "
                "free. Quando todos morrem juntos, uma arena faz o mesmo com uma chamada, assunto do capítulo 11.",
                "Whoever frees a structure has to walk it before destroying the path. That is n nodes and n calls to "
                "free. When all of them die together, an arena does the same with one call, as chapter 11 shows."},
        .mission = {
            .id = "mem_release_list", .concept = CONCEPT_HEAP,
            .title = {"Soltar a corrente", "Release the chain"},
            .brief = {"Cada nó da lista foi alocado à parte. Escreva soltar(lista), que libera todos, um por um, inclusive "
                      "quando a lista está vazia. O nó é struct No { int valor; struct No *prox; }.",
                      "Each node of the list was allocated on its own. Write soltar(lista), which frees all of them, one by "
                      "one, also when the list is empty. The node is struct No { int valor; struct No *prox; }."},
            .hint = {"Depois de free(lista), lista->prox já não pode ser lido. Guarde o próximo antes: struct No *prox = "
                     "lista->prox;",
                     "After free(lista), lista->prox can no longer be read. Keep the next one first: struct No *prox = "
                     "lista->prox;"},
            .starter = "#include <stdlib.h>\n"
                       "#include \"lista.h\"\n"
                       "\n"
                       "void soltar(struct No *lista)\n"
                       "{\n"
                       "    // libere todos os nós\n"
                       "}\n",
            .starter_en = "#include <stdlib.h>\n"
                          "#include \"lista.h\"\n"
                          "\n"
                          "void soltar(struct No *lista)\n"
                          "{\n"
                          "    // free every node\n"
                          "}\n",
            .function = "soltar",
            FILES(release_files),
            .make = release_make, .expect = release_expect,
        },
    },
};
