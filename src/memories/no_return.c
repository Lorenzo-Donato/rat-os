/* Chapter 03, Point of No Return: addresses and what may be done with them. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_point[MEMORIES_POINT] = {
    {
        .mode = MEM_LEARN,
        .why = {"Use um ponteiro quando alguém precisa mudar o que é de outro, quando copiar sairia caro, ou quando "
                "pode não haver nada, e NULL diz isso. Se basta ler um int, passe o valor: é mais simples e não "
                "pode apontar para o lugar errado.",
                "Use a pointer when someone must change what belongs to another, when copying would be expensive, "
                "or when there may be nothing, and NULL says so. If reading an int is enough, pass the value: it is "
                "simpler and cannot point at the wrong place."},
        .mission = {
            .id = "mem_address", .concept = CONCEPT_POINTERS,
            .title = {"O endereço de alguém", "Someone's address"},
            .brief = {"p guarda o endereço de x, não o valor. Rode e veja, no F3, x mudar numa linha que não fala "
                      "de x.",
                      "p keeps the address of x, not its value. Run it and see, with F3, x change on a line that "
                      "does not mention x."},
            .hint = {"& pergunta onde mora. * vai até lá. São caminhos opostos.",
                     "& asks where it lives. * goes there. They are opposite ways."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "void alimenta(int *fome)\n"
                       "{\n"
                       "    *fome = *fome - 3; // muda a variável de quem chamou\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int x = 10;\n"
                       "    int *p = &x; // p sabe onde x mora\n"
                       "    *p = 8; // escreve em x\n"
                       "    alimenta(&x);\n"
                       "    printf(\"%d %d %d\\n\", x, *p, p == &x);\n"
                       "    p = NULL; // agora não aponta para ninguém\n"
                       "    if (p != NULL) {\n"
                       "        printf(\"%d\\n\", *p);\n"
                       "    }\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "void feed(int *hunger)\n"
                          "{\n"
                          "    *hunger = *hunger - 3; // changes the caller's variable\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int x = 10;\n"
                          "    int *p = &x; // p knows where x lives\n"
                          "    *p = 8; // writes to x\n"
                          "    feed(&x);\n"
                          "    printf(\"%d %d %d\\n\", x, *p, p == &x);\n"
                          "    p = NULL; // now it points at no one\n"
                          "    if (p != NULL) {\n"
                          "        printf(\"%d\\n\", *p);\n"
                          "    }\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Em C, todo parâmetro é uma cópia, até o endereço. Por isso a função alcança x com *x, mas não "
                "consegue mudar para onde o ponteiro de quem chamou aponta. \"Por referência\" é um nome de outras "
                "linguagens: em C, o que existe é passar o endereço por valor. Prefira o valor quando basta ler.",
                "In C, every parameter is a copy, even an address. That is why the function reaches x with *x, but "
                "cannot change where the caller's pointer points. \"By reference\" is a name from other languages: "
                "in C, what exists is passing the address by value. Prefer the value when reading is enough."},
        .mission = {
            .id = "mem_three_ways", .concept = CONCEPT_POINTERS,
            .title = {"Quem muda de verdade?", "Who really changes?"},
            .brief = {"Três funções recebem três variáveis. Uma recebe o valor, outra escreve no endereço, a "
                      "terceira muda o próprio endereço. Quais são os três números?",
                      "Three functions get three variables. One gets the value, another writes to the address, the "
                      "third changes the address itself. What are the three numbers?"},
            .hint = {"O parâmetro é sempre uma cópia. Pergunte, em cada função: esta linha escreve na cópia ou no "
                     "lugar para onde ela aponta?",
                     "The parameter is always a copy. Ask, in each function: does this line write to the copy or to "
                     "the place it points at?"},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "void valor(int x)\n"
                       "{\n"
                       "    x = 9;\n"
                       "}\n"
                       "\n"
                       "void endereco(int *x)\n"
                       "{\n"
                       "    *x = 9;\n"
                       "}\n"
                       "\n"
                       "void outro_lugar(int *x)\n"
                       "{\n"
                       "    int nove = 9;\n"
                       "    x = &nove;\n"
                       "    *x = *x + 1;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int a = 1;\n"
                       "    int b = 2;\n"
                       "    int c = 3;\n"
                       "    valor(a);\n"
                       "    endereco(&b);\n"
                       "    outro_lugar(&c);\n"
                       "    printf(\"%d %d %d\\n\", a, b, c);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "void value(int x)\n"
                          "{\n"
                          "    x = 9;\n"
                          "}\n"
                          "\n"
                          "void address(int *x)\n"
                          "{\n"
                          "    *x = 9;\n"
                          "}\n"
                          "\n"
                          "void another_place(int *x)\n"
                          "{\n"
                          "    int nine = 9;\n"
                          "    x = &nine;\n"
                          "    *x = *x + 1;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int a = 1;\n"
                          "    int b = 2;\n"
                          "    int c = 3;\n"
                          "    value(a);\n"
                          "    address(&b);\n"
                          "    another_place(&c);\n"
                          "    printf(\"%d %d %d\\n\", a, b, c);\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"v[i] é só outro jeito de escrever *(v + i), e por isso p[-1] existe. A conta só vale dentro do "
                "mesmo vetor, ou uma casa depois do fim. Prefira índices quando deixam o código claro: o compilador "
                "costuma gerar o mesmo.",
                "v[i] is just another way of writing *(v + i), and that is why p[-1] exists. The arithmetic only "
                "holds inside the same array, or one cell past the end. Prefer indices when they make the code "
                "clear: the compiler usually produces the same."},
        .mission = {
            .id = "mem_walk", .concept = CONCEPT_POINTERS,
            .title = {"Passos de quatro bytes", "Steps of four bytes"},
            .brief = {"Somar 1 a um int * anda um int, e não um byte. Quais são os quatro números?",
                      "Adding 1 to an int * moves by one int, and not by one byte. What are the four numbers?"},
            .hint = {"p sai de v + 1 e anda mais 2. A diferença de dois ponteiros conta elementos. A dos mesmos "
                     "endereços como char * conta bytes.",
                     "p leaves v + 1 and moves 2 more. The difference of two pointers counts elements. That of the "
                     "same addresses as char * counts bytes."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int v[5] = {10, 20, 30, 40, 50};\n"
                       "    int *p = v + 1;\n"
                       "    p += 2;\n"
                       "    printf(\"%d %d \", *p, p[-1]);\n"
                       "    printf(\"%d \", (int)(p - v));\n"
                       "    printf(\"%d\\n\", (int)((char *)p - (char *)v));\n"
                       "    return 0;\n"
                       "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"*p++ aparece em muito código que percorre texto, e vale a pena saber ler. Ao escrever, duas linhas "
                "simples, com a leitura numa e o passo na outra, dizem o mesmo e enganam menos.",
                "*p++ appears in a lot of code that walks through text, and it is worth knowing how to read. When "
                "writing, two simple lines, with the read in one and the step in the other, say the same and "
                "mislead less."},
        .mission = {
            .id = "mem_star_plus", .concept = CONCEPT_POINTERS,
            .title = {"Quem anda, quem cresce", "Who walks, who grows"},
            .brief = {"*p++ e (*p)++ parecem iguais. Um anda, o outro muda o valor. Quais são os cinco números?",
                      "*p++ and (*p)++ look the same. One walks, the other changes the value. What are the five "
                      "numbers?"},
            .hint = {"Em *p++, o ++ é do ponteiro: lê e depois anda. Em (*p)++, é do valor: lê e depois soma.",
                     "In *p++, the ++ belongs to the pointer: read, then walk. In (*p)++, it belongs to the value: "
                     "read, then add."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int v[3] = {5, 6, 7};\n"
                       "    int *p = v;\n"
                       "    int a = *p++;\n"
                       "    int b = (*p)++;\n"
                       "    printf(\"%d %d \", a, b);\n"
                       "    printf(\"%d %d %d\\n\", v[0], v[1], (int)(p - v));\n"
                       "    return 0;\n"
                       "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"char a[] é dono de uma cópia do texto, e pode mudá-la. char *p só sabe onde um texto está: se for "
                "entre aspas, ele é só para leitura, e const char * deixa isso escrito. Num PC de 64 bits, sizeof p "
                "seria 8. Para saber quantas letras há, use strlen, e não sizeof.",
                "char a[] owns a copy of the text, and may change it. char *p only knows where a text is: if it is "
                "one in quotes, it is read-only, and const char * puts that in writing. On a 64-bit PC, sizeof p "
                "would be 8. To know how many letters there are, use strlen, not sizeof."},
        .mission = {
            .id = "mem_text_or_arrow", .concept = CONCEPT_POINTERS,
            .title = {"O texto e a seta", "The text and the arrow"},
            .brief = {"a é um vetor com o texto dentro. p é um ponteiro para um texto que mora em outro lugar. O que "
                      "o programa mostra?",
                      "a is an array with the text inside. p is a pointer to a text that lives somewhere else. What "
                      "does the program print?"},
            .hint = {"sizeof a conta as letras e o \\0. sizeof p é o tamanho de um endereço, 4 bytes na RatVM. "
                     "Depois de p = a, há dois nomes para o mesmo texto.",
                     "sizeof a counts the letters and the \\0. sizeof p is the size of an address, 4 bytes in the "
                     "RatVM. After p = a, there are two names for the same text."},
            .starter = "#include <stdio.h>\n"
                       "#include <string.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    char a[] = \"ratos\";\n"
                       "    char *p = \"queijo\";\n"
                       "    printf(\"%d %d \", (int)sizeof a, (int)sizeof p);\n"
                       "    printf(\"%d \", (int)strlen(p));\n"
                       "    p = a;\n"
                       "    p[0] = 'g';\n"
                       "    p++;\n"
                       "    printf(\"%s %s\\n\", a, p);\n"
                       "    return 0;\n"
                       "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Uma fila de char * custa pouco: ordenar ou trocar dois textos mexe só em endereços. É assim que "
                "argv chega à main. Quando todos os textos têm um tamanho máximo pequeno e vão mudar, uma matriz de "
                "char guarda tudo num bloco só e é mais simples.",
                "A row of char * costs little: sorting or swapping two texts only moves addresses. That is how argv "
                "reaches main. When all the texts have a small maximum size and will change, a matrix of char keeps "
                "everything in a single block and is simpler."},
        .mission = {
            .id = "mem_row_of_texts", .concept = CONCEPT_POINTERS,
            .title = {"Uma fila de textos", "A row of texts"},
            .brief = {"nomes é uma fila de char *, e p, um char **, anda por ela. Onde o + 1 anda um texto, e onde "
                      "anda uma letra? Escreva o que sai.",
                      "nomes is a row of char *, and p, a char **, walks through it. Where does + 1 move by a text, "
                      "and where by a letter? Write what comes out."},
            .hint = {"*p é um texto, e p + 1 é o texto seguinte. *p + 1 é o mesmo texto, sem a primeira letra. **p é "
                     "uma letra só.",
                     "*p is a text, and p + 1 is the next text. *p + 1 is the same text, without its first letter. "
                     "**p is a single letter."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    char *nomes[] = {\"rita\", \"caco\", \"nina\"};\n"
                       "    char **p = nomes;\n"
                       "    printf(\"%s \", *(p + 1));\n"
                       "    printf(\"%s \", *p + 1);\n"
                       "    p++;\n"
                       "    printf(\"%c \", **p);\n"
                       "    printf(\"%c\\n\", p[1][2]);\n"
                       "    return 0;\n"
                       "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Ao passar um vetor, só o endereço do primeiro elemento viaja. O tamanho precisa ir junto, num "
                "parâmetro n ou num ponteiro para o fim. É também por isso que passar um vetor enorme é barato, e "
                "que a função mexe no original.",
                "When an array is passed, only the address of its first element travels. The size must go along, in "
                "a parameter n or in a pointer to the end. That is also why passing a huge array is cheap, and why "
                "the function touches the original."},
        .mission = {
            .id = "mem_param_size", .concept = CONCEPT_ARRAYS,
            .title = {"O vetor que encolheu", "The array that shrank"},
            .brief = {"soma recebe um vetor e tenta descobrir o tamanho dele com sizeof. O programa lê 6 números e "
                      "devia mostrar a soma, mas só o primeiro entra na conta.\n"
                      "Entrada 1 2 3 4 5 6 → 21",
                      "sum receives an array and tries to find its size with sizeof. The program reads 6 numbers "
                      "and should print the sum, but only the first one is counted.\n"
                      "Input 1 2 3 4 5 6 → 21"},
            .hint = {"Num parâmetro, int v[] é outro jeito de escrever int *v. sizeof v é o tamanho de um ponteiro. "
                     "Quem sabe o tamanho é a main.",
                     "In a parameter, int v[] is another way of writing int *v. sizeof v is the size of a pointer. "
                     "The one who knows the size is main."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int soma(int v[])\n"
                       "{\n"
                       "    int total = 0;\n"
                       "    int n = sizeof v / sizeof v[0];\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        total += v[i];\n"
                       "    }\n"
                       "    return total;\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int v[6];\n"
                       "    for (int i = 0; i < 6; i++) {\n"
                       "        v[i] = ler();\n"
                       "    }\n"
                       "    printf(\"%d\\n\", soma(v));\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int sum(int v[])\n"
                          "{\n"
                          "    int total = 0;\n"
                          "    int n = sizeof v / sizeof v[0];\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        total += v[i];\n"
                          "    }\n"
                          "    return total;\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int v[6];\n"
                          "    for (int i = 0; i < 6; i++) {\n"
                          "        v[i] = ler();\n"
                          "    }\n"
                          "    printf(\"%d\\n\", sum(v));\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_param_size_make, .expect = trial_param_size_expect,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"NULL não é um lugar: é o aviso de que não há lugar. Dê um endereço de verdade ao ponteiro assim "
                "que o declarar, ou NULL, e então teste antes de usar. Sem valor inicial ele teria um endereço "
                "qualquer, e o erro apareceria longe daqui.",
                "NULL is not a place: it is the notice that there is no place. Give the pointer a real address as "
                "soon as you declare it, or NULL, and then test it before use. With no initial value it would hold "
                "any address at all, and the error would show up far from here."},
        .mission = {
            .id = "mem_nowhere", .concept = CONCEPT_POINTERS,
            .title = {"Apontar para onde?", "Pointing where?"},
            .brief = {"O programa lê n e n números, e devia mostrar o maior deles e a posição. No empate, vale o "
                      "primeiro. O ponteiro maior começa sem apontar para lugar nenhum.\n"
                      "Entrada 3 4 9 2 → 9 1",
                      "The program reads n and n numbers, and should print the largest and its position. In a tie, "
                      "the first one counts. The pointer largest starts out pointing nowhere.\n"
                      "Input 3 4 9 2 → 9 1"},
            .hint = {"O primeiro número já é um bom candidato a maior. Comece por ele.",
                     "The first number is already a good candidate for the largest. Start with it."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int v[50];\n"
                       "    int n = ler();\n"
                       "    int *maior = NULL;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        v[i] = ler();\n"
                       "        if (v[i] > *maior) {\n"
                       "            maior = &v[i];\n"
                       "        }\n"
                       "    }\n"
                       "    printf(\"%d %d\\n\", *maior, (int)(maior - v));\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int v[50];\n"
                          "    int n = ler();\n"
                          "    int *largest = NULL;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        v[i] = ler();\n"
                          "        if (v[i] > *largest) {\n"
                          "            largest = &v[i];\n"
                          "        }\n"
                          "    }\n"
                          "    printf(\"%d %d\\n\", *largest, (int)(largest - v));\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_nowhere_make, .expect = trial_nowhere_expect,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"A função só muda o que alcança pelo endereço. Para entregar um bloco novo, há dois caminhos: "
                "receber int ** e escrever em *v, ou devolver o ponteiro com return. Com uma resposta só, devolver é "
                "mais claro. Com ** sobra o return para dizer se deu certo.",
                "A function only changes what it reaches through the address. To hand over a new block, there are "
                "two ways: getting an int ** and writing to *v, or giving the pointer back with return. With a "
                "single answer, returning is clearer. With ** the return is free to say whether it worked."},
        .mission = {
            .id = "mem_lost_block", .concept = CONCEPT_HEAP,
            .title = {"O bloco que não chegou", "The block that never arrived"},
            .brief = {"cria pede um bloco e o preenche com os quadrados, mas a main continua com NULL. Conserte, sem "
                      "usar uma variável global. O programa lê n e mostra a soma dos quadrados de 0 até n - "
                      "1.\nEntrada 4 → 14",
                      "make asks for a block and fills it with the squares, but main still has NULL. Repair it, "
                      "without a global variable. The program reads n and prints the sum of the squares from 0 to n "
                      "- 1.\nInput 4 → 14"},
            .hint = {"v = malloc(...) muda a cópia do ponteiro. Passe &v, receba int **v, e use *v e (*v)[i].",
                     "v = malloc(...) changes the copy of the pointer. Pass &v, take int **v, and use *v and (*v)[i]."},
            .starter = "#include <stdio.h>\n"
                       "#include <stdlib.h>\n"
                       "\n"
                       "void cria(int *v, int n)\n"
                       "{\n"
                       "    v = malloc(n * sizeof(int));\n"
                       "    if (v == NULL) {\n"
                       "        return;\n"
                       "    }\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        v[i] = i * i;\n"
                       "    }\n"
                       "}\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    int *v = NULL;\n"
                       "    cria(v, n);\n"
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
                          "void make(int *v, int n)\n"
                          "{\n"
                          "    v = malloc(n * sizeof(int));\n"
                          "    if (v == NULL) {\n"
                          "        return;\n"
                          "    }\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        v[i] = i * i;\n"
                          "    }\n"
                          "}\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    int *v = NULL;\n"
                          "    make(v, n);\n"
                          "    int sum = 0;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        sum += v[i];\n"
                          "    }\n"
                          "    printf(\"%d\\n\", sum);\n"
                          "    free(v);\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_lost_block_make, .expect = trial_lost_block_expect, .need = NEED_HEAP,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Dois ponteiros descrevem qualquer trecho, sem copiar nada: procura(p + 1, fim, x) continua de onde "
                "parou. O fim fica de fora, e assim o tamanho é fim - inicio e o trecho vazio não é caso especial. "
                "Apontar para uma casa depois do fim é permitido. Ler ali, não.",
                "Two pointers describe any stretch, without copying anything: procura(p + 1, fim, x) goes on from "
                "where it stopped. The end stays out, and so the size is fim - inicio and the empty stretch is no "
                "special case. Pointing at one cell past the end is allowed. Reading there is not."},
        .mission = {
            .id = "mem_range", .concept = CONCEPT_POINTERS,
            .title = {"Do começo ao fim", "From start to end"},
            .brief = {"Escreva procura(inicio, fim, alvo): o endereço do primeiro valor igual a alvo, a partir de "
                      "inicio. fim é a casa logo depois da última: não a leia. Se não houver, devolva fim.\n"
                      "Quando inicio == fim, o trecho está vazio.",
                      "Write procura(inicio, fim, alvo): the address of the first value equal to alvo, from inicio "
                      "on. fim is the cell right after the last one: do not read it. If there is none, return fim.\n"
                      "When inicio == fim, the stretch is empty. inicio is the start, fim the end and alvo the "
                      "target."},
            .hint = {"Ande com o próprio inicio, enquanto for diferente de fim. Compare antes de ler.",
                     "Walk with inicio itself, while it differs from fim. Compare before reading."},
            .starter = "const int *procura(const int *inicio, const int *fim, int alvo)\n"
                       "{\n"
                       "    return fim;\n"
                       "}\n",
            .function = "procura",
            TRIAL(range),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Você escreveu a memmove, que a RatVM não tem. memcpy supõe que as áreas não se cruzam, e ela não "
                "supõe nada. Abrir espaço no meio de um vetor, ou fechar um buraco, pede memmove. Na dúvida, ela é "
                "a escolha segura: a diferença de tempo costuma ser pequena.",
                "You wrote memmove, which the RatVM does not have. memcpy assumes that the areas do not overlap, "
                "and memmove assumes nothing. Making room in the middle of an array, or closing a hole, calls for "
                "memmove. When in doubt it is the safe choice: the difference in time is usually small."},
        .mission = {
            .id = "mem_overlap", .concept = CONCEPT_POINTERS,
            .title = {"Mudança no mesmo corredor", "Moving in the same corridor"},
            .brief = {"Escreva move(destino, origem, n): copia n bytes, mesmo que as duas áreas se cruzem. No fim, "
                      "destino deve ter o que estava em origem antes. As duas áreas ficam no mesmo vetor. Não use "
                      "malloc.\n"
                      "Com abcdef, mover 4 bytes do começo para a posição 2 dá ababcd.",
                      "Write move(destino, origem, n): it copies n bytes, even if the two areas overlap. At the "
                      "end, destino must have what was in origem before. Both areas are in the same array. Do not "
                      "use malloc.\n"
                      "With abcdef, moving 4 bytes from the start to position 2 gives ababcd."},
            .hint = {"Se destino vem depois de origem, copiar do começo estraga bytes ainda não lidos. Nesse caso, "
                     "comece pelo fim.",
                     "If destino comes after origem, copying from the start ruins bytes not yet read. In that case, "
                     "start from the end."},
            .starter = "void move(void *destino, const void *origem, int n)\n"
                       "{\n"
                       "    char *d = destino;\n"
                       "    const char *o = origem;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        d[i] = o[i];\n"
                       "    }\n"
                       "}\n",
            .function = "move",
            TRIAL(overlap),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Com o endereço do elo, o primeiro nó deixa de ser caso especial. Dois asteriscos pedem cuidado de "
                "quem lê, então use-os quando a função precisa mudar um ponteiro de quem chamou. Devolver a nova "
                "lista também funciona, se quem chama não esquecer de guardá-la.",
                "With the address of the link, the first node is no longer a special case. Two stars ask for care "
                "from whoever reads, so use them when the function must change a pointer of the caller's. Returning "
                "the new list works too, if the caller does not forget to keep it."},
        .mission = {
            .id = "mem_two_stars", .concept = CONCEPT_HEAP,
            .title = {"O endereço do elo", "The address of the link"},
            .brief = {"Escreva tira(lista, valor): tira da lista todos os nós com aquele valor e libera cada um. "
                      "lista é o endereço do ponteiro que guarda o primeiro nó, porque o primeiro também pode sair.\n"
                      "Tirar 2 de 2 5 2 2 7 deixa 5 7.",
                      "Write tira(lista, valor): it takes every node with that value off the list and frees each "
                      "one. lista is the address of the pointer that keeps the first node, because the first one "
                      "may leave too.\n"
                      "Taking 2 off 2 5 2 2 7 leaves 5 7."},
            .hint = {"*lista é o elo que leva ao nó atual. Para tirar, guarde o nó, faça o elo pular para o próximo "
                     "e só então libere. Para ficar, ande: lista = &(*lista)->prox.",
                     "*lista is the link that leads to the current node. To take it off, keep the node, make the "
                     "link skip to the next and only then free it. To keep it, walk: lista = &(*lista)->prox."},
            .starter = "#include <stdlib.h>\n"
                       "#include \"lista.h\"\n"
                       "\n"
                       "void tira(No **lista, int valor)\n"
                       "{\n"
                       "}\n",
            .function = "tira",
            TRIAL(two_stars),
        },
    },
};
