/* What R-07 explains: the sums behind loops, arrays and searches. */
#include "guide/whys_parts.h"

const WhyNote whys_code[] = {
    {.id = "zero", .words = "<n;", .topics = "vetores acumuladores tabela", .activities = "field:rota",
     .question = {"Por que contar a partir de 0?", "Why count from 0?"},
     .body = {"O índice não é a ordem do valor: é quantas casas pular a partir do começo. Para chegar ao primeiro, não se pula nenhuma.\n"
              "\n"
              "    v        7   4   9\n"
              "    índice   0   1   2\n"
              "\n"
              "Com n valores, o último exige pular n - 1. Por isso o laço é este:\n"
              "\n"
              "    for (int i = 0; i < n; i++)\n"
              "\n"
              "Ele passa por 0, 1, 2... até n - 1, que são exatamente n voltas. Com i <= n haveria uma volta a mais, e v[n] já é memória de outro.",
              "The index is not the rank of the value: it is how many cells to skip from the start. To reach the first one, you skip none.\n"
              "\n"
              "    v       7   4   9\n"
              "    index   0   1   2\n"
              "\n"
              "With n values, the last one asks for n - 1 skips. That is why the loop is this:\n"
              "\n"
              "    for (int i = 0; i < n; i++)\n"
              "\n"
              "It goes through 0, 1, 2... up to n - 1, which is exactly n rounds. With i <= n there would be one more, and v[n] is already someone else's memory."}},
    {.id = "intervalo", .words = "", .topics = "lacos", .activities = "mission:ronda mission:alarme",
     .question = {"Quantas voltas um laço dá?", "How many rounds does a loop make?"},
     .body = {"Conte os valores que i assume, e não os números que você vê escritos.\n"
              "\n"
              "    for (int i = 0; i < 5; i++)     0 1 2 3 4      5 voltas\n"
              "    for (int i = 1; i <= 5; i++)    1 2 3 4 5      5 voltas\n"
              "    for (int i = 0; i <= 5; i++)    0 1 2 3 4 5    6 voltas\n"
              "\n"
              "O teste acontece antes de cada volta, inclusive da primeira. Se ele já começa falso, o laço não roda nenhuma vez.\n"
              "\n"
              "No fim, i vale o primeiro número que não passou no teste: 5 no primeiro caso.\n"
              "\n"
              "# Experimente\n"
              "Escreva os valores de i no papel para n = 2. Erros de um a mais ou um a menos aparecem logo.",
              "Count the values i takes, not the numbers you see written.\n"
              "\n"
              "    for (int i = 0; i < 5; i++)     0 1 2 3 4      5 rounds\n"
              "    for (int i = 1; i <= 5; i++)    1 2 3 4 5      5 rounds\n"
              "    for (int i = 0; i <= 5; i++)    0 1 2 3 4 5    6 rounds\n"
              "\n"
              "The test happens before each round, the first included. If it is false from the start, the loop never runs.\n"
              "\n"
              "At the end, i holds the first number that failed the test: 5 in the first case.\n"
              "\n"
              "# Try it\n"
              "Write the values of i on paper for n = 2. One too many or one too few shows at once."}},
    {.id = "neutro", .words = "soma sum", .topics = "acumuladores", .activities = "mission:ronda mission:soma_v mission:maior",
     .question = {"Por que a soma começa em 0?", "Why does the sum start at 0?"},
     .body = {"O começo precisa ser um valor que não mude o resultado:\n"
              "\n"
              "    soma         0     porque 0 + x é x\n"
              "    produto      1     porque 1 * x é x\n"
              "    maior        o primeiro valor lido\n"
              "\n"
              "Um produto que começa em 0 fica em 0 para sempre. E um maior que começa em 0 erra quando todos os números são negativos: nenhum deles passa de 0.\n"
              "\n"
              "Se você não der valor nenhum, a variável tem o que estava na memória, e a soma sai diferente a cada vez.",
              "The start must be a value that does not change the result:\n"
              "\n"
              "    sum          0     because 0 + x is x\n"
              "    product      1     because 1 * x is x\n"
              "    largest      the first value read\n"
              "\n"
              "A product that starts at 0 stays at 0 forever. And a largest that starts at 0 is wrong when all the numbers are negative: none of them passes 0.\n"
              "\n"
              "If you give no value at all, the variable holds whatever was in memory, and the sum comes out different each time."}},
    {.id = "atribuir", .words = "", .topics = "variaveis", .activities = "mission:acordar",
     .question = {"Por que x = x + 1 faz sentido?", "Why does x = x + 1 make sense?"},
     .body = {"Em C, = não é \"igual\". É uma ordem: calcule o lado direito e guarde na variável da esquerda.\n"
              "\n"
              "    int x = 4;\n"
              "    x = x + 1;\n"
              "\n"
              "O lado direito é calculado primeiro: 4 + 1 é 5. Só depois o 5 entra em x, no lugar do 4.\n"
              "\n"
              "Para perguntar se dois valores são iguais, use dois sinais: ==. Trocar um pelo outro dentro de um if é um erro comum: if (x = 5) guarda 5 em x e é sempre verdadeiro.",
              "In C, = is not \"equals\". It is an order: work out the right side and keep it in the variable on the left.\n"
              "\n"
              "    int x = 4;\n"
              "    x = x + 1;\n"
              "\n"
              "The right side is worked out first: 4 + 1 is 5. Only then does 5 go into x, in place of 4.\n"
              "\n"
              "To ask whether two values are equal, use two signs: ==. Mixing them up inside an if is a common mistake: if (x = 5) keeps 5 in x and is always true."}},
    {.id = "divisao", .words = "double float /2", .topics = "", .activities = "mission:tipos mission:racao problem:cp_sacks problem:cp_pairs",
     .question = {"Por que 7 / 2 dá 3?", "Why is 7 / 2 equal to 3?"},
     .body = {"Com dois inteiros, a resposta também é inteira, e a parte depois da vírgula é jogada fora. Não há arredondamento: 7 / 2 é 3, e 99 / 100 é 0.\n"
              "\n"
              "O que sobra não se perde de vista. O operador % mostra:\n"
              "\n"
              "    7 / 2 = 3        7 % 2 = 1        3 * 2 + 1 = 7\n"
              "\n"
              "Para ter 3.5, um dos lados precisa ser decimal antes da divisão: (double)a / b. Converter depois não adianta: (double)(a / b) dá 3.0.\n"
              "\n"
              "Muitas vezes a divisão inteira é o que se quer: com 7 luvas se formam 3 pares.",
              "With two integers, the answer is an integer too, and what comes after the point is thrown away. There is no rounding: 7 / 2 is 3, and 99 / 100 is 0.\n"
              "\n"
              "What is left is not lost from sight. The operator % shows it:\n"
              "\n"
              "    7 / 2 = 3        7 % 2 = 1        3 * 2 + 1 = 7\n"
              "\n"
              "To get 3.5, one side must be decimal before the division: (double)a / b. Converting afterwards does not help: (double)(a / b) is 3.0.\n"
              "\n"
              "Often the whole division is just what you want: 7 gloves make 3 pairs."}},
    {.id = "arredonda", .words = "+7)/8 +3)/4", .topics = "memorias-10", .activities = "exercise:mem_align_up exercise:mem_arena_alloc exercise:mem_slot_size mission:paginas",
     .question = {"Por que (n + 7) / 8 * 8?", "Why (n + 7) / 8 * 8?"},
     .body = {"A divisão inteira arredonda para baixo. Para subir até o próximo múltiplo de 8, some antes o quase inteiro: 8 - 1 = 7.\n"
              "\n"
              "    n = 13    13 + 7 = 20    20 / 8 = 2    2 * 8 = 16\n"
              "    n = 16    16 + 7 = 23    23 / 8 = 2    2 * 8 = 16\n"
              "\n"
              "Somar 7 passa do múltiplo seguinte só quando n ainda não era múltiplo. Com 8 seria demais: 16 viraria 24.\n"
              "\n"
              "Para qualquer tamanho a, a conta é (n + a - 1) / a * a. Sem o * a no fim, ela diz quantas caixas de tamanho a são precisas.",
              "Whole division rounds down. To go up to the next multiple of 8, first add almost a whole one: 8 - 1 = 7.\n"
              "\n"
              "    n = 13    13 + 7 = 20    20 / 8 = 2    2 * 8 = 16\n"
              "    n = 16    16 + 7 = 23    23 / 8 = 2    2 * 8 = 16\n"
              "\n"
              "Adding 7 only passes the next multiple when n was not a multiple yet. With 8 it would be too much: 16 would become 24.\n"
              "\n"
              "For any size a, the sum is (n + a - 1) / a * a. Without the * a at the end, it tells how many boxes of size a are needed."}},
    {.id = "algarismos", .words = "%10 /10", .topics = "", .activities = "mission:numero problem:cp_mirror mission:relogio",
     .question = {"Por que % 10 tira o último algarismo?", "Why does % 10 take the last digit?"},
     .body = {"Todo número é uma parte com dezenas inteiras mais o último algarismo:\n"
              "\n"
              "    472 = 47 * 10 + 2\n"
              "    472 % 10 = 2        472 / 10 = 47\n"
              "\n"
              "Repetindo, os algarismos saem do último para o primeiro: 2, 7, 4. Quando sobra 0, acabou.\n"
              "\n"
              "Na tabela de letras, os algarismos estão em ordem, a partir de '0'. Por isso '0' + 7 é a letra '7'.",
              "Every number is a part with whole tens plus the last digit:\n"
              "\n"
              "    472 = 47 * 10 + 2\n"
              "    472 % 10 = 2        472 / 10 = 47\n"
              "\n"
              "Repeating, the digits come out from last to first: 2, 7, 4. When 0 is left, it is over.\n"
              "\n"
              "In the table of letters, the digits are in order, starting at '0'. That is why '0' + 7 is the letter '7'."}},
    {.id = "desenho", .words = "", .topics = "desenhos", .activities = "mission:piramide mission:escada mission:losango",
     .question = {"De onde vem 2 * i + 1 na pirâmide?", "Where does 2 * i + 1 in the pyramid come from?"},
     .body = {"Escreva os números antes de escrever o laço. Para uma pirâmide de 3 linhas:\n"
              "\n"
              "    linha i   espaços   caixas\n"
              "    0         2         1\n"
              "    1         1         3\n"
              "    2         0         5\n"
              "\n"
              "As caixas crescem de 2 em 2, uma de cada lado, e começam em 1: são 2 * i + 1. Os espaços diminuem de 1 em 1, a partir de n - 1: são n - 1 - i.\n"
              "\n"
              "A regra vale para qualquer desenho. Se a coluna cresce de k em k, a fórmula é k * i mais o valor da linha 0.",
              "Write the numbers before writing the loop. For a pyramid of 3 lines:\n"
              "\n"
              "    line i   spaces   boxes\n"
              "    0        2        1\n"
              "    1        1        3\n"
              "    2        0        5\n"
              "\n"
              "The boxes grow by 2, one on each side, and start at 1: they are 2 * i + 1. The spaces go down by 1, from n - 1: they are n - 1 - i.\n"
              "\n"
              "The rule works for any drawing. If the column grows by k, the formula is k * i plus the value on line 0."}},
    {.id = "funcao", .words = "", .topics = "funcoes main", .activities = "mission:area mission:valor mission:saida field:caminho",
     .question = {"Para onde vai o valor do return?", "Where does the value of return go?"},
     .body = {"Ele volta para o lugar da chamada, como se estivesse escrito ali.\n"
              "\n"
              "    int a = area(3, 4);     o mesmo que   int a = 12;\n"
              "\n"
              "Se ninguém guarda nem usa, o valor se perde. E return encerra a função na hora: o que vem depois não roda.\n"
              "\n"
              "Em main, quem recebe é o sistema. Por costume, 0 quer dizer \"deu certo\", e qualquer outro número diz qual foi o problema. Há um só jeito de dar certo e muitos de dar errado, então o 0 ficou com o sucesso.",
              "It goes back to the place of the call, as if it were written there.\n"
              "\n"
              "    int a = area(3, 4);     the same as   int a = 12;\n"
              "\n"
              "If nobody keeps or uses it, the value is lost. And return ends the function at once: what comes after does not run.\n"
              "\n"
              "In main, the system receives it. By custom, 0 means \"it worked\", and any other number tells what the problem was. There is a single way to succeed and many to fail, so 0 went to success."}},
    {.id = "sesenao", .words = "else", .topics = "condicoes", .activities = "field:curva mission:porta",
     .question = {"Por que a ordem dos ifs importa?", "Why does the order of the ifs matter?"},
     .body = {"O programa lê de cima para baixo e para no primeiro que serve. Quem chega ao segundo já sabe que o primeiro falhou.\n"
              "\n"
              "    if (t > 70) { ... }\n"
              "    else if (t > 30) { ... }     aqui t já é 70 ou menos\n"
              "    else { ... }                 e aqui, 30 ou menos\n"
              "\n"
              "Se você trocar a ordem, t = 80 entra em t > 30 e nunca chega ao teste de 70.\n"
              "\n"
              "Comece pelo caso mais específico ou mais urgente. Na Arena é o perigo, depois a carga cheia, depois a comida.",
              "The program reads from top to bottom and stops at the first that fits. Whoever reaches the second already knows the first one failed.\n"
              "\n"
              "    if (t > 70) { ... }\n"
              "    else if (t > 30) { ... }     here t is already 70 or less\n"
              "    else { ... }                 and here, 30 or less\n"
              "\n"
              "If you swap the order, t = 80 goes into t > 30 and never reaches the test for 70.\n"
              "\n"
              "Start with the most specific or most urgent case. In the Arena that is danger, then full cheeks, then food."}},
    {.id = "recursao", .words = "", .topics = "arvore", .activities = "mission:mdc mission:ilhas mission:degraus problem:cp_puddles problem:cp_queens problem:cp_stairs",
     .question = {"Como uma função pode chamar a si mesma?", "How can a function call itself?"},
     .body = {"Cada chamada tem as suas próprias variáveis, em cima das anteriores, como pratos empilhados. A de cima termina, e a de baixo continua de onde parou.\n"
              "\n"
              "    altura(raiz)\n"
              "      altura(filho)\n"
              "        altura(vazio) = 0\n"
              "      1 + 0 = 1\n"
              "    1 + 1 = 2\n"
              "\n"
              "Duas coisas são obrigatórias: um caso que responde sem chamar ninguém, e uma chamada sempre sobre algo menor. Sem elas, a pilha cresce até acabar a memória.\n"
              "\n"
              "Para escrever, confie: suponha que a chamada menor já responde certo e use a resposta dela.",
              "Each call has its own variables, on top of the previous ones, like stacked plates. The top one ends, and the one below goes on from where it stopped.\n"
              "\n"
              "    height(root)\n"
              "      height(child)\n"
              "        height(empty) = 0\n"
              "      1 + 0 = 1\n"
              "    1 + 1 = 2\n"
              "\n"
              "Two things are a must: a case that answers without calling anyone, and a call that is always about something smaller. Without them, the stack grows until memory runs out.\n"
              "\n"
              "To write one, trust it: suppose the smaller call already answers right and use its answer."}},
    {.id = "bordas", .words = ">=0&&", .topics = "", .activities = "mission:labirinto mission:mapa_din problem:cp_puddles problem:cp_spiral",
     .question = {"Por que testar os limites antes de olhar?", "Why test the limits before looking?"},
     .body = {"Na borda, x + 1 ou y - 1 pode cair fora do mapa. Fora dele a memória é de outro, e ler ali é erro.\n"
              "\n"
              "    if (nx >= 0 && nx < w && ny >= 0 && ny < h && m[ny][nx] == 0)\n"
              "\n"
              "A ordem importa: && lê da esquerda para a direita e para no primeiro falso. Se nx está fora, m[ny][nx] nem é lido.\n"
              "\n"
              "São quatro testes porque há quatro lados. Quem esquece um só percebe quando o rato chega àquele canto.",
              "At the border, x + 1 or y - 1 may fall outside the map. Outside it, memory belongs to someone else, and reading there is a mistake.\n"
              "\n"
              "    if (nx >= 0 && nx < w && ny >= 0 && ny < h && m[ny][nx] == 0)\n"
              "\n"
              "The order matters: && reads from left to right and stops at the first false. If nx is outside, m[ny][nx] is not even read.\n"
              "\n"
              "There are four tests because there are four sides. Whoever forgets one only notices when the rat reaches that corner."}},
    {.id = "circular", .words = "%8] %n]", .topics = "memorias-2", .activities = "problem:cp_josephus problem:cp_caesar exercise:mem_history mission:proxima",
     .question = {"Por que o resto faz dar a volta?", "Why does the remainder go around?"},
     .body = {"Contar com resto por n é andar numa roda de n lugares:\n"
              "\n"
              "    i          6   7   8   9   10\n"
              "    i % 8      6   7   0   1   2\n"
              "\n"
              "Depois da casa 7 vem a 0, sem nenhum if. É assim que um vetor de 8 casas guarda sempre os 8 últimos.\n"
              "\n"
              "A roda precisa contar a partir de 0. Se os números vão de 1 a 26, tire 1 antes e some 1 depois.\n"
              "\n"
              "Cuidado ao andar para trás: em C, -1 % 8 é -1. Some 8 antes: (i - 1 + 8) % 8.",
              "Counting with the remainder by n is walking on a wheel with n places:\n"
              "\n"
              "    i          6   7   8   9   10\n"
              "    i % 8      6   7   0   1   2\n"
              "\n"
              "After cell 7 comes 0, with no if. That is how an array of 8 cells always keeps the last 8.\n"
              "\n"
              "The wheel must count from 0. If the numbers go from 1 to 26, take 1 before and add 1 after.\n"
              "\n"
              "Careful when walking backwards: in C, -1 % 8 is -1. Add 8 first: (i - 1 + 8) % 8."}},
    {.id = "espalhar", .words = "%64 conta[ count[", .topics = "tabela", .activities = "mission:tabela mission:gavetas mission:zerado problem:cp_anagram problem:cp_no_repeat exercise:mem_cache",
     .question = {"Por que usar o valor como índice?", "Why use the value as an index?"},
     .body = {"Procurar um valor numa lista obriga a olhar todos. Se o próprio valor diz a casa, basta ir até ela.\n"
              "\n"
              "    conta[7]++       a gaveta 7 conta os 7\n"
              "\n"
              "Quando os valores são grandes demais, o resto da divisão os traz para o número de gavetas:\n"
              "\n"
              "    201 % 64 = 9        73 % 64 = 9\n"
              "\n"
              "Os dois caem na 9. É uma colisão, e por isso a tabela guarda também o valor: quem procura confere se achou o certo e, se não, olha a seguinte.",
              "Looking for a value in a list makes you look at them all. If the value itself tells the cell, you just go there.\n"
              "\n"
              "    count[7]++       drawer 7 counts the 7s\n"
              "\n"
              "When the values are too large, the remainder brings them to the number of drawers:\n"
              "\n"
              "    201 % 64 = 9        73 % 64 = 9\n"
              "\n"
              "Both fall in 9. That is a collision, and it is why the table also keeps the value: the search checks whether it found the right one and, if not, looks at the next."}},
    {.id = "metade", .words = "meio mid", .topics = "", .activities = "problem:cp_bsearch problem:cp_turned mission:intercala mission:pivo exercise:mem_bitmap exercise:mem_buddy_split",
     .question = {"Por que dividir ao meio é tão rápido?", "Why is halving so fast?"},
     .body = {"Cada pergunta joga fora metade do que resta:\n"
              "\n"
              "    1000   500   250   125   63   32   16   8   4   2   1\n"
              "\n"
              "São 10 perguntas para 1000 valores. Para 1 milhão, são 20: dobrar o tamanho custa só uma pergunta a mais. Olhar um por um custaria 1 milhão.\n"
              "\n"
              "O número de vezes que dá para dividir por 2 até chegar a 1 se chama logaritmo na base 2, e aparece como log n.\n"
              "\n"
              "O meio é esq + (dir - esq) / 2: o começo mais metade do tamanho. A conta (esq + dir) / 2 dá o mesmo, mas a soma pode passar do que cabe num int.",
              "Each question throws away half of what is left:\n"
              "\n"
              "    1000   500   250   125   63   32   16   8   4   2   1\n"
              "\n"
              "That is 10 questions for 1000 values. For 1 million, 20: doubling the size costs only one more question. Looking one by one would cost 1 million.\n"
              "\n"
              "The number of times you can halve until you reach 1 is called the base 2 logarithm, and it shows up as log n.\n"
              "\n"
              "The middle is left + (right - left) / 2: the start plus half the size. The sum (left + right) / 2 gives the same, but adding may pass what fits in an int."}},
    {.id = "quadratico", .words = "", .topics = "", .activities = "mission:ordenar mission:bolha mission:selecao mission:encaixe mission:salto problem:cp_two_sum problem:cp_lis problem:cp_inversions",
     .question = {"O que quer dizer O(n) e O(n²)?", "What do O(n) and O(n²) mean?"},
     .body = {"É como o trabalho cresce quando a entrada cresce. Os detalhes ficam de fora.\n"
              "\n"
              "    n        O(n)     O(n²)\n"
              "    10       10       100\n"
              "    100      100      10 000\n"
              "    1000     1000     1 000 000\n"
              "\n"
              "Um laço que passa por todos é O(n). Um laço dentro do outro, os dois até n, é O(n²): para cada um, olha todos.\n"
              "\n"
              "Comparar cada par uma vez dá n * (n - 1) / 2: cada um dos n encontra n - 1 outros, e a divisão por 2 tira os pares repetidos.\n"
              "\n"
              "Com n pequeno, tanto faz. Escreva primeiro o que funciona e só troque se o tempo faltar.",
              "It is how the work grows when the input grows. The details are left out.\n"
              "\n"
              "    n        O(n)     O(n²)\n"
              "    10       10       100\n"
              "    100      100      10 000\n"
              "    1000     1000     1 000 000\n"
              "\n"
              "A loop that goes through all is O(n). A loop inside another, both up to n, is O(n²): for each one, it looks at all.\n"
              "\n"
              "Comparing each pair once gives n * (n - 1) / 2: each of the n meets n - 1 others, and dividing by 2 removes the repeated pairs.\n"
              "\n"
              "With a small n, it makes no difference. Write first what works and only change it if time runs short."}},
    {.id = "somagauss", .words = "n*(n+1)/2", .topics = "", .activities = "problem:cp_missing",
     .question = {"Por que 1 + 2 + ... + n é n * (n + 1) / 2?", "Why is 1 + 2 + ... + n equal to n * (n + 1) / 2?"},
     .body = {"Escreva a soma duas vezes, uma ao contrário:\n"
              "\n"
              "    1 + 2 + 3 + 4\n"
              "    4 + 3 + 2 + 1\n"
              "    5   5   5   5\n"
              "\n"
              "Cada coluna dá n + 1, e há n colunas. As duas somas juntas são n * (n + 1), então uma só é a metade: 4 * 5 / 2 = 10.\n"
              "\n"
              "A divisão nunca sobra: de dois números seguidos, um é par.",
              "Write the sum twice, once backwards:\n"
              "\n"
              "    1 + 2 + 3 + 4\n"
              "    4 + 3 + 2 + 1\n"
              "    5   5   5   5\n"
              "\n"
              "Each column gives n + 1, and there are n columns. The two sums together are n * (n + 1), so one of them is half: 4 * 5 / 2 = 10.\n"
              "\n"
              "The division never leaves a remainder: of two numbers in a row, one is even."}},
    {.id = "guardar", .words = "dp[", .topics = "", .activities = "problem:cp_coins problem:cp_knapsack problem:cp_lcs problem:cp_edit_dist problem:cp_unique_paths problem:cp_robber problem:cp_halves problem:cp_chain mission:degraus",
     .question = {"Por que guardar as respostas menores?", "Why keep the smaller answers?"},
     .body = {"Porque a mesma pergunta volta muitas vezes. Para subir 30 degraus de 1 em 1 ou de 2 em 2, a conta sem guardar nada passa de 1 milhão de chamadas. Guardando, são 30.\n"
              "\n"
              "São três perguntas, sempre na mesma ordem:\n"
              "\n"
              "    1. O que a casa i quer dizer, em uma frase?\n"
              "    2. Qual foi a última escolha para chegar nela?\n"
              "    3. Quais casas não dependem de nenhuma outra?\n"
              "\n"
              "Preencha na ordem em que as menores ficam prontas antes. Isso se chama programação dinâmica.",
              "Because the same question comes back many times. To climb 30 stairs by 1 or by 2, the sum with nothing kept passes 1 million calls. Keeping them, it is 30.\n"
              "\n"
              "There are three questions, always in the same order:\n"
              "\n"
              "    1. What does cell i mean, in one sentence?\n"
              "    2. What was the last choice to get to it?\n"
              "    3. Which cells depend on no other?\n"
              "\n"
              "Fill in the order in which the smaller ones are ready first. This is called dynamic programming."}},
};
const int whys_code_count = (int)(sizeof whys_code / sizeof whys_code[0]);
