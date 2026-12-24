/* Chapter 09, Broken Memories: buffer overflow and use after free. */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "memories/exercises.h"
#include "memories/trials.h"

/* Letters travel as numbers: 0 is 'a'. */
static void add_letters(MissionInput *in, uint32_t *rng, int n)
{
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, case_pick(rng, 0, 25));
    }
}

/* Writes the n letters that start at in->v[at]. */
static void letters_text(const MissionInput *in, int at, int n, char *out)
{
    for (int i = 0; i < n; i++) {
        out[i] = (char)('a' + in->v[at + i]);
    }
    out[n] = 0;
}

/* --- terminador ------------------------------------------------------------------ */

static void name_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 17, 0, 19, 14}}, {2, {1, 25}}, {4, {3, 0, 0, 0}}};
    if (!FIXED(cases, i, in)) {
        add_letters(in, rng, case_pick(rng, 1, 20));
    }
}

static void name_expect(const MissionInput *in, char *out, size_t size)
{
    char name[MISSION_INPUTS];
    letters_text(in, 1, (int)in->v[0], name);
    snprintf(out, size, "%s %d\n", name, (int)in->v[0]);
}

/* --- por dentro do bloco --------------------------------------------------------- */

static void largest_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d\n", largest(in->v + 1, (int)in->v[0]));
}

/* --- cópia segura ---------------------------------------------------------------- */

static const VmFile copy_files[] = {
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "int copiar(char *destino, int capacidade, const char *origem);\n"
                "int main(void)\n"
                "{\n"
                "    char origem[24];\n"
                "    int capacidade = ler();\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        origem[i] = 'a' + ler();\n"
                "    }\n"
                "    origem[n] = '\\0';\n"
                "    char *destino = malloc(capacidade);\n"
                "    if (destino == NULL) {\n"
                "        return 1;\n"
                "    }\n"
                "    int coube = copiar(destino, capacidade, origem);\n"
                "    printf(\"%d [%s]\\n\", coube, destino);\n"
                "    free(destino);\n"
                "    return 0;\n"
                "}\n"},
};

static void copy_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {8, 4, 17, 0, 19, 14}}, {6, {4, 4, 17, 0, 19, 14}}, {6, {5, 4, 17, 0, 19, 14}}, {3, {1, 1, 3}}, {2, {1, 0}},
    };
    if (!FIXED(cases, i, in)) {
        int n = case_pick(rng, 0, 18);
        case_add(in, case_pick(rng, 1, n + 4));
        add_letters(in, rng, n);
    }
}

static void copy_expect(const MissionInput *in, char *out, size_t size)
{
    char text[MISSION_INPUTS];
    int room = (int)in->v[0] - 1;
    int n = (int)in->v[1];
    letters_text(in, 2, n < room ? n : room, text);
    snprintf(out, size, "%d [%s]\n", n <= room, text);
}

const MemoryExercise memories_broken[MEMORIES_BROKEN] = {
    {
        .mode = MEM_PREDICT,
        .ask = ASK_LINE,
        .why = {"i <= 3 dá quatro voltas, e a quarta escreve em v[3], fora do bloco. Isso é um buffer overflow. Num "
                "computador comum, a escrita cai no que estiver ao lado, e o sintoma pode aparecer muito depois, em "
                "outro lugar.",
                "i <= 3 takes four turns, and the fourth writes to v[3], outside the block. That is a buffer overflow. "
                "On an ordinary computer the write lands on whatever is next door, and the symptom may show up much "
                "later, somewhere else."},
        .mission = {
            .id = "mem_one_too_many", .concept = CONCEPT_HEAP,
            .title = {"Uma casa além", "One cell too far"},
            .brief = {"Sem rodar: em que linha esta máquina para o programa? Use os números ao lado do código.",
                      "Without running it: on which line does this machine stop the program? Use the numbers beside the code."},
            .hint = {"Quantas vezes o primeiro laço escreve? Quais são os índices válidos de um bloco de três inteiros?",
                     "How many times does the first loop write? Which indexes are valid in a block of three integers?"},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int *v = malloc(3 * sizeof(int));\n"
                       "    int soma = 0;\n"
                       "    for (int i = 0; i <= 3; i++) {\n"
                       "        v[i] = i;\n"
                       "    }\n"
                       "    for (int i = 0; i < 3; i++) {\n"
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
                          "    int *v = malloc(3 * sizeof(int));\n"
                          "    int sum = 0;\n"
                          "    for (int i = 0; i <= 3; i++) {\n"
                          "        v[i] = i;\n"
                          "    }\n"
                          "    for (int i = 0; i < 3; i++) {\n"
                          "        sum += v[i];\n"
                          "    }\n"
                          "    printf(\"%d\\n\", sum);\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Um texto de 4 letras ocupa 5 bytes. O + 1 do terminador é um dos esquecimentos mais comuns em C. Por "
                "ser só um byte, muitas vezes passa despercebido até virar falha de segurança.",
                "A text of 4 letters takes 5 bytes. The + 1 for the terminator is one of the most common things to "
                "forget in C. Being a single byte, it often goes unnoticed until it becomes a security flaw."},
        .mission = {
            .id = "mem_terminator", .concept = CONCEPT_HEAP,
            .title = {"Falta um byte", "One byte short"},
            .brief = {"O programa monta um nome letra a letra, faz uma cópia no heap e mostra a cópia e o tamanho dela. A "
                      "cópia não cabe. Corrija o pedido.\n"
                      "Entrada 4 17 0 19 14 → rato 4",
                      "The program builds a name letter by letter, makes a copy on the heap and prints the copy and its "
                      "length. The copy does not fit. Repair the request.\n"
                      "Input 4 17 0 19 14 → rato 4"},
            .hint = {"strlen conta as letras, sem o \\0. strcpy copia as letras e o \\0.",
                     "strlen counts the letters, without the \\0. strcpy copies the letters and the \\0."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "#include <string.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    char nome[24];\n"
                       "    int n = ler();\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        nome[i] = 'a' + ler();\n"
                       "    }\n"
                       "    nome[n] = '\\0';\n"
                       "\n"
                       "    char *copia = malloc(strlen(nome));\n"
                       "    if (copia == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    strcpy(copia, nome);\n"
                       "    printf(\"%s %d\\n\", copia, strlen(copia));\n"
                       "    free(copia);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "#include <string.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    char name[24];\n"
                          "    int n = ler();\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        name[i] = 'a' + ler();\n"
                          "    }\n"
                          "    name[n] = '\\0';\n"
                          "\n"
                          "    char *copy = malloc(strlen(name));\n"
                          "    if (copy == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    strcpy(copy, name);\n"
                          "    printf(\"%s %d\\n\", copy, strlen(copy));\n"
                          "    free(copy);\n"
                          "    return 0;\n"
                          "}\n",
            .make = name_make, .expect = name_expect,
            .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"maior nunca passou por free, mas dependia de v. Guardar o valor, em vez do endereço, desfaz a "
                "dependência. Guardar o índice também funciona e sobrevive a um realloc.",
                "largest never went through free, but it depended on v. Keeping the value instead of the address removes "
                "the dependency. Keeping the index also works, and it survives a realloc."},
        .mission = {
            .id = "mem_inside", .concept = CONCEPT_HEAP,
            .title = {"Endereço de dentro", "An address inside"},
            .brief = {"O programa lê n números e mostra o maior. O ponteiro maior aponta para dentro do bloco v, e a ordem das "
                      "últimas linhas estraga tudo. Corrija.\n"
                      "Entrada 3 4 9 2 → 9",
                      "The program reads n numbers and prints the largest. The pointer largest points inside the block v, and "
                      "the order of the last lines ruins everything. Repair it.\n"
                      "Input 3 4 9 2 → 9"},
            .hint = {"Quando o bloco morre, todos os endereços dentro dele morrem juntos. Use o valor antes do free, ou "
                     "guarde uma cópia dele num int.",
                     "When the block dies, every address inside it dies too. Use the value before the free, or keep a copy of "
                     "it in an int."},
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
                       "    int *maior = v;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        v[i] = ler();\n"
                       "        if (v[i] > *maior) {\n"
                       "            maior = &v[i];\n"
                       "        }\n"
                       "    }\n"
                       "    free(v);\n"
                       "    printf(\"%d\\n\", *maior);\n"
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
                          "    int *largest = v;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        v[i] = ler();\n"
                          "        if (v[i] > *largest) {\n"
                          "            largest = &v[i];\n"
                          "        }\n"
                          "    }\n"
                          "    free(v);\n"
                          "    printf(\"%d\\n\", *largest);\n"
                          "    return 0;\n"
                          "}\n",
            .make = maior_make, .expect = largest_expect,
            .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Um ponteiro não sabe o tamanho do que aponta. Por isso, uma função que escreve num bloco precisa "
                "receber o limite, e avisar quando cortou deixa a decisão com quem chamou.",
                "A pointer does not know the size of what it points to. So a function that writes to a block must be "
                "given the limit, and saying that it cut the text leaves the decision to the caller."},
        .mission = {
            .id = "mem_safe_copy", .concept = CONCEPT_HEAP,
            .title = {"Cópia com limite", "A copy with a limit"},
            .brief = {"Escreva copiar(destino, capacidade, origem). Ela copia o texto sem nunca escrever mais que capacidade "
                      "bytes, e o destino sempre termina em \\0. Devolve 1 se o texto coube inteiro e 0 se foi cortado. A "
                      "capacidade é pelo menos 1.\n"
                      "\"rato\" em 4 bytes → 0 [rat]",
                      "Write copiar(destino, capacidade, origem). It copies the text without ever writing more than capacidade "
                      "bytes, and the destination always ends in \\0. It returns 1 if the whole text fit and 0 if it was cut. "
                      "The capacity is at least 1.\n"
                      "\"rato\" in 4 bytes → 0 [rat]"},
            .hint = {"Copie enquanto i < capacidade - 1 e origem[i] != '\\0'. Depois escreva destino[i] = '\\0'. Coube tudo se "
                     "origem[i] é o fim.",
                     "Copy while i < capacidade - 1 and origem[i] != '\\0'. Then write destino[i] = '\\0'. It all fit if "
                     "origem[i] is the end."},
            .starter = "int copiar(char *destino, int capacidade, const char *origem)\n"
                       "{\n"
                       "    // copie o que couber, termine com \\0\n"
                       "    // e diga se coube tudo\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "int copiar(char *destino, int capacidade, const char *origem)\n"
                          "{\n"
                          "    // copy what fits, end it with \\0\n"
                          "    // and say whether it all fit\n"
                          "    return 0;\n"
                          "}\n",
            .function = "copiar",
            FILES(copy_files),
            .make = copy_make, .expect = copy_expect,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"A falha Heartbleed, de 2014, era isto: o servidor acreditava no tamanho escrito no pedido e "
                "devolvia a memória vizinha, com senhas dentro. Todo número que vem de fora precisa ser conferido "
                "contra o que de fato chegou e contra o espaço que você tem. Dentro do programa, onde você controla "
                "os dois lados, um assert basta.",
                "The Heartbleed flaw, of 2014, was this: the server believed the size written in the request and "
                "sent back the memory next to it, with passwords inside. Every number that comes from outside must "
                "be checked against what really arrived and against the room you have. Inside the program, where "
                "you control both sides, an assert is enough."},
        .mission = {
            .id = "mem_trusted_size", .concept = CONCEPT_HEAP,
            .title = {"O tamanho que o arquivo diz", "The size the file claims"},
            .brief = {"Um arquivo guarda um nome: um byte com o tamanho e depois as letras. O programa lê quantos "
                      "bytes chegaram e os bytes, e mostra o nome. Um arquivo cortado ou mal-intencionado mente no "
                      "tamanho. Nesse caso, ou se o nome não cabe em nome com o zero do fim, mostre -1.\n"
                      "Entrada 4 3 114 97 116 → rat\n"
                      "Entrada 2 50 114 → -1",
                      "A file keeps a name: one byte with the size and then the letters. The program reads how many "
                      "bytes arrived and the bytes, and prints the name. A cut or malicious file lies about the "
                      "size. In that case, or if the name does not fit in name with the zero at the end, print -1.\n"
                      "Input 4 3 114 97 116 → rat\n"
                      "Input 2 50 114 → -1"},
            .hint = {"Chegaram n bytes, e um deles é o tamanho: sobram n - 1 letras. nome tem 8 casas, e uma é do "
                     "zero. Confira os dois limites antes do laço, e recuse tamanhos negativos.",
                     "n bytes arrived, and one of them is the size: n - 1 letters are left. name has 8 cells, and "
                     "one is for the zero. Check both limits before the loop, and refuse negative sizes."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    char nome[8];\n"
                       "    int n = ler();\n"
                       "    char *arquivo = malloc(n);\n"
                       "    if (arquivo == NULL) {\n"
                       "        return 1;\n"
                       "    }\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        arquivo[i] = ler();\n"
                       "    }\n"
                       "    int tamanho = arquivo[0];\n"
                       "    for (int i = 0; i < tamanho; i++) {\n"
                       "        nome[i] = arquivo[1 + i];\n"
                       "    }\n"
                       "    nome[tamanho] = 0;\n"
                       "    printf(\"%s\\n\", nome);\n"
                       "    free(arquivo);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <stdlib.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    char name[8];\n"
                          "    int n = ler();\n"
                          "    char *file = malloc(n);\n"
                          "    if (file == NULL) {\n"
                          "        return 1;\n"
                          "    }\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        file[i] = ler();\n"
                          "    }\n"
                          "    int size = file[0];\n"
                          "    for (int i = 0; i < size; i++) {\n"
                          "        name[i] = file[1 + i];\n"
                          "    }\n"
                          "    name[size] = 0;\n"
                          "    printf(\"%s\\n\", name);\n"
                          "    free(file);\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_trusted_size_make, .expect = trial_trusted_size_expect,
        },
    },
};
