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
| 7 | M | tipos | 1, 2 | Tipos primitivos (`char`, `int`, `double`), cast e `sizeof`. Por que `7/2` difere de `(double)7/2`? |
| 8 | M | ronda | 2, 4 | Laço contado. Quantas leituras serão feitas? |
| 9 | M | alarme | 8 | Repetição condicional. Qual leitura encerra o laço? |
| 10 | M | maior | 8 | Acumulador. E se todos os números forem negativos? |
| 11 | C | dentes | 5, 8 | Percurso e saída antecipada. Como evitar duas ações? |
| 12 | M | limita | 4 | Parâmetro, escopo e retorno. Quem recebe o resultado? |
| 13 | M | salas | 8, 12 | Declaração em cabeçalho. Quem implementa a função? |
| 14 | M | mdc | 9, 12 | Resto e repetição (ou recursão). Quando é seguro dividir? |
| 15 | C | caminho | 5, 12 | Função de direção. Como reutilizá-la na volta? |
| 16 | M | soma_v | 8 | Primeiro vetor 1D: guardar `n` valores para reler após o limite. Qual é o último índice válido? |
| 17 | M | inverter | 16 | Vetor de trás para frente. Qual é a última posição escrita? |
| 18 | M | buscar | 16 | Busca linear, sentinela `-1` e frequência. Por que `0` não pode indicar ausência? |
| 19 | M | ordenar | 10, 17 | Laços aninhados. Qual trecho já está ordenado? |
| 20 | M | grade | 16, 19 | Matriz 2D `m[y][x]`, soma de linhas e borda. Como evitar somar os 4 cantos duas vezes? |
| 21 | C | rota | 3, 17 | Vetor de passos. O que acontece ao acabar o plano? |
| 22 | M | endereco | 12 | Primeiro ponteiro (`&x` e `*p`): alterar no local. Por que editar uma cópia não afeta quem chamou? |
| 23 | M | troca | 22 | Trocar dois endereços `*a` e `*b`. Quem vê o valor trocado? |
| 24 | M | extremos | 10, 23 | Saídas por ponteiro. Onde ficam os dois resultados? |
| 25 | M | ponteiro_v | 16, 22 | Aritmética de ponteiros `[inicio, fim)`. Quantos bytes `inicio++` avança num `int *`? |
| 26 | C | radar | 15, 24 | Busca no mapa. Quem recebe x e y? |
| 27 | M | duplica | 17, 23 | Alocação no heap (`malloc`) e vida útil. A cópia sobrevive ao retorno? |
| 28 | M | zerado | 16, 27 | `calloc` entrega o bloco já zerado + `free`. Qual é o trade-off frente a `malloc`? |
| 29 | M | filtro | 17, 27 | Capacidade em bytes (`n * sizeof(int)`) e liberação. Quem chama `free`? |
| 30 | M | mapa_din | 20, 27 | Grade 2D achatada no heap (`g[y * w + x]`) e 4 vizinhos `DX/DY`. Como proteger as bordas? |
| 31 | C | migalhas | 6, 26 | Integração. Como reagir quando um depósito acaba? |
| 32 | C | desvio | 11, 21 | Orientação local. Qual parede acompanhar na curva? |
| 33 | M | apelido | 7, 17 | Texto em vetor de char. Onde termina a sequência? |
| 34 | M | recado | 33 | Texto percorrido até o 0. Onde começa uma palavra? |
| 35 | M | cracha | 34 | Texto montado num vetor. Quem põe o 0 do fim? |
| 36 | M | ficha | 12, 33 | Struct. Quais campos pertencem ao mesmo registro? |
| 37 | M | turma | 24, 36 | Vetor de structs. O endereço é da ficha ou de uma cópia? |
| 38 | M | pilha | 17 | Último a entrar, primeiro a sair. Onde está o topo? |
| 39 | M | rede | 38 | Grafo e DFS. Como evitar voltar em círculo? |
| 40 | M | ilhas | 39 | Componentes de um grafo. Quem visita o que a sala 0 não alcança? |
| 41 | C | fio | 21, 38 | Pilha de passos. Qual direção desfaz a última? |
| 42 | M | fila | 14, 17 | Ordem de chegada. Quem volta ao fim da fila? |
| 43 | M | labirinto | 20, 30, 42 | BFS completa na grade em C puro (`dist[y][x]` + fila FIFO). Por que a 1ª visita garante menor caminho? |
| 44 | C | busca | 15, 39, 43 | BFS na grade da Arena. Como preservar o primeiro passo? |
| 45 | M | boot | 39, 42 | Ordenação topológica. O que muda para quem esperava? |
| 46 | M | tabela | 14, 17 | Hash. Como distinguir colisão de repetição? |
| 47 | M | lista | 27, 36 | Encadeamento. Como chegar ao próximo nó? |
| 48 | M | arvore | 12, 47 | Recursão. Qual é o caso de parada? |
| 49 | M | triagem | 17, 48 | Heap de prioridade. Qual elemento fica na raiz? |
| 50 | M | pesos | 39, 44 | Caminho mínimo. Menos arestas implica custo menor? |
| 51 | M | estrela | 50 | A*. Qual parcela do custo é uma estimativa? |
| 52 | M | cabos | 40, 48 | Árvore geradora mínima com grupos. Por que o cabo que fecha uma volta fica de fora? |
| 53 | C | achados | 10, 12 | Função de avaliação. O que muda ao trocar as notas? |
| 54 | C | ordens | 42 | Fila compartilhada. Qual rato avança o índice? |
| 55 | C | estados | 6, 32 | Estados. Como distinguir ida e volta na mesma casa? |
| 56 | C | alarme | 26, 54 | Eventos. Como distinguir um aviso antigo de um novo? |
| 57 | C | planos | 11, 55 | Estratégia. O que dispara a mudança de plano? |
| 58 | C | forte | 57 | Obra e reparo. Quando é permitido reforçar? |
| 59 | C | vigia | 53, 57 | Armadilhas e itens. O que indica o sinal de trap_at? |
| 60 | C | folego | 6 | Energia. Quando entregar antes de encher? |
| 61 | C | remessa | 60 | Estoque e recrutamento. Quanto está disponível agora? |
| 62 | C | rodadas | 32, 56 | Memória e eventos. O que fazer sem a busca? |
| 63 | M | bolha | 19 | Trocas. Quando uma passagem basta? |
| 64 | M | selecao | 63 | Seleção. Quantas trocas bastam? |
| 65 | M | encaixe | 19 | Inserção. Que prefixo permanece ordenado? |
| 66 | M | salto | 65 | Shell. O que muda ao reduzir o intervalo? |
| 67 | M | intercala | 29, 65 | Merge. Quanta memória auxiliar fica viva? |
| 68 | M | pivo | 19, 48 | Partição. Como tratar valores iguais ao pivô? |
| 69 | M | gavetas | 17, 46 | Contagem. De quanto espaço o intervalo precisa? |
| 70 | M | baldes | 65, 69 | Baldes por faixa. Por que ordenar só dentro de cada um? |
| 71 | M | degraus | 17, 48 | Memoização e custo. Quantas chamadas repetidas são evitadas? |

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
