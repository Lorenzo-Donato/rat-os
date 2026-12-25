# Primeiros passos e validação

## Para quem está começando

No RatStudio, abra Ctrl+E antes de rodar. Preveja o resultado, pressione F5 e compare com a saída. F7 mostra a memória e PgUp/PgDn percorrem a execução. Em caso de redeclaração, ▸ indica a primeira declaração e ✗ a repetição. Para mudar um valor existente, use `x = 2;` sem repetir o tipo.

Em F12, a lista da RatStudio separa compilação, técnica, primeiro caso e saída completa. Em Ronda, Cresce e Árvore, há também uma entrada sem itens. A RatVM para no primeiro erro, então uma caixa aberta pode indicar um caso ainda não executado. A sugestão de vetor local verifica a declaração e não condiciona a aprovação. Depois de editar, use F5 para renovar as evidências.

Em Rat Memories, abra F12 e vá a **O que aconteceu**. Se a saída estiver correta mas o custo exceder o orçamento, compare a média de passos ou o pior número de pedidos ao heap com o limite. Nas previsões, procure a grandeza pedida. Nas inspeções, avance com PgDn até concluir.

No Setor 7, verifique a carga no TODO antes de coletar. Um `return` depois de `gather` encerra aquele turno. Se já tiver um projeto antigo, ele continua intacto e você pode mover sua decisão de retorno para antes da coleta.

Na Arena, observe uma ação por vez com F7. Em F1, D percorre conceito, estratégia, estrutura de dados, pseudocódigo e parte do código. PgUp, PgDn e a roda percorrem dicas longas. No avançado ficam conceito e estrutura de dados. No purista fica só ela. F12 mostra, em qualquer módulo, as tarefas, o porquê das contas e o que a última execução mostrou. Shift+R repete a partida com seu código. R substitui o projeto inteiro da missão, inclusive arquivos auxiliares. Para recuperar a versão anterior, saia para o terminal e use `log` e `restore N` no mesmo campo. O histórico é limitado a 20 versões e depende da gravação do perfil para sobreviver à saída. No ensaio, R reinicia só a simulação.

| Oficina | O que observar | Experimento |
| --- | --- | --- |
| Retome a torre | A queda libera a casa. Terminar a obra ainda deixa dano. | Reforce antes do reparo e veja a recusa em F3. Repare até 100% e tente novamente. |
| Vigia com mochila | O sinal de `trap_at` distingue uma ameaça de uma armadilha própria. | Tente colocar cola numa casa ocupada. Desarme, passe pela mochila e proteja a casa seguinte. |
| Um fôlego a mais | Entregar no ninho recupera 10 de fôlego e não exige carga cheia. | Use F7 e compare entregar 1 + 3 com esperar a carga encher. Um turno de descanso devolve 4, mas não entrega nada. |
| Última remessa | Os 3 bytes na carga ainda não estão no estoque. | Recrute cedo para observar a recusa. Depois compare esperar `round_left() == 1` com testar `stored() >= 6`. |

## Do terminal ao primeiro depósito

No menu, escolha Tutorial. Ele usa uma sessão separada. Ao voltar, escolha Novo jogo. Na mesa, `ajuda` lista os comandos, `ls` mostra o conteúdo da pasta e `cd arena` entra no projeto. `cd ..` sobe um nível e, na raiz, deixa você ali. Use `cd` para voltar ao início. Confira o caminho no prompt antes de procurar um arquivo.

- Para a primeira missão, digite `estudio`. Abra Ctrl+E, preveja quantos ratos há em duas duplas e rode com F5. Se a linha marcada parecer certa, confira o ponto e vírgula na anterior. Altere a expressão, rode de novo e procure o valor na memória com F7.
- O terminal entende comandos. Escreva C no editor. Dentro de `arena`, use `edit bot.c` para abrir o código e `build` para compilá-lo. `./bot.c` tenta executar um arquivo-fonte. Na Arena, F2 edita, F5 compila e F7 avança um turno. Se mudou o texto, confira se há erro de compilação. Para recuperar o projeto após remover bot.c, use o número exibido com restore. Evite apagar arquivos para reiniciar um exercício.
- Em O primeiro passo, use E e uma seta para ensaiar. Volte ao programa e compare a direção com a da marca. Em A curva, preveja a casa que o rato vai consultar e a ação que ele vai pedir. Em Bochecha cheia, observe separadamente a carga do rato e o estoque do ninho. Anote quando cada um muda.

### Ler o mapa e lembrar o caminho

O jogo chama `on_turn_started(void)` para cada rato que vai agir. A primeira ação pedida vale para o turno, mesmo que seja recusada. `look(x,y)` consulta uma casa. `move(d)` pede um passo. Sair da função sem agir, pedir `stay()` e bater numa parede produzem diagnósticos diferentes. `neighbor(what)` é uma função escrita no projeto de exemplo. Ela usa `look` e devolve uma direção ou −1 se não encontrar o que procurava. Antes de usá-la em outro campo, procure sua definição.

| Direção | d | dx | dy |
| --- | --- | --- | --- |
| NORTH | 0 | 0 | −1 |
| EAST | 1 | 1 | 0 |
| SOUTH | 2 | 0 | 1 |
| WEST | 3 | −1 | 0 |

A origem (0,0) fica no alto à esquerda. A coluna cresce para a direita e a linha para baixo. Os vetores DX e DY do campo busca guardam os dois deslocamentos de cada direção. A casa de índice `y * largura + x` está depois de y linhas inteiras e mais x colunas. Com largura 10, a casa 23 tem coluna `23 % 10` igual a 3 e linha `23 / 10` igual a 2. Confira os limites antes de usar um índice.

Uma variável local deixa de existir ao sair do bloco. Para lembrar um inteiro entre turnos, o rato escreve com `remember(i, valor)` e lê com `recall(i)`. Começa com as posições 0 a 7. Para comunicar algo aos demais, escreva com `share(i, valor)` e leia com `shared(i)`. O mural básico tem posições de 0 a 255. Cada projeto escolhe o sentido de cada posição. Em alarme, 0 guarda o turno acrescido de um, 1 guarda x e 2 guarda y. Assim, um zero na posição 0 ainda indica ausência de aviso. Uma escrita pode substituir a anterior.

Em busca, o início aponta para a próxima casa a examinar e o fim para a próxima vaga. `fila[inicio++]` usa o índice antigo e depois o incrementa. Em linhas separadas, leia primeiro e avance depois. Marque a casa quando ela entrar na fila. O campo reserva zero para uma casa nova e trata a origem à parte. Guarda a direção inicial acrescida de um, pois NORTH já vale zero. Cada vizinho herda o primeiro passo do caminho. Para reconstruir o trajeto inteiro, seria preciso guardar também de onde se chegou a cada casa e voltar do destino à origem.

A busca em largura minimiza a quantidade de passos quando todos custam o mesmo. Em pesos, compare o custo acumulado dos caminhos até a mesma casa. Em estrela, acrescente uma estimativa do trecho restante para decidir o que explorar primeiro. Só o custo já percorrido entra na conta paga. Compare a quantidade de casas examinadas em mapas diferentes antes de tirar conclusões sobre eficiência.

### Matriz da trilha

M indica missão da RatStudio e C indica campo da Arena. Os números sugerem etapas para retomar. A última coluna propõe uma maneira de conferir a compreensão. A ordem acompanha `src/guide/trail.c` e não cria bloqueios no jogo.

| Etapa | Tipo | ID | Retomar | Conhecimento e pergunta de verificação |
| ---: | --- | --- | --- | --- |
| 1 | M | acordar | início | Variável, expressão e impressão. Que valor chega a %d? |
| 2 | M | racao | 1 | Leitura e divisão inteira. O que acontece com o resto? |
| 3 | C | passo | 1 | Chamada e direção. O que muda com um turno? |
| 4 | M | porta | 2 | Alternativas. Qual ramo inclui a igualdade? |
| 5 | C | curva | 3, 4 | Consulta e ação. Que casa é observada na esquina? |
| 6 | C | entrega | 5 | Condições aninhadas. Quando a carga entra no estoque? |
| 7 | M | saida | 4 | A `main` e o código de saída. Por que 0 quer dizer que deu certo? |
| 8 | M | tipos | 1, 2 | Tipos primitivos (`char`, `int`, `double`), cast e `sizeof`. Por que `7/2` difere de `(double)7/2`? |
| 9 | M | ronda | 2, 4 | Laço contado. Quantas leituras serão feitas? |
| 10 | M | alarme | 9 | Repetição condicional. Qual leitura encerra o laço? |
| 11 | M | maior | 9 | Acumulador. E se todos os números forem negativos? |
| 12 | M | escada | 9 | Laço dentro de laço. Quantos asteriscos a linha i tem? |
| 13 | M | piramide | 12 | Tabela de espaços e caracteres. Quanto cada um muda de uma linha para a outra? |
| 14 | M | terminal | 12 | Deslocar e juntar bits. Por que deslocar o que já foi lido antes de juntar o novo? |
| 15 | C | dentes | 5, 9 | Percurso e saída antecipada. Como evitar duas ações? |
| 16 | M | area | 2, 7 | Primeira função: parâmetros e `return`. Qual é a diferença entre mostrar e devolver? |
| 17 | M | limita | 4 | Parâmetro, escopo e retorno. Quem recebe o resultado? |
| 18 | M | valor | 17 | Parâmetro como cópia. O que muda na variável de quem chamou? |
| 19 | M | salas | 9, 17 | Declaração em cabeçalho. Quem implementa a função? |
| 20 | M | mdc | 10, 17 | Resto e repetição (ou recursão). Quando é seguro dividir? |
| 21 | M | losango | 13, 16 | Função `void` usada duas vezes. Por que a linha do meio não se repete? |
| 22 | M | senha | 16 | Variável `static`. O que sobrevive ao `return`? |
| 23 | M | quadrado | 17 | Macro com parâmetro. O que acontece com `2 + 1` sem os parênteses? |
| 24 | M | portas | 14 | Máscara e teste com `&`. Por que comparar com a máscara, e não só com 0? |
| 25 | C | caminho | 5, 17 | Função de direção. Como reutilizá-la na volta? |
| 26 | M | soma_v | 9 | Primeiro vetor 1D: guardar `n` valores para reler após o limite. Qual é o último índice válido? |
| 27 | M | inverter | 26 | Vetor de trás para frente. Qual é a última posição escrita? |
| 28 | M | buscar | 26 | Busca linear, sentinela `-1` e frequência. Por que `0` não pode indicar ausência? |
| 29 | M | esteira | 16, 27 | Função que muda o vetor de quem chamou. Em que ordem copiar sem perder nada? |
| 30 | M | ordenar | 11, 27 | Laços aninhados. Qual trecho já está ordenado? |
| 31 | M | grade | 26, 30 | Matriz 2D `m[y][x]`, soma de linhas e borda. Como evitar somar os 4 cantos duas vezes? |
| 32 | M | transposta | 31 | Ordem dos laços numa matriz. O que muda se x vier por fora? |
| 33 | M | tela | 13, 31 | Matriz de `char` como tela. O que acontece com quem é gravado por último? |
| 34 | M | tamanho | 27, 33 | Texto em vetor de `char`. O `'\0'` entra na conta? |
| 35 | M | habilidades | 24, 26 | Ligar, desligar e alternar flags. O que `^=` faz duas vezes? |
| 36 | M | frequencia | 24 | Campos de um número. Por que deslocar antes de mascarar? |
| 37 | C | rota | 3, 27 | Vetor de passos. O que acontece ao acabar o plano? |
| 38 | M | endereco | 17 | Primeiro ponteiro (`&x` e `*p`): alterar no local. Por que editar uma cópia não afeta quem chamou? |
| 39 | M | troca | 38 | Trocar dois endereços `*a` e `*b`. Quem vê o valor trocado? |
| 40 | M | formas | 18, 39 | Por valor e por endereço na mesma missão. O que é copiado em cada chamada? |
| 41 | M | extremos | 11, 39 | Saídas por ponteiro. Onde ficam os dois resultados? |
| 42 | M | ponteiro_v | 26, 38 | Aritmética de ponteiros `[inicio, fim)`. Quantos bytes `inicio++` avança num `int *`? |
| 43 | M | grita | 34, 42 | `char *` percorre o texto e muda as letras. Quem manda o laço parar? |
| 44 | M | depois | 28, 43 | `char *` devolvido no meio do texto. O que significa receber `NULL`? |
| 45 | M | seta | 40, 42 | `int **`: mudar o ponteiro de quem chamou. O que é `*onde`, e o que é `**onde`? |
| 46 | M | nomes | 44, 45 | `char **`: uma lista de textos. O que é `p[1]`, e o que é `p[1][2]`? |
| 47 | M | cada | 17, 42 | Função como argumento. Quem decide o que acontece com cada item? |
| 48 | C | radar | 25, 41 | Busca no mapa. Quem recebe x e y? |
| 49 | C | bilhete | 37, 46 | `char **` como roteiro na Arena. Quando a letra acaba e quando o bilhete acaba? |
| 50 | M | duplica | 27, 39 | Alocação no heap (`malloc`) e vida útil. A cópia sobrevive ao retorno? |
| 51 | M | zerado | 26, 50 | `calloc` entrega o bloco já zerado + `free`. Qual é o trade-off frente a `malloc`? |
| 52 | M | filtro | 27, 50 | Capacidade em bytes (`n * sizeof(int)`) e liberação. Quem chama `free`? |
| 53 | M | mapa_din | 31, 50 | Grade 2D achatada no heap (`g[y * w + x]`) e 4 vizinhos `DX/DY`. Como proteger as bordas? |
| 54 | M | linhas | 32, 52 | `int **`: um bloco de ponteiros e um por linha. Em que ordem liberar? |
| 55 | M | pascal | 54 | Linhas de tamanhos diferentes no heap. Quantos inteiros são pedidos ao todo? |
| 56 | M | batismo | 46, 50 | `char **nome` recebe um texto novo do heap. Quem libera o antigo, e quantos bytes pedir? |
| 57 | M | cresce | 45, 52 | `int **` e `realloc`. Por que quem chamou precisa receber o endereço novo? |
| 58 | M | generica | 39, 50 | `void *` e `memcpy`. Quem sabe o tamanho do que está ali? |
| 59 | C | migalhas | 6, 48 | Integração, só com o que veio antes. Como reagir quando um depósito acaba? |
| 60 | C | desvio | 15, 37 | Orientação local. Qual parede acompanhar na curva? |
| 61 | M | apelido | 8, 27 | Texto em vetor de char. Onde termina a sequência? |
| 62 | M | recado | 61 | Texto percorrido até o 0. Onde começa uma palavra? |
| 63 | M | cracha | 62 | Texto montado num vetor. Quem põe o 0 do fim? |
| 64 | M | chamada | 30, 46 | Ordenar um `char **`. O que troca de lugar: as letras ou os endereços? |
| 65 | M | comando | 7, 46 | `argc` e `argv`. O que está em `argv[0]`, e onde a lista termina? |
| 66 | M | ficha | 17, 61 | Struct. Quais campos pertencem ao mesmo registro? |
| 67 | M | turma | 41, 66 | Vetor de structs. O endereço é da ficha ou de uma cópia? |
| 68 | M | carga | 66 | União com etiqueta. O que diz qual campo vale? |
| 69 | M | termometro | 36, 68 | Strict aliasing. Por que copiar os bytes em vez de converter o ponteiro? |
| 70 | M | carta | 50, 66 | Vetor no fim da struct. Quantos bytes pedir ao `malloc`? |
| 71 | M | colonia | 36, 67 | Estados de 2 bits. Em que byte está o rato 17? |
| 72 | M | pilha | 27 | Último a entrar, primeiro a sair. Onde está o topo? |
| 73 | M | rede | 72 | Grafo e DFS. Como evitar voltar em círculo? |
| 74 | M | ilhas | 73 | Componentes de um grafo. Quem visita o que a sala 0 não alcança? |
| 75 | C | fio | 37, 72 | Pilha de passos. Qual direção desfaz a última? |
| 76 | M | fila | 20, 27 | Ordem de chegada. Quem volta ao fim da fila? |
| 77 | M | labirinto | 31, 53, 76 | BFS completa na grade em C puro (`dist[y][x]` + fila FIFO). Por que a 1ª visita garante menor caminho? |
| 78 | C | busca | 25, 73, 77 | BFS na grade da Arena. Como preservar o primeiro passo? |
| 79 | M | visitadas | 35, 77 | Bitset. O que dizem `v / 32` e `v % 32`? |
| 80 | M | boot | 73, 76 | Ordenação topológica. O que muda para quem esperava? |
| 81 | M | tabela | 20, 27 | Hash. Como distinguir colisão de repetição? |
| 82 | M | lista | 50, 66 | Encadeamento. Como chegar ao próximo nó? |
| 83 | M | arvore | 17, 82 | Recursão. Qual é o caso de parada? |
| 84 | M | triagem | 27, 83 | Heap de prioridade. Qual elemento fica na raiz? |
| 85 | M | pesos | 73, 78 | Caminho mínimo. Menos arestas implica custo menor? |
| 86 | M | estrela | 85 | A*. Qual parcela do custo é uma estimativa? |
| 87 | M | cabos | 74, 83 | Árvore geradora mínima com grupos. Por que o cabo que fecha uma volta fica de fora? |
| 88 | C | achados | 11, 17 | Função de avaliação. O que muda ao trocar as notas? |
| 89 | M | despacho | 27, 47 | Tabela de funções. O que conferir antes de usar o índice? |
| 90 | C | ordens | 76 | Fila compartilhada. Qual rato avança o índice? |
| 91 | M | humor | 4, 66 | `enum` e `typedef`. O que muda ao criar um valor novo? |
| 92 | M | maquina | 89, 91 | Estado como função. Quem escolhe o próximo? |
| 93 | C | estados | 6, 60 | Estados. Como distinguir ida e volta na mesma casa? |
| 94 | C | reflexos | 92, 93 | Tabela de estados na Arena. Por que guardar o índice, e não o ponteiro? |
| 95 | M | eventos | 58, 89 | Assinantes com `void *`. Quem é dono do contexto? |
| 96 | C | alarme | 48, 90 | Eventos. Como distinguir um aviso antigo de um novo? |
| 97 | M | cerebro | 47, 95 | Função que devolve função. Em que momento a escolhida é chamada? |
| 98 | C | planos | 15, 93 | Estratégia. O que dispara a mudança de plano? |
| 99 | M | oficio | 66, 97 | Polimorfismo com struct de funções. O que muda em quem chama ao criar um ofício? |
| 100 | C | papeis | 98, 99 | Um papel por rato. Como criar outro sem mudar quem chama? |
| 101 | M | diario | 62 | Função com `...`. Como ela sabe quando parar? |
| 102 | C | forte | 98 | Obra e reparo. Quando é permitido reforçar? |
| 103 | C | vigia | 88, 98 | Armadilhas e itens. O que indica o sinal de trap_at? |
| 104 | C | folego | 6 | Energia. Quando entregar antes de encher? |
| 105 | C | remessa | 104 | Estoque e recrutamento. Quanto está disponível agora? |
| 106 | C | rodadas | 60, 96 | Memória e eventos. O que fazer sem a busca? |
| 107 | M | bolha | 30 | Trocas. Quando uma passagem basta? |
| 108 | M | selecao | 107 | Seleção. Quantas trocas bastam? |
| 109 | M | encaixe | 30 | Inserção. Que prefixo permanece ordenado? |
| 110 | M | salto | 109 | Shell. O que muda ao reduzir o intervalo? |
| 111 | M | intercala | 52, 109 | Merge. Quanta memória auxiliar fica viva? |
| 112 | M | pivo | 30, 83 | Partição. Como tratar valores iguais ao pivô? |
| 113 | M | gavetas | 27, 81 | Contagem. De quanto espaço o intervalo precisa? |
| 114 | M | baldes | 109, 113 | Baldes por faixa. Por que ordenar só dentro de cada um? |
| 115 | M | comparador | 30, 47 | Ordenar com um callback. O que o sinal da resposta quer dizer? |
| 116 | M | degraus | 27, 83 | Memoização e custo. Quantas chamadas repetidas são evitadas? |
| 117 | M | colunas | 54, 67 | AoS e SoA. Quais bytes uma soma de energia precisa ler? |
| 118 | M | sistemas | 117 | Um laço por sistema. Quais colunas cada um toca? |
| 119 | M | lotes | 47, 118 | Um callback por lote. Quantas chamadas são feitas? |
| 120 | M | turno | 16, 38 | `thrd_create` e `thrd_join`. A partir de que linha o resultado é seu? |
| 121 | M | metades | 26, 66, 120 | Dividir sem compartilhar. Por que aqui não é preciso um mutex? |
| 122 | M | cofre | 121 | Corrida de dados e mutex. Quais são os três passos de `cofre += valor`? |
| 123 | M | celula | 36 | Dois campos de bits num `uint16_t`. O que um `char` acima de 127 faz com a cor? |
| 124 | M | escreve | 42, 53, 123 | A tela como memória. Onde a próxima letra cai depois do `'\n'`? |
| 125 | M | numero | 27, 63 | Número em texto sem `printf`. Por que o 0 pede um `do`/`while`? |
| 126 | M | rola | 51, 124 | Cópia dentro do próprio vetor. Por que ir de cima para baixo? |
| 127 | M | panico | 124, 125 | Compor as peças prontas. O que quem lê precisa saber para achar o defeito? |
| 128 | M | entrada | 123 | Um endereço de 32 bits em duas metades. Quem chama esta rotina? |
| 129 | M | relogio | 125 | Batidas em horas. Por que cada parte tem sempre dois algarismos? |
| 130 | M | tecla | 123, 128 | Tabela e estado entre chamadas. O que o teclado avisa ao soltar uma tecla? |
| 131 | M | paginas | 123, 128 | Arredondar para cima e para baixo. Por que tamanho / PAGINA conta demais? |
| 132 | M | quadro | 36, 131 | Um bit por página. Quem garante que uma página tem um dono só? |
| 133 | M | kmalloc | 51, 132 | Cabeçalhos dentro da própria memória. Por que cortar a sobra? |
| 134 | M | kfree | 133 | Devolver e juntar. O que acontece num programa que nunca termina? |
| 135 | M | prepara | 42, 128 | Uma tarefa é uma pilha. Em que ordem a CPU tira os números? |
| 136 | M | proxima | 120, 135 | Revezar sem deixar ninguém com fome. Por que começar em atual + 1? |
| 137 | M | edita | 42, 130 | Uma linha que se corrige. Onde fica o 0 depois de apagar? |
| 138 | M | separa | 42, 65, 137 | Cortar a linha sem copiar nada. Quem marca o fim de cada palavra? |
| 139 | M | executa | 89, 138 | Um nome digitado chama uma função. Por que == não compara textos? |
| 140 | M | mapeia | 123, 132 | Diretório, tabela e página. De onde vem a primeira tabela? |
| 141 | M | traduz | 140 | O caminho que o processador faz sozinho. Quais bits do item são endereço? |
| 142 | M | falta | 133, 140 | Dar a página só quando alguém a toca. Quando a falta é mesmo um erro? |
| 143 | M | pedido | 123, 128 | 28 bits em quatro bytes. Como falar com um disco sem sistema? |
| 144 | M | carrega | 42, 143 | Pôr um programa ELF na memória. Por que há dois tamanhos? |

Pontos a observar no playtest incluem a passagem de vetor para matriz de vizinhança, o reingresso no fim da fila, a recursão na árvore e a comparação de complexidade. Para uma matriz, leia primeiro a linha, depois a coluna. As filas de fila e busca avançam em um vetor com espaço suficiente. Numa fila circular, o índice seguinte volta a zero ao atingir a capacidade e é preciso distinguir cheio de vazio. O heap de prioridade mantém um extremo na raiz. O heap de alocação guarda os blocos pedidos ao programa. Para estudar custo, repita o mesmo algoritmo com entradas ordenadas, invertidas e repetidas. Dobrar a entrada de um laço linear tende a dobrar seu trabalho. Dois laços completos aninhados tendem a quadruplicá-lo. O contador da VM mede uma execução específica.

## Treino da API

Digite `treino-api` no terminal. São 111 exercícios em 14 grupos, na ordem em que convém praticar: do primeiro `my_x()` aos módulos de uma run. Juntos, usam todas as funções da API e todos os eventos `on_`. `tests/test_drills.c` percorre a tabela da API e falha se uma função nova ficar sem exercício.

Cada exercício é um programa de verdade da Arena que decide um turno. O F5 roda esse programa e um de referência nas mesmas 10 situações e compara o que cada rato e a colônia pediram. Qualquer caminho até o resultado vale, desde que use as funções do exercício. Se uma situação falha, o mapa abre nela.

| Tecla | O que faz |
| --- | --- |
| F5 | Confere nas 10 situações |
| PgUp/PgDn | Troca a situação do mapa. Com Shift, rola o texto |
| F7 | Alterna entre antes e depois do turno do seu programa |
| F6 | Mostra a dica e, na segunda vez, uma resposta possível |
| F8 | Abre o próximo exercício por fazer |
| Ctrl+R | Volta ao programa inicial. Ctrl+Z desfaz |

Um bom ciclo é ler os valores no painel, prever o que o rato deve pedir, escrever e conferir. Os programas e o progresso ficam no save, sem travar nem adiantar a trilha.

## First steps

In RatStudio, open Ctrl+E, predict the output and press F5. Use F7 and PgUp/PgDn to inspect memory. On redeclaration, ▸ marks the first declaration and ✗ marks the duplicate. Use `x = 2;` to update an existing variable.

In Arena, press F7 for one turn. In F1, D cycles through the available hints. F12 shows tasks, hints, the reasons and what the last run did, in every module. Use PgUp, PgDn or the wheel to scroll. Shift+R retries with your code. R replaces the entire mission project, including extra files. Use `log` and `restore N` in the same field's terminal to recover the previous version. History holds up to 20 versions and needs a saved profile to survive exit. During rehearsal, R only restarts the simulation.

| Drill | Observe | Try |
| --- | --- | --- |
| Retake the tower | A destroyed tower frees its tile. A finished tower may still be damaged. | Reinforce early, check F3, repair to 100% and retry. |
| Guard with a bag | The sign of `trap_at` distinguishes threats from friendly traps. | Try placing glue on an occupied tile. Disarm, cross the bag and guard the next tile. |
| Last shipment | Carried bytes are unavailable until delivery. | Recruit early to see the refusal. Compare `round_left() == 1` with `stored() >= 6`. |

## Playtest acompanhado

Peça consentimento antes de observar. Explique que a pessoa pode parar e que o objetivo é avaliar o jogo. Use um perfil descartável. Não registre nome, voz, vídeo ou código pessoal. Separe quem nunca programou, quem conhece o básico de C e quem domina estruturas de dados. Registre a configuração de teclado, escala, contraste e CRT.

1. Convide a pessoa a concluir a primeira missão sem orientar as teclas. Cronometre até a primeira execução e até a primeira vitória. Anote a primeira dúvida com as palavras dela.
2. Em A curva, peça que explique por que o rato para. Observe se encontra a dica e consegue prever o turno seguinte. Anote separadamente cada intervenção do observador.
3. Peça para repetir mantendo o código, restaurar o original e recuperar a edição. Registre confusões entre R e Shift+R.
4. Em Bochecha cheia, peça que explique a diferença entre colher e entregar. Depois proponha um exemplo novo, com o ninho do outro lado. Observe se transfere a ideia sem copiar a solução.
5. Para quem avançar, peça para prever a diferença entre `*v + 1` e `v[1]` e explicar por que uma torre pronta ainda pode recusar reforço.

| Sessão anônima | Experiência | Configuração | Tarefa | Tempo | Erros | Ajudas abertas | Intervenções | Explicou sem ajuda? | Observação |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |

### Roteiro por experiência

Ofereça a mesma introdução aos três grupos. Leia em voz alta “Queremos descobrir onde o jogo precisa explicar melhor. Você pode parar a qualquer momento. Posso anotar tempos, dúvidas e respostas sem identificar você?”. Se a pessoa recusar o registro, deixe-a experimentar livremente sem anotações. Com autorização, use uma cópia local da ficha abaixo. Combine quando apagá-la. Não use o gravador de entradas do jogo.

| Grupo | Tarefas após a abertura comum | Sinal observável de transferência |
| --- | --- | --- |
| A, nunca programou | Terminal, acordar, passo, curva e entrega. Ofereça pausa antes da Arena. | Prevê o que o rato consulta e o que faz. Consegue explicar uma volta em sentido oposto. |
| B, C básico | Repita a abertura. Peça para diagnosticar uma recusa, comparar duas condições em entrega e localizar uma escrita no monitor. | Troca a condição, prevê o efeito em carga e estoque e o confere em F7. |
| C, experiência com estruturas de dados | Após a abertura, ofereça um perfil de treino com busca e estrela acessíveis. Peça que siga a fila, descreva a marca de visita e compare caminhos com custos diferentes. | Desenha outro mapa em que o caminho mais curto em passos custa mais. Justifica o resultado sem copiar o código. |

Inicie o relógio ao mostrar o menu. Registre tempos acumulados sem pausas. Marque separadamente tutorial, jogo e trecho preparado. Antes de ajudar, pergunte “O que você esperava que acontecesse?”. Se a pessoa quiser ajuda, anote a intervenção e o próximo passo tomado. Não ensine a solução antes de observar a tentativa. Ao terminar, peça que explique a decisão com as próprias palavras. Classifique cada tarefa como independente, com ajuda, interrompida ou não tentada. Quando o observador deu a resposta, deixe a transferência sem avaliação.

### Ficha local para copiar

| Sessão aleatória | Grupo | Versão | Idioma, teclado, escala, CRT e contraste | Consentimento | Apagar em |
| --- | --- | --- | --- | --- | --- |
| | | | | | |

| Marco | Min e s | Fase | Resultado | Erro ou dúvida recorrente | F9, F4 ou nível de dica | Intervenção |
| --- | --- | --- | --- | --- | --- | --- |
| Explicou para que serve o terminal e navegou | | | | | | |
| Executou o primeiro programa | | | | | | |
| Concluiu a primeira missão | | | | | | |
| Moveu o rato por código | | | | | | |
| Coletou o primeiro byte | | | | | | |
| Entregou ao ninho | | | | | | |
| Explicou a solução | | | | | | |
| Aplicou a ideia em outro caso | | | | | | |

Ao final, pergunte “Em que momento ficou confuso?”, “Qual ajuda fez diferença?” e “O que você tentaria agora?”. Registre dificuldade, diversão e frustração separadamente de 1 (nenhuma) a 5 (muita). Pergunte se continuaria jogando e por quê. Em caso de abandono, anote onde parou e apenas o motivo que quiser relatar. Separe falhas técnicas de dificuldades de compreensão. Compare tempos por tarefa e por grupo, informando quantas pessoas tentaram e quantas concluíram. Não transforme um marco ausente em tempo zero.

## Subconjunto C17 da RatVM

| Área | Disponível | Limites |
| --- | --- | --- |
| Tipos | `int`, `signed`, `signed int`, `unsigned`, `unsigned int`, `char`, `enum`, `struct`, `union`, `typedef`, `_Static_assert`, `_Alignof` | `short` usa 2 bytes, `long` e `float` usam 4 e `double` usa 8. Inicialize um campo por union. |
| Números | Decimal, hexadecimal, octal, sufixos U e u, formatos %u, %o, %i, %X, `<<=` e `>>=` | `short` tem 16 bits e `long`, 32. Use U em decimais acima de 2147483647. |
| Memória | Vetores e matrizes, ponteiros, `malloc`, `calloc`, `free` | Dois níveis de ponteiro. Ponteiros para função locais ou globais e parâmetros de callback. Struct e union podem ser copiadas como argumentos. |
| Controle | `if`, `switch`, laços, `break`, `continue`, `return`, `goto`, recursão | O rótulo fica na mesma função. Struct e union passam e voltam por valor. |
| Decisões | _Bool e bool com stdbool.h | Zero vira falso. Um valor diferente de zero vira verdadeiro, mesmo se for 256. |
| Threads | `thrd_create`, `thrd_join` e mutex simples, de `<threads.h>` | Cada thread roda inteira quando é esperada. Corrida de dados e impasse param o programa. |
| Projeto | Protótipos, arquivos .c e .h, macros com até seis parâmetros, inclusão condicional | Macros variádicas com `__VA_ARGS__`, `#` e `##`. A biblioteca é um subconjunto. |

Os limites quantitativos estão em `src/vm/vm.h`. Os programas de `tests/c` comparam resultados. Os casos gerados de `tests/test_main.c` verificam operações inteiras com sinal, precedência e dois modos de indexar um vetor. A referência completa, com o modelo de memória, todos os limites e a API do hospedeiro, está em [C17.md](C17.md); o que roda sozinho a cada mudança está em [VALIDACAO.md](VALIDACAO.md).

### Experimento de 32 bits

```c
#include <stdio.h>
int main(void) {
    unsigned v[3] = {0u, 1u, 0xffffffffu};
    printf("%u\n", v[2]);
    v[2] += 1u;
    printf("%u\n", v[2]);
    return 0;
}
```

Avance até a primeira impressão e compare a terceira barra com as outras duas. Ela representa 4294967295. Somar 1 a esse valor faz o contador voltar a 0. Se comparar um int negativo com unsigned, o int se converte em unsigned. Assim, `-1 < 1u` vale 0. Nos deslocamentos, o tipo à esquerda determina o resultado. `010` é octal e vale 8.

### Comparações reproduzíveis

Na pasta do projeto com os testes habilitados, execute em PowerShell após compilar Release.

```powershell
build/Release/vm_generated.exe 1000000 125500
python -B tests/generated_diff.py build/Release/vm_generated.exe gcc --count 1024 --seed 311
```

Cada semente gera uma função auxiliar e um programa com 2 a 11 operações sobre uma variável, um vetor, um ponteiro, memória de malloc ou um campo de union em um laço com decisões. O gerador varia dez operadores, atribuição composta e chamadas. Compara saída, retorno e blocos não liberados. Para repetir só uma divergência, use quantidade 1 e a semente informada. O segundo comando também compila os mesmos programas em uma unidade de tradução temporária. Troque gcc por clang se disponível. O CTest cobre 1024 sementes fixas e a integração contínua varia o início da série. São programas válidos com limites conhecidos. Erros de sintaxe, uso inválido de memória e limites da VM ficam na suíte unitária.
