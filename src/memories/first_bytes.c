/* Chapter 01, First Bytes: bytes, sizes and what a number is made of. */
#include "memories/exercises.h"
#include "memories/trials.h"

const MemoryExercise memories_first_bytes[MEMORIES_FIRST] = {
    {
        .mode = MEM_LEARN,
        .why = {"A RatVM usa int de 4 bytes e ponteiro de 4. Num PC de 64 bits, um ponteiro costuma ter 8, e long "
                "tem 4 ou 8 conforme o sistema. Só o char é sempre 1. Por isso escreva sizeof, e não o número que "
                "você viu numa máquina.",
                "The RatVM uses a 4-byte int and a 4-byte pointer. On a 64-bit PC a pointer usually has 8, and long "
                "has 4 or 8 depending on the system. Only char is always 1. That is why you write sizeof, and not "
                "the number you saw on one machine."},
        .mission = {
            .id = "mem_sizes", .concept = CONCEPT_VARIABLES,
            .title = {"O tamanho das coisas", "The size of things"},
            .brief = {"Cada tipo ocupa uma quantidade certa de bytes, e sizeof diz qual. Rode e veja, no F3, "
                      "quantas casas cada variável ocupa. Depois mude um tipo e compare.",
                      "Each type takes a certain number of bytes, and sizeof tells how many. Run it and see, with "
                      "F3, how many cells each variable takes. Then change a type and compare."},
            .hint = {"sizeof conta bytes, não valores. Num vetor, conta todos os elementos.",
                     "sizeof counts bytes, not values. In an array, it counts every element."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    char letra = 'R'; // uma casa\n"
                       "    short andar = 7; // duas\n"
                       "    int ratos = 1000; // quatro\n"
                       "    double peso = 0.5; // oito\n"
                       "    int celas[3] = {4, 5, 6}; // três vezes quatro\n"
                       "\n"
                       "    printf(\"%d %d %d %d\\n\", (int)sizeof letra, (int)sizeof andar, (int)sizeof ratos, (int)sizeof peso);\n"
                       "    printf(\"%d bytes, %d ints\\n\", (int)sizeof celas, (int)(sizeof celas / sizeof celas[0]));\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    char letter = 'R'; // one cell\n"
                          "    short level = 7; // two\n"
                          "    int rats = 1000; // four\n"
                          "    double weight = 0.5; // eight\n"
                          "    int cells[3] = {4, 5, 6}; // three times four\n"
                          "\n"
                          "    printf(\"%d %d %d %d\\n\", (int)sizeof letter, (int)sizeof level, (int)sizeof rats, (int)sizeof weight);\n"
                          "    printf(\"%d bytes, %d ints\\n\", (int)sizeof cells, (int)(sizeof cells / sizeof cells[0]));\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"sizeof v / sizeof v[0] conta os elementos e continua certo se o tipo mudar. Só vale onde o vetor "
                "foi declarado: numa função que recebe o vetor, o que chega é um endereço. O capítulo 03 volta a "
                "isso.",
                "sizeof v / sizeof v[0] counts the elements and stays right if the type changes. It only works "
                "where the array was declared: a function that receives the array gets an address. Chapter 03 comes "
                "back to this."},
        .mission = {
            .id = "mem_count_bytes", .concept = CONCEPT_ARRAYS,
            .title = {"Bytes ou elementos?", "Bytes or elements?"},
            .brief = {"Sem rodar: quais são os quatro números? Lembre que o texto \"rato\" guarda mais do que as "
                      "quatro letras.",
                      "Without running it: what are the four numbers? Remember that the text \"rato\" keeps more "
                      "than its four letters."},
            .hint = {"O texto termina com um byte zero. notas tem 6 shorts, de 2 bytes cada.",
                     "The text ends with a zero byte. marks has 6 shorts, of 2 bytes each."},
            .starter = "#include <stdio.h>\n"
                       "#include <string.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    char nome[] = \"rato\";\n"
                       "    short notas[6] = {0};\n"
                       "    printf(\"%d %d \", (int)sizeof nome, (int)strlen(nome));\n"
                       "    printf(\"%d %d\\n\", (int)sizeof notas, (int)(sizeof notas / sizeof notas[0]));\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "#include <string.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    char name[] = \"rato\";\n"
                          "    short marks[6] = {0};\n"
                          "    printf(\"%d %d \", (int)sizeof name, (int)strlen(name));\n"
                          "    printf(\"%d %d\\n\", (int)sizeof marks, (int)(sizeof marks / sizeof marks[0]));\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_PREDICT,
        .ask = ASK_OUTPUT,
        .why = {"Esta ordem se chama little-endian, e é a dos PCs. Outros aparelhos e muitos formatos de rede usam "
                "a contrária. Dentro de um programa não faz diferença. Ao gravar um arquivo ou enviar pela rede, "
                "escolha uma ordem e monte os bytes você mesmo.",
                "This order is called little-endian, and it is the one PCs use. Other devices and many network "
                "formats use the opposite. Inside one program it makes no difference. When writing a file or "
                "sending over the network, choose an order and put the bytes together yourself."},
        .mission = {
            .id = "mem_little_end", .concept = CONCEPT_POINTERS,
            .title = {"O número por dentro", "Inside the number"},
            .brief = {"O programa olha um int byte a byte. O número 1000 é 3 vezes 256, mais 232. A RatVM guarda "
                      "primeiro o byte que vale menos. Quais são os quatro números?",
                      "The program looks at an int byte by byte. The number 1000 is 3 times 256, plus 232. The "
                      "RatVM keeps the least significant byte first. What are the four numbers?"},
            .hint = {"São os bytes nos endereços de b até b + 3. O & 255 só evita que um char de 232 apareça como "
                     "negativo.",
                     "They are the bytes at the addresses from b to b + 3. The & 255 only keeps a char of 232 from "
                     "showing up as negative."},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = 1000;\n"
                       "    char *b = (char *)&n; // o mesmo endereço, lido de byte em byte\n"
                       "    for (int i = 0; i < 4; i++) {\n"
                       "        printf(\"%d \", b[i] & 255);\n"
                       "    }\n"
                       "    printf(\"\\n\");\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = 1000;\n"
                          "    char *b = (char *)&n; // the same address, read byte by byte\n"
                          "    for (int i = 0; i < 4; i++) {\n"
                          "        printf(\"%d \", b[i] & 255);\n"
                          "    }\n"
                          "    printf(\"\\n\");\n"
                          "    return 0;\n"
                          "}\n",
            .expect = memories_no_answer, .accepts = memories_any_output,
        },
    },
    {
        .mode = MEM_REPAIR,
        .why = {"Os 8 bits de baixo foram guardados, e o resto se perdeu sem aviso. Use int para contas. Um tipo "
                "menor vale a pena quando há muitos valores guardados e você conhece os limites deles: um milhão de "
                "idades em char ocupa um quarto do que ocuparia em int.",
                "The low 8 bits were kept, and the rest was lost with no warning. Use int for calculations. A "
                "smaller type is worth it when many values are stored and you know their limits: a million ages in "
                "char take a quarter of what they would take in int."},
        .mission = {
            .id = "mem_narrow", .concept = CONCEPT_VARIABLES,
            .title = {"Não coube", "It did not fit"},
            .brief = {"O programa lê n e n pesos, e mostra a soma. Com pesos pequenos acerta. Com 100 e 100, "
                      "responde -56, e a RatVM não acusa erro nenhum.\n"
                      "Entrada 2 100 100 → 200",
                      "The program reads n and n weights, and prints the sum. With small weights it is right. With "
                      "100 and 100 it answers -56, and the RatVM reports no error at all.\n"
                      "Input 2 100 100 → 200"},
            .hint = {"Um char tem 1 byte: na RatVM, vai de -128 a 127. O que acontece com 200?",
                     "A char has 1 byte: in the RatVM it goes from -128 to 127. What happens to 200?"},
            .starter = "#include <stdio.h>\n"
                       "\n"
                       "int main(void)\n"
                       "{\n"
                       "    int n = ler();\n"
                       "    char soma = 0;\n"
                       "    for (int i = 0; i < n; i++) {\n"
                       "        soma += ler();\n"
                       "    }\n"
                       "    printf(\"%d\\n\", soma);\n"
                       "    return 0;\n"
                       "}\n",
            .starter_en = "#include <stdio.h>\n"
                          "\n"
                          "int main(void)\n"
                          "{\n"
                          "    int n = ler();\n"
                          "    char sum = 0;\n"
                          "    for (int i = 0; i < n; i++) {\n"
                          "        sum += ler();\n"
                          "    }\n"
                          "    printf(\"%d\\n\", sum);\n"
                          "    return 0;\n"
                          "}\n",
            .make = trial_narrow_make, .expect = trial_narrow_expect,
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Ler qualquer objeto como char é permitido em C, e é assim que memcpy e os inspetores de memória "
                "trabalham. O contrário não vale: tratar bytes soltos como int pode falhar, e o capítulo 10 mostra "
                "por quê.",
                "Reading any object as char is allowed in C, and that is how memcpy and memory inspectors work. The "
                "opposite does not hold: treating loose bytes as an int may fail, and chapter 10 shows why."},
        .mission = {
            .id = "mem_byte_of", .concept = CONCEPT_POINTERS,
            .title = {"Um byte de cada vez", "One byte at a time"},
            .brief = {"Escreva byte_de(p, k): o valor, de 0 a 255, do byte que está k casas depois do endereço p. O "
                      "endereço chega como const void *, porque pode ser de qualquer coisa.\n"
                      "Com p no int 1000: byte_de(p, 0) é 232 e byte_de(p, 1) é 3.",
                      "Write byte_de(p, k): the value, from 0 to 255, of the byte that is k cells after the address "
                      "p. The address arrives as const void *, because it may belong to anything.\n"
                      "With p at the int 1000: byte_de(p, 0) is 232 and byte_de(p, 1) is 3."},
            .hint = {"void * não diz o tamanho do que aponta, e não dá para ler por ele. Guarde o endereço num "
                     "const char * e leia por ali. Um char pode ser negativo: & 255 fica só com os 8 bits.",
                     "void * does not say the size of what it points at, and you cannot read through it. Keep the "
                     "address in a const char * and read from there. A char may be negative: & 255 keeps only the 8 "
                     "bits."},
            .starter = "int byte_de(const void *p, int k)\n"
                       "{\n"
                       "    return 0;\n"
                       "}\n",
            .function = "byte_de",
            TRIAL(byte_of),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Você escreveu a memcpy. A da biblioteca faz o mesmo e costuma ser muito mais rápida, porque copia "
                "vários bytes por vez: use-a. Ela também não aceita áreas que se cruzam. Para isso existe memmove, "
                "no capítulo 03.",
                "You wrote memcpy. The library's does the same and is usually much faster, because it copies "
                "several bytes at a time: use it. It does not accept areas that overlap either. For that there is "
                "memmove, in chapter 03."},
        .mission = {
            .id = "mem_copy_bytes", .concept = CONCEPT_POINTERS,
            .title = {"Copiar sem saber o tipo", "Copying without knowing the type"},
            .brief = {"Escreva copia(destino, origem, n): copia n bytes de um lugar para o outro. A mesma função "
                      "serve para int, texto e struct. As duas áreas não se misturam, e nada além dos n bytes pode "
                      "mudar.",
                      "Write copia(destino, origem, n): it copies n bytes from one place to another. The same "
                      "function serves int, text and struct. The two areas do not mix, and nothing beyond the n "
                      "bytes may change. destino is where to, and origem is where from."},
            .hint = {"Dois ponteiros para char e um laço de n voltas. Não pare num byte zero: ele pode ser parte de "
                     "um número.",
                     "Two char pointers and a loop of n rounds. Do not stop at a zero byte: it may be part of a "
                     "number."},
            .starter = "void copia(void *destino, const void *origem, int n)\n"
                       "{\n"
                       "}\n",
            .function = "copia",
            TRIAL(copy_bytes),
        },
    },
    {
        .mode = MEM_BUILD,
        .why = {"Imagens TIFF usam esta mesma marca, e os protocolos da internet gravam primeiro o byte que vale "
                "mais. Montar o número com deslocamentos funciona em qualquer máquina, sem perguntar qual é a ordem "
                "dela. Copiar os quatro bytes com memcpy só serve quando quem gravou e quem lê usam a mesma ordem.",
                "TIFF images use this very mark, and internet protocols write the most significant byte first. "
                "Building the number with shifts works on any machine, without asking what its order is. Copying "
                "the four bytes with memcpy only works when writer and reader use the same order."},
        .mission = {
            .id = "mem_decode", .concept = CONCEPT_POINTERS,
            .title = {"Quem gravou o arquivo?", "Who wrote the file?"},
            .brief = {"Dois computadores gravaram inteiros em ordens opostas. O arquivo começa com uma marca: 'I' "
                      "'I' quer dizer que o byte que vale menos vem primeiro, e 'M' 'M', que ele vem por último. "
                      "Depois vêm um byte com a quantidade e quatro bytes por número.\n"
                      "Escreva decodifica(arquivo, valores), que põe os números em valores e devolve quantos são, "
                      "ou -1 se a marca é outra.",
                      "Two computers wrote integers in opposite orders. The file starts with a mark: 'I' 'I' means "
                      "that the least significant byte comes first, and 'M' 'M', that it comes last. Then come one "
                      "byte with the count and four bytes for each number.\n"
                      "Write decodifica(arquivo, valores), which puts the numbers in valores and returns how many "
                      "there are, or -1 if the mark is another one."},
            .hint = {"Leia cada byte com & 255, porque char tem sinal. O valor junta os quatro com deslocamentos de "
                     "0, 8, 16 e 24 bits. Só a ordem em que você os pega muda.",
                     "Read each byte with & 255, because char is signed. The value joins the four with shifts of 0, "
                     "8, 16 and 24 bits. Only the order you take them in changes."},
            .starter = "#include \"arquivo.h\"\n"
                       "\n"
                       "int decodifica(const char *arquivo, int *valores)\n"
                       "{\n"
                       "    // 1. confira a marca\n"
                       "    // 2. leia a quantidade\n"
                       "    // 3. monte cada número com os seus quatro bytes\n"
                       "    return -1;\n"
                       "}\n",
            .starter_en = "#include \"arquivo.h\"\n"
                          "\n"
                          "int decodifica(const char *arquivo, int *valores)\n"
                          "{\n"
                          "    // 1. check the mark\n"
                          "    // 2. read the count\n"
                          "    // 3. build each number from its four bytes\n"
                          "    return -1;\n"
                          "}\n",
            .function = "decodifica",
            TRIAL(decode),
        },
    },
};
