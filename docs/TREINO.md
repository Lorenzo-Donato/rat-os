# Primeiros passos e validação

## Para quem está começando

No RatStudio, abra Ctrl+E antes de rodar. Preveja o resultado, pressione F5 e compare com a saída. F7 mostra a memória e PgUp/PgDn percorrem a execução. Em caso de redeclaração, ▸ indica a primeira declaração e ✗ a repetição. Para mudar um valor existente, use `x = 2;` sem repetir o tipo.

Na Arena, observe uma ação por vez com F7. Em F1, D percorre conceito, estratégia, API, algoritmo e implementação. PgUp, PgDn e a roda percorrem dicas longas. No avançado ficam conceito e API. No purista fica a API. Shift+R repete a partida com seu código. R substitui o projeto inteiro da missão, inclusive arquivos auxiliares. Para recuperar a versão anterior, saia para o terminal e use `log` e `restore N` no mesmo campo. O histórico é limitado a 20 versões e depende da gravação do perfil para sobreviver à saída. No ensaio, R reinicia só a simulação.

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

M indica missão da RatStudio e C indica campo da Arena. Os números sugerem etapas para retomar. A última coluna propõe uma maneira de conferir a compreensão. A ordem acompanha `src/core/trail.c` e não cria bloqueios no jogo.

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
| 18 | M | salas | 9, 17 | Declaração em cabeçalho. Quem implementa a função? |
| 19 | M | mdc | 10, 17 | Resto e repetição (ou recursão). Quando é seguro dividir? |
| 20 | M | losango | 13, 16 | Função `void` usada duas vezes. Por que a linha do meio não se repete? |
| 21 | M | senha | 16 | Variável `static`. O que sobrevive ao `return`? |
| 22 | M | quadrado | 17 | Macro com parâmetro. O que acontece com `2 + 1` sem os parênteses? |
| 23 | M | portas | 14 | Máscara e teste com `&`. Por que comparar com a máscara, e não só com 0? |
| 24 | C | caminho | 5, 17 | Função de direção. Como reutilizá-la na volta? |
| 25 | M | soma_v | 9 | Primeiro vetor 1D: guardar `n` valores para reler após o limite. Qual é o último índice válido? |
| 26 | M | inverter | 25 | Vetor de trás para frente. Qual é a última posição escrita? |
| 27 | M | buscar | 25 | Busca linear, sentinela `-1` e frequência. Por que `0` não pode indicar ausência? |
| 28 | M | esteira | 16, 26 | Função que muda o vetor de quem chamou. Em que ordem copiar sem perder nada? |
| 29 | M | ordenar | 11, 26 | Laços aninhados. Qual trecho já está ordenado? |
| 30 | M | grade | 25, 29 | Matriz 2D `m[y][x]`, soma de linhas e borda. Como evitar somar os 4 cantos duas vezes? |
| 31 | M | transposta | 30 | Ordem dos laços numa matriz. O que muda se x vier por fora? |
| 32 | M | tela | 13, 30 | Matriz de `char` como tela. O que acontece com quem é gravado por último? |
| 33 | M | habilidades | 23, 25 | Ligar, desligar e alternar flags. O que `^=` faz duas vezes? |
| 34 | M | frequencia | 23 | Campos de um número. Por que deslocar antes de mascarar? |
| 35 | C | rota | 3, 26 | Vetor de passos. O que acontece ao acabar o plano? |
| 36 | M | endereco | 17 | Primeiro ponteiro (`&x` e `*p`): alterar no local. Por que editar uma cópia não afeta quem chamou? |
| 37 | M | troca | 36 | Trocar dois endereços `*a` e `*b`. Quem vê o valor trocado? |
| 38 | M | extremos | 11, 37 | Saídas por ponteiro. Onde ficam os dois resultados? |
| 39 | M | ponteiro_v | 25, 36 | Aritmética de ponteiros `[inicio, fim)`. Quantos bytes `inicio++` avança num `int *`? |
| 40 | M | cada | 17, 39 | Função como argumento. Quem decide o que acontece com cada item? |
| 41 | C | radar | 24, 38 | Busca no mapa. Quem recebe x e y? |
| 42 | M | duplica | 26, 37 | Alocação no heap (`malloc`) e vida útil. A cópia sobrevive ao retorno? |
| 43 | M | zerado | 25, 42 | `calloc` entrega o bloco já zerado + `free`. Qual é o trade-off frente a `malloc`? |
| 44 | M | filtro | 26, 42 | Capacidade em bytes (`n * sizeof(int)`) e liberação. Quem chama `free`? |
| 45 | M | mapa_din | 30, 42 | Grade 2D achatada no heap (`g[y * w + x]`) e 4 vizinhos `DX/DY`. Como proteger as bordas? |
| 46 | M | linhas | 31, 44 | `int **`: um bloco de ponteiros e um por linha. Em que ordem liberar? |
| 47 | M | pascal | 46 | Linhas de tamanhos diferentes no heap. Quantos inteiros são pedidos ao todo? |
| 48 | M | generica | 37, 42 | `void *` e `memcpy`. Quem sabe o tamanho do que está ali? |
| 49 | C | migalhas | 6, 41 | Integração. Como reagir quando um depósito acaba? |
| 50 | C | desvio | 15, 35 | Orientação local. Qual parede acompanhar na curva? |
| 51 | M | apelido | 8, 26 | Texto em vetor de char. Onde termina a sequência? |
| 52 | M | recado | 51 | Texto percorrido até o 0. Onde começa uma palavra? |
| 53 | M | cracha | 52 | Texto montado num vetor. Quem põe o 0 do fim? |
| 54 | M | ficha | 17, 51 | Struct. Quais campos pertencem ao mesmo registro? |
| 55 | M | turma | 38, 54 | Vetor de structs. O endereço é da ficha ou de uma cópia? |
| 56 | M | carga | 54 | União com etiqueta. O que diz qual campo vale? |
| 57 | M | termometro | 34, 56 | Strict aliasing. Por que copiar os bytes em vez de converter o ponteiro? |
| 58 | M | carta | 42, 54 | Vetor no fim da struct. Quantos bytes pedir ao `malloc`? |
| 59 | M | colonia | 34, 55 | Estados de 2 bits. Em que byte está o rato 17? |
| 60 | M | pilha | 26 | Último a entrar, primeiro a sair. Onde está o topo? |
| 61 | M | rede | 60 | Grafo e DFS. Como evitar voltar em círculo? |
| 62 | M | ilhas | 61 | Componentes de um grafo. Quem visita o que a sala 0 não alcança? |
| 63 | C | fio | 35, 60 | Pilha de passos. Qual direção desfaz a última? |
| 64 | M | fila | 19, 26 | Ordem de chegada. Quem volta ao fim da fila? |
| 65 | M | labirinto | 30, 45, 64 | BFS completa na grade em C puro (`dist[y][x]` + fila FIFO). Por que a 1ª visita garante menor caminho? |
| 66 | C | busca | 24, 61, 65 | BFS na grade da Arena. Como preservar o primeiro passo? |
| 67 | M | visitadas | 33, 65 | Bitset. O que dizem `v / 32` e `v % 32`? |
| 68 | M | boot | 61, 64 | Ordenação topológica. O que muda para quem esperava? |
| 69 | M | tabela | 19, 26 | Hash. Como distinguir colisão de repetição? |
| 70 | M | lista | 42, 54 | Encadeamento. Como chegar ao próximo nó? |
| 71 | M | arvore | 17, 70 | Recursão. Qual é o caso de parada? |
| 72 | M | triagem | 26, 71 | Heap de prioridade. Qual elemento fica na raiz? |
| 73 | M | pesos | 61, 66 | Caminho mínimo. Menos arestas implica custo menor? |
| 74 | M | estrela | 73 | A*. Qual parcela do custo é uma estimativa? |
| 75 | M | cabos | 62, 71 | Árvore geradora mínima com grupos. Por que o cabo que fecha uma volta fica de fora? |
| 76 | C | achados | 11, 17 | Função de avaliação. O que muda ao trocar as notas? |
| 77 | M | despacho | 26, 40 | Tabela de funções. O que conferir antes de usar o índice? |
| 78 | C | ordens | 64 | Fila compartilhada. Qual rato avança o índice? |
| 79 | M | humor | 4, 54 | `enum` e `typedef`. O que muda ao criar um valor novo? |
| 80 | M | maquina | 77, 79 | Estado como função. Quem escolhe o próximo? |
| 81 | C | estados | 6, 50 | Estados. Como distinguir ida e volta na mesma casa? |
| 82 | C | reflexos | 80, 81 | Tabela de estados na Arena. Por que guardar o índice, e não o ponteiro? |
| 83 | M | eventos | 48, 77 | Assinantes com `void *`. Quem é dono do contexto? |
| 84 | C | alarme | 41, 78 | Eventos. Como distinguir um aviso antigo de um novo? |
| 85 | M | cerebro | 40, 83 | Função que devolve função. Em que momento a escolhida é chamada? |
| 86 | C | planos | 15, 81 | Estratégia. O que dispara a mudança de plano? |
| 87 | M | oficio | 54, 85 | Polimorfismo com struct de funções. O que muda em quem chama ao criar um ofício? |
| 88 | C | papeis | 86, 87 | Um papel por rato. Como criar outro sem mudar quem chama? |
| 89 | M | diario | 52 | Função com `...`. Como ela sabe quando parar? |
| 90 | C | forte | 86 | Obra e reparo. Quando é permitido reforçar? |
| 91 | C | vigia | 76, 86 | Armadilhas e itens. O que indica o sinal de trap_at? |
| 92 | C | folego | 6 | Energia. Quando entregar antes de encher? |
| 93 | C | remessa | 92 | Estoque e recrutamento. Quanto está disponível agora? |
| 94 | C | rodadas | 50, 84 | Memória e eventos. O que fazer sem a busca? |
| 95 | M | bolha | 29 | Trocas. Quando uma passagem basta? |
| 96 | M | selecao | 95 | Seleção. Quantas trocas bastam? |
| 97 | M | encaixe | 29 | Inserção. Que prefixo permanece ordenado? |
| 98 | M | salto | 97 | Shell. O que muda ao reduzir o intervalo? |
| 99 | M | intercala | 44, 97 | Merge. Quanta memória auxiliar fica viva? |
| 100 | M | pivo | 29, 71 | Partição. Como tratar valores iguais ao pivô? |
| 101 | M | gavetas | 26, 69 | Contagem. De quanto espaço o intervalo precisa? |
| 102 | M | baldes | 97, 101 | Baldes por faixa. Por que ordenar só dentro de cada um? |
| 103 | M | comparador | 29, 40 | Ordenar com um callback. O que o sinal da resposta quer dizer? |
| 104 | M | degraus | 26, 71 | Memoização e custo. Quantas chamadas repetidas são evitadas? |
| 105 | M | colunas | 46, 55 | AoS e SoA. Quais bytes uma soma de energia precisa ler? |
| 106 | M | sistemas | 105 | Um laço por sistema. Quais colunas cada um toca? |
| 107 | M | lotes | 40, 106 | Um callback por lote. Quantas chamadas são feitas? |
| 108 | M | turno | 16, 36 | `thrd_create` e `thrd_join`. A partir de que linha o resultado é seu? |
| 109 | M | metades | 25, 54, 108 | Dividir sem compartilhar. Por que aqui não é preciso um mutex? |
| 110 | M | cofre | 109 | Corrida de dados e mutex. Quais são os três passos de `cofre += valor`? |
| 111 | M | celula | 34 | Dois campos de bits num `uint16_t`. O que um `char` acima de 127 faz com a cor? |
| 112 | M | escreve | 39, 45, 111 | A tela como memória. Onde a próxima letra cai depois do `'\n'`? |
| 113 | M | numero | 26, 53 | Número em texto sem `printf`. Por que o 0 pede um `do`/`while`? |
| 114 | M | rola | 43, 112 | Cópia dentro do próprio vetor. Por que ir de cima para baixo? |
| 115 | M | panico | 112, 113 | Compor as peças prontas. O que quem lê precisa saber para achar o defeito? |
| 116 | M | entrada | 111 | Um endereço de 32 bits em duas metades. Quem chama esta rotina? |
| 117 | M | relogio | 113 | Batidas em horas. Por que cada parte tem sempre dois algarismos? |
| 118 | M | tecla | 111, 116 | Tabela e estado entre chamadas. O que o teclado avisa ao soltar uma tecla? |
| 119 | M | paginas | 111, 116 | Arredondar para cima e para baixo. Por que tamanho / PAGINA conta demais? |
| 120 | M | quadro | 34, 119 | Um bit por página. Quem garante que uma página tem um dono só? |
| 121 | M | kmalloc | 43, 120 | Cabeçalhos dentro da própria memória. Por que cortar a sobra? |
| 122 | M | kfree | 121 | Devolver e juntar. O que acontece num programa que nunca termina? |
| 123 | M | prepara | 39, 116 | Uma tarefa é uma pilha. Em que ordem a CPU tira os números? |
| 124 | M | proxima | 108, 123 | Revezar sem deixar ninguém com fome. Por que começar em atual + 1? |
| 125 | M | edita | 39, 118 | Uma linha que se corrige. Onde fica o 0 depois de apagar? |
| 126 | M | separa | 39, 125 | Cortar a linha sem copiar nada. Quem marca o fim de cada palavra? |
| 127 | M | executa | 77, 126 | Um nome digitado chama uma função. Por que == não compara textos? |
| 128 | M | mapeia | 111, 120 | Diretório, tabela e página. De onde vem a primeira tabela? |
| 129 | M | traduz | 128 | O caminho que o processador faz sozinho. Quais bits do item são endereço? |
| 130 | M | falta | 121, 128 | Dar a página só quando alguém a toca. Quando a falta é mesmo um erro? |
| 131 | M | pedido | 111, 116 | 28 bits em quatro bytes. Como falar com um disco sem sistema? |
| 132 | M | carrega | 39, 131 | Pôr um programa ELF na memória. Por que há dois tamanhos? |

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

In Arena, press F7 for one turn. In F1, D cycles through the available hints. Use PgUp, PgDn or the wheel to scroll. Shift+R retries with your code. R replaces the entire mission project, including extra files. Use `log` and `restore N` in the same field's terminal to recover the previous version. History holds up to 20 versions and needs a saved profile to survive exit. During rehearsal, R only restarts the simulation.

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
