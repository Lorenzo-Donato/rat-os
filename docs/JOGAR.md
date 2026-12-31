# Guia do jogador

Este guia reúne tudo o que se pode fazer no jogo: teclas, comandos e modos. Para instalar e dar os primeiros passos, veja o [README](../README.md). Para saber o que cada etapa ensina e por que está naquela ordem, veja o [guia de treino](TREINO.md).

- [Começar](#começar)
- [Teclas](#teclas)
- [O terminal](#o-terminal)
- [A rota e a trilha](#a-rota-e-a-trilha)
- [RatStudio](#ratstudio)
- [Arena](#arena)
- [Batalhas de colônias](#batalhas-de-colônias)
- [Rat Memories](#rat-memories)
- [RatKernel](#ratkernel)
- [Academia, História, Catálogo e treino da API](#academia-história-catálogo-e-treino-da-api)
- [RAT-FM](#rat-fm)
- [Saves e pastas](#saves-e-pastas)

## Começar

O jogo abre com o boot da máquina e termina na tela inicial: **Continuar**, **Novo jogo**, **Tutorial**, **Carregar jogo**, **Manual do Operador**, **Configurações** e **Sair**.

- **Saves:** seis espaços, cada um com nome, missões, fazenda e tempo de jogo. O jogo salva sozinho; código da missão, campanha, fazenda e projeto da Arena ficam juntos no save. O progresso de versões antigas vira um save na primeira vez que o jogo abre.
- **Tutorial:** um modo à parte, de uns cinco minutos, só com o essencial da RatStudio e da Arena. Cada passo espera você fazer de verdade, e R-07 reage ao erro que aconteceu. Nada do que se faz nele conta no jogo: nenhum save fica aberto. `Ctrl+H` esconde R-07; `Ctrl+Q` volta à tela inicial, e `ESC` pergunta antes. Dentro de um jogo, o comando `tutorial` salva e leva para lá.
- **Manual (F9):** abre por cima de qualquer tela, com busca: teclas, C em exemplos curtos, o que cada erro quer dizer e o que fazer quando travar. A visão **guiada**, que é a padrão, mostra os assuntos já apresentados em qualquer módulo e o da atividade atual; **Tab** abre a referência **completa**. Nada fica trancado: a busca da visão guiada avisa o que existe na completa, e na Arena o manual abre sempre completo. F9 abre na página do assunto da atividade.
- **R-07 (F12):** abre por cima de qualquer atividade, com quatro páginas trocadas por **Tab**. O título diz quanto se espera de você: introdução, prática guiada, aplicação independente, otimização ou domínio avançado. Ler é opcional, e nada ali muda o seu código.
  - **Tarefas:** o que fazer agora, o que é obrigatório, o que é sugestão e o que é desafio opcional, conforme o seu código e a partida. Numa batalha, a lista muda com a rodada.
  - **Dica:** cinco níveis, um por vez, com **D** e **A**: conceito, estratégia, estrutura de dados, pseudocódigo e parte do código. A solução inteira nunca aparece ali.
  - **Por quê?:** a razão e a conta por trás do código: por que `my_x() + 1` é a casa da direita, para que serve a largura, de onde vem `y * largura + x`. Quando o seu programa usa a ideia, R-07 mostra a linha.
  - **O que aconteceu:** o que a última execução mostrou, com a linha, a consequência e o que investigar. Fato e palpite têm nomes diferentes.
  - **Ctrl+O** abre uma missão da RatStudio que treina a ideia isolada. **ESC** volta para onde você estava, com o código e a partida como ficaram.

- **AGORA:** o painel ao lado do código diz o próximo passo em toda missão, campo, capítulo, exercício e treino: o que fazer, como está a situação, em que linha, como saber que deu certo e por quê. Ele acompanha o que você digita e o resultado da última execução. No mapa, só fala do que a colônia já viu.
- **TODOs no editor:** ao lado de cada um aparece `‹ falta fazer`, `‹ escrito, falta testar`, `‹ ainda não passa` ou `‹ feito`. Na Arena, ele muda assim que o código roda e conta até o resultado aparecer, como em `‹ ratos: 3 de 4`. Ao chegar lá, vira `‹ feito`, a partida pausa (menos no modo autônomo) e o AGORA passa ao próximo passo. Se uma linha ficou de fora, ele avisa com `‹ rodou em parte` ou `‹ ainda não rodou`. O `‹ feito` só se desfaz se você mudar aquele trecho. A marca é só da tela: nada entra no seu arquivo. Numa run, o painel da rodada diz o arquivo, a linha e o que cada TODO pede.

![Terminal, memória do setor 7 e o corredor de dados](img/desk.jpg)

## Teclas

### Em qualquer tela

| Tecla | Ação |
| --- | --- |
| F1 | alterna português e inglês |
| F2 | liga ou desliga o efeito CRT (a intensidade fica em Configurações) |
| F3 | movimento reduzido (sem piscar, tremer ou cintilar) |
| F4 | alto contraste |
| Ctrl+F1..F4 | o mesmo, em qualquer tela (na Arena, F1..F4 trocam o espaço de trabalho) |
| F11 | tela cheia |
| F9 | Manual do Operador, na página da atividade |
| F12 ou Ctrl+M | R-07: tarefas, dicas, o porquê e o que aconteceu |
| ESC | volta uma tela; na mesa, vai para a tela inicial (o jogo só fecha em "Sair") |

Os divisores entre painéis se arrastam com o mouse. Os cantos movem os dois eixos, o botão direito arrasta de qualquer ponto do painel, e dois cliques no divisor voltam ao tamanho original. Os tamanhos voltam ao padrão ao fechar o jogo.

### Teclados em que F1 a F12 mudam brilho e volume

Todo atalho tem um par: **Ctrl+1 a Ctrl+9 valem por F1 a F9**, **Ctrl+Enter** roda, **Alt+← e Alt+→** valem por PgUp e PgDn, e **Alt+Enter** é tela cheia. Em Configurações, "Teclas mostradas" troca os textos do jogo de `F5` para `^5` (Ctrl+5). No Mac, **Command** faz o mesmo que Ctrl, Alt é a tecla **Option**, e o jogo já começa mostrando `^5`, porque ali as teclas F pedem Fn.

### No editor (RatStudio e Arena)

| Tecla | Ação |
| --- | --- |
| Tab | aceita a sugestão, ou indenta; Shift+Tab desindenta |
| Ctrl+Espaço | abre as sugestões |
| Alt+↑ / Alt+↓ | move a linha ou a seleção |
| Ctrl+D | duplica a linha |
| Ctrl+Shift+K | apaga a linha |
| F10 ou Ctrl+0 | modo foco: o editor ocupa a tela inteira; ESC volta |
| Alt+Shift+F | arruma a indentação; comentários viram linhas `//` que cabem na tela |
| Ctrl+K | comenta ou descomenta |
| Shift+setas, Ctrl+A | seleciona |
| Ctrl+C / X / V | copia, recorta, cola |
| Ctrl+Z / Ctrl+Y | desfaz, refaz |
| Ctrl+← / Ctrl+→ | anda por palavras |

Parênteses, chaves e aspas fecham sozinhos, e um erro de compilação aparece marcado na linha logo depois que você para de digitar. Dentro dos parênteses de uma chamada, a linha de baixo mostra a assinatura da função e o que ela faz enquanto você escreve os argumentos. Na RatStudio, a função pedida na missão fica destacada em âmbar no código.

Com o mouse, clique para posicionar o cursor, arraste para selecionar, dê dois cliques para marcar uma palavra e role com a roda.

## O terminal

A mesa é um terminal. ↑ e ↓ recuperam comandos, e Tab completa comandos e caminhos. PgUp e PgDn, Alt+← e Alt+→ ou a roda do mouse percorrem as últimas 512 linhas de saída, e Ctrl+End volta ao fim sem alterar o comando.

| Para | Comandos |
| --- | --- |
| Abrir um modo | `estudio`, `historia`, `memorias`, `arena`, `batalha`, `treino-api`, `catalogo`, `guias`, `kernel` |
| Saber o que fazer | `dica` (o próximo passo), `rota` (a ordem inteira), `ajuda`, `manual`, `tutorial` |
| Consultar a API | `explain share()` mostra o cartão de uma função |
| Ajustar | `idioma`, `crt`, `radio`, `limpar`, `boot`, `sobre`, `menu`, `sair` |
| Mexer nos arquivos da Arena, em `~/arena` | `ls`, `cd`, `pwd`, `tree`, `cat`, `mkdir`, `touch`, `rm [-r]`, `mv`, `edit` |
| Compilar e testar | `build` (também `gcc`, `cc` e `make`), `test` |
| Guardar versões | `commit`, `log`, `diff`, `restore N`, com o número que `log` mostra |
| Trocar programas | `export`, `import`, `desafiar` |

Os comandos também existem em inglês.

## A rota e a trilha

### A rota, entre os módulos

A linha do alto da mesa diz onde R-07 sugere continuar, e `rota` mostra a ordem inteira entre os módulos, com o motivo de cada etapa e o que já foi feito. Em resumo:

1. **Primeiros programas:** RatStudio (variáveis, laços, funções e vetores), alternada com os capítulos 1 a 4 da História e as funções básicas no treino da API.
2. **Memória:** ponteiros e `malloc` na RatStudio, cada um seguido dos capítulos do Rat Memories que o aprofundam.
3. **Estruturas de dados:** structs, filas e grafos na RatStudio, os capítulos 5 a 7 da História e os problemas fáceis do Catálogo.
4. **Padrões e colônias:** callbacks, padrões e ordenação, o fim da História, os problemas médios e o primeiro setor da conquista.
5. **O fundo da máquina:** alocadores, threads, RatKernel, os problemas difíceis e o resto da conquista.

É só uma sugestão. Qualquer etapa abre com Enter, em qualquer ordem, e a Arena não depende da rota. Quem diz à Academia que já programa bem recebe os fundamentos de C como opcionais. `dica` escreve a sugestão no terminal.

### A trilha, na RatStudio e na Arena

Missões da RatStudio e campos da Arena formam uma sequência só, de 144 etapas. Cada etapa apresenta uma ideia nova: aprende-se na oficina (com a Lousa Viva do R-07 em `Ctrl+E`) e usa-se logo depois comandando um rato. F8 segue para a próxima, e F6 (na RatStudio) ou C (na Arena) mostra a trilha inteira. Nada fica trancado.

Os parâmetros e os textos voltam em vários atos, cada vez um passo adiante: a cópia (3), o texto que acaba em `'\0'` (4), por valor e por endereço, `char *`, `int **` e `char **` (5), textos e vetores que crescem no heap (6), `argc` e `argv` (7). O campo Os bilhetes do guia usa um `char **` como roteiro de um rato.

Os atos 7, 8 e 9 preparam para as batalhas. No 7, cada estrutura aparece numa missão e várias voltam num mapa: a pilha lembra o caminho de volta, a fila acha o caminho mais curto, e uma função de avaliação escolhe qual peça no chão vale o desvio. No 8, quatro lições mostram um padrão de projeto cada uma (Command, State, Observer e Strategy), sempre a partir do problema que ele resolve. No 9, nove missões ensinam a ordenar e a não refazer contas, o que a oficina das batalhas recompensa. O 10 apresenta threads em três missões: esperar, dividir o trabalho e proteger uma variável com um mutex. O 11 sai do jogo: cada missão é uma peça do [RatKernel](KERNEL.md), um kernel que roda no QEMU.

## RatStudio

![O relatório depois de uma solução correta](img/explica.jpg)

Na mesa, digite `estudio`. São 120 missões, nesta ordem geral:

| Assunto | O que aparece |
| --- | --- |
| Primeiros programas | variáveis, `main` e `return 0`, tipos primitivos (`char`, `int`, `double`, `sizeof`), desenhos com laços, funções e variáveis `static` |
| Memória | vetores 1D, matrizes 2D, ponteiros e a aritmética deles, passagem por valor e por endereço, textos, `int **` e `char **`, `malloc`, `calloc` e `free`, grades dinâmicas achatadas (`y*w+x`) |
| Estruturas de dados | pilha, fila, tabela de espalhamento, lista encadeada, árvore, heap e grafos, com BFS na grade |
| Ordenação e reúso | bolha, seleção, inserção, shell, merge, quick, contagem, baldes e memoização |
| Bits e callbacks | máscaras, flags, campos e bitsets; tabelas de despacho, máquinas de estados, eventos e polimorfismo |
| C avançado | macros, `enum`, `union`, `void *`, strict aliasing, vetor flexível e funções variádicas |
| Desempenho e threads | AoS, SoA e trabalho em lotes; `<threads.h>`, `thrd_join` e mutex |
| Kernel | as peças do [RatKernel](#ratkernel) |

Como a resposta é conferida:

- A primeira missão usa uma entrada. As demais usam 48, metade delas gerada a partir do próprio texto do programa.
- Vale qualquer solução que acerte. Algumas etapas exigem uma técnica, como imprimir uma variável ou alocar memória, quando ela é o que se ensina ali.
- Quando a saída difere, o jogo mostra a primeira entrada que falhou.
- Espaços a mais e a quebra de linha final não contam, a não ser nas missões de desenho, em que os espaços fazem parte da resposta.
- Gastar menos passos rende mais na fazenda, mas nunca reprova. O painel de custo também mostra o pico de bytes alocados, quando há uso do heap.

Cada missão conhece os enganos mais comuns (acumulador que começa na quantidade, `maior` que começa em 0, uma volta a menos, limite incluído sem querer...). O programa é comparado com cada um deles em todas as entradas, então o diagnóstico depende do que o código faz, não de como foi escrito; um erro desconhecido não recebe diagnóstico inventado. A ajuda cresce: a conta no papel, uma pergunta, o que está acontecendo e, por fim, uma dica com código. Depois de passar, um relatório mostra o invariante, os valores pelos quais a variável principal passou, o custo e outro caminho possível.

| Tecla na RatStudio | Ação |
| --- | --- |
| F5 | roda a missão |
| Ctrl+E | explica: a ideia antes de rodar, a conta da entrada que falhou, ou por que a solução funciona |
| F6 | a trilha e o RatBrain, que sugere o próximo passo |
| F7 | visão de memória: pilha, heap e para onde cada ponteiro aponta |
| F8 | próxima etapa da trilha (missão ou campo da Arena) |
| PgUp / PgDn | anda passo a passo na execução |
| Ctrl+R | volta ao código inicial (Ctrl+Z desfaz) |

## Arena

A Arena é o treino: a sua colônia sozinha contra o mapa, uma ideia por campo. A batalha é o jogo inteiro, contra outra colônia. São três ratos, um setor com migalhas, paredes e insetos. Você não move os ratos: escreve o programa em C que cada um roda a cada turno.

| Tecla | Espaço |
| --- | --- |
| F1 | Operações: o mapa e o controle dos turnos |
| F2 | Worktree: arquivos e editor |
| F3 | RatMonitor: o que cada rato decidiu, e por quê |
| F4 | Documentação da API, com busca |

- **Ensaio (E):** dirija o rato com as setas; cada tecla mostra a chamada em C que faria o mesmo. Não conta como vitória.
- **Um turno de cada vez (F7):** compila se o texto mudou e anda um turno, sem sair do editor. O mapa fica ao lado do código.
- **Sozinha (M até "autônomo", ou Ctrl+P a partir do manual, em qualquer tela):** os turnos seguem sem mais nenhuma tecla. O painel Controle diz se a partida está `PAUSADO`, `PASSO A PASSO` ou `AUTÔNOMO`; Espaço ou Ctrl+P pausa (o atalho fica à vista no canto de baixo das quatro telas), e `+` e `-` no F1 mudam o ritmo sem mudar o resultado.
- **Até algo acontecer (M até "semiauto"):** Ctrl+P e Espaço rodam até o próximo motivo de parada, e a mensagem diz qual foi e como continuar. As teclas 1 a 6 no F1 escolhem os motivos; nas batalhas, a virada da rodada também para. No modo manual, Ctrl+P muda para autônomo; no semiautomático, ele mantém o modo.
- **Legenda (L em F1):** o que é cada símbolo e cada cor, ao lado do mapa.
- **Cores iguais no mapa e no código:** `move` claro, `gather` e `drop` âmbar, `attack` vermelho. As linhas que rodaram ganham uma barra, e a que agiu, uma seta.
- **Erros enquanto você escreve:** um instante depois de parar de digitar, a linha com erro é marcada.
- `Tab` escolhe o rato acompanhado no mapa, no código e no diagnóstico.

Nas missões da Arena, **D** em F1 alterna entre o objetivo, a dica e as funções da API usadas no exercício (nas dificuldades avançada e purista, sem a dica da missão). **Shift+R** repete com o código atual. **R** restaura o projeto inicial e guarda o anterior no histórico. No terminal, use `log` e `restore N` com o número mostrado. Em F4, digite uma função ou assunto para consultar a API. Veja o [guia de treino](TREINO.md).

Regras, limites e a API estão em [Arena e Worktree](ARENA.md), que também mostra como [investigar um turno](ARENA.md#investigar-um-turno).

### Vistas de memória no RatMonitor

Abra **F3 → 1**. L mostra os acessos recentes à memória. **V** serve para alternar entre detalhes, vetor local, pilha e fila. Use ← e → para mudar de página, ↑ e ↓ para escolher o rato e 1 para voltar aos detalhes. A consulta mantém os dados intactos.

- **Vetor** exibe cada posição de `recall`, inclusive os zeros.
- **Pilha** segue a convenção da trilha. `shared(0)` guarda o tamanho e os dados começam na posição 1. O topo aparece primeiro.
- **Fila** interpreta `shared(0)` como início e `shared(1)` como fim exclusivo. Os dois índices contam a partir da posição 2. Com início 2 e fim 4, por exemplo, entram as posições 4 e 5 do mural.

Essas duas leituras do mural são opcionais. O monitor só verifica os limites dos índices. Cabe ao programa adotar a convenção indicada.

## Batalhas de colônias

![Uma batalha de colônias, com a linha que decidiu o passo do rato](img/batalha.jpg)

Na mesa, digite `batalha` (ou tecle B na Arena). Duas colônias, o mesmo mapa espelhado, os mesmos recursos, e cada uma com o seu programa em C: ela constrói, recruta, pesquisa, colhe e luta pelo que o código decide.

**A run** é a partida principal, e nela se programa do começo ao fim. São cinco rodadas, e a colônia começa sabendo só andar, colher e erguer fazendas. A cada rodada o jogo para:

1. **Uma carta.** De três módulos sorteados (torres, oficina, feitiços, túneis, atlas...) você fica com um. Ele libera palavras novas da linguagem, e não faz nada até você escrever o código que as usa.
2. **Uma tarefa.** Uma regra nova aparece no mapa, em palavras: apertar só as marcas ímpares, em certa ordem, em certos turnos, todas juntas, desviar de uma chuva de telhas, ou usar na hora certa o módulo que você pegou. Passar a regra para C é com você. Resolver dá um selo (10 pontos) e bytes, e quem resolve primeiro ganha mais.
3. **Um ensaio (E).** Até 30 turnos numa cópia, que depois volta. Quantos por rodada, a dificuldade decide.

A rival tem as mesmas palavras, a mesma tarefa, e também escreve a cada rodada; a carta que ela pega aparece para você. Quem sai no meio continua de onde parou. **A conquista** é feita de runs: oito setores em fila, e a colônia leva adiante o que pesquisou.

**O modo livre** é a batalha com todas as palavras desde o começo, para testar um programa que joga sozinho. A liga e o código de outras pessoas ficam nele, e também a **bancada** (C): dois programas seus em até 64 mapas iguais, para saber se a mudança melhorou o código ou se foi sorte do mapa. Na run, a mesma tecla repete a última run terminada em outros mapas, com o código que você escreveu em cada rodada.

**A partida autônoma** é para escrever uma vez e assistir: no primeiro turno o programa é lacrado, e reage sozinho ao que o jogo avisa (`on_rat_lost`, `on_work_lost`, `on_nest_hit`, `on_hungry`, `on_enemy_spell`, `on_item_found`, `on_round_started`...). A tela acompanha o que acontece, e no fim F3 mostra os avisos que nenhuma função ouviu.

#### Recursos e regras

- **Quatro materiais:** bytes, madeira, pedra e sucata, cada um de um lugar. Toda ação custa alguma coisa: material, fôlego, tempo ou passos.
- **Seis jeitos de vencer** no modo livre: força, monumento, conhecimento, economia, território e valor no limite. Na run, força ou valor, com os selos.
- **Caminhos diferentes:** cinco vocações, oito classes e quatorze obras. Cada classe de rato tem um ofício que só ela faz.
- **Peças no chão:** aparecem nos cantos do mapa, com quem morre e a cada rodada. São oito peças, de mochila a caderno. Cada rato veste uma e pega sozinho a de nota maior; a nota é a sua função `on_item(item, grade)`. A névoa também as esconde, e nem todo desvio compensa.
- **Oficina:** A oficina comum fabrica cinco peças. Se o seu `on_craft` ordenar as partes, a peça sai melhor, e a ordenação certa depende de como elas chegam. Ventoinha, cantil e caderno só se acham no mapa ou com quem morre; o caderno também sai de uma receita híbrida, com o núcleo de um corruptor, onde as regras de campo valem.
- **Rodadas:** de tempos em tempos o mapa muda para os dois lados (desabamento, seca, apagão, frio...). O jogo para, o editor marca em vermelho o que deixou de servir, e F6 leva à linha.
- **Feitiços:** ratos parados em certo desenho deixam a colônia lançar um efeito, com um preço e um lado ruim que a rival pode aproveitar.
- **Pensar pouco compensa:** menos passos por rato rendem mais carga para feitiços, e quem gasta menos age primeiro. Quem exagera esquenta e perde um turno.
- **Mapas e rivais:** 12, 32 ou 64 células de lado, gerados por seed; dez rivais, o seu próprio campeão ou o código de outra pessoa.
- **Dificuldade:** iniciante, intermediário, avançado e purista, ao criar o jogo ou em Configurações. Muda o quanto a rival erra e o quanto R-07 ajuda na RatStudio.
- **Aliado:** dois programas na mesma colônia. Na run, o aliado é do jogo: cuida da economia e dos módulos, e a tarefa continua sendo sua.

#### Ferramentas

| Tecla | O que faz |
| --- | --- |
| H | replay: volta a qualquer turno com o código que rodou ali, mostra onde a partida virou e por quê; R retoma a rodada com o código de agora |
| V, ao preparar a batalha | versões: o código de hoje contra os de antes |
| L, ao preparar a batalha | liga: o seu programa contra todos |
| C, ao preparar a batalha | bancada |
| Z, F10, V | no mapa: zoom, mapa inteiro e troca de visão |
| Ctrl+R | roda os testes de `tests/` |
| Ctrl+Shift+R | em F2, restaura o arquivo aberto (`bot.c`, `lib.c`, `tarefa.c` ou outro que veio com o campo, capítulo, batalha ou run) como ele veio. S confirma e Esc cancela. Os outros arquivos e a partida permanecem. F5 compila. Use `log` e `restore N` no terminal para recuperar o projeto anterior |
| Ctrl+B | marca uma parada na linha |
| F3 | RatMonitor: tropas, inventário, economia, tático, custo por função, eventos, ações perdidas com motivo e linha, e ranking dos ratos |

### Ecossistema no modo livre

O F3 mostra os componentes e o progresso de vitória no inventário e as espécies e colmeias visíveis no painel tático. As colmeias podem desenvolver dois dos cinco ramos genéticos. Em batalhas livres, cada rival aprende com o histórico do save. A Bancada conserva aberturas fixas para comparação. No F4, procure por `genes_at`, `opening`, `on_species`, `components`, `hybrid` e `recycle`. O exemplo Sábia, em `tools/players/sabia.c`, coordena fabricação e pesquisa. A [referência das regras e da API](FRONTIER.md) inclui os custos e um roteiro de experimentação.

## Rat Memories

Digite `memorias` no terminal. É um módulo à parte, só de gerenciamento de memória em C: 111 exercícios em 16 capítulos, dos bytes e ponteiros a um alocador próprio, passando por `malloc`, `free`, arenas, pools, buddy e as ideias do jemalloc. Não é preciso avançar na campanha.

São cinco modalidades: aprender, prever, consertar, construir e otimizar. O módulo tem inspetor de heap, depurador, um sandbox que compara seis alocadores e um laboratório que mede o jemalloc real no seu computador. Os capítulos e as teclas estão em [Rat Memories](MEMORIAS.md).

## RatKernel

Termine as duas primeiras missões do ato 11 e digite `kernel` na mesa. Cada missão seguinte acrescenta algo que se vê: números, rolagem, pânico, relógio, teclado, memória, tarefas, comandos, paginação, disco. O jogo monta uma pasta com um kernel de 32 bits que usa as suas funções e copia o comando que o compila e o inicia no QEMU. Esse passo é seu, no terminal do computador, com clang, lld e QEMU instalados. O que instalar em cada sistema e as próximas etapas estão em [RatKernel](KERNEL.md).

## Academia, História, Catálogo e treino da API

- **Academia R-07 (`guias`, ou a tecla G):** um check-in rápido sobre a sua familiaridade com terminal, editor e programação, uma recomendação de por onde começar e 10 módulos interativos, com diagramas animados na Lousa Viva, um sandbox do editor e visitas guiadas às visões de memória.
- **Modo História (`historia`):** *Crônicas do Setor 7*, uma campanha narrativa linear de 10 capítulos em 3 atos, com R-07, Keith, Corvo e Oráculo. Vai dos primeiros comandos à busca em largura e à batalha de colônias. Os capítulos 6 a 9 ensinam ponteiros, structs, funções como valores e bits, e revelam esses assuntos no manual.
- **Treino da API (`treino-api`):** 111 exercícios curtos que cobrem todas as funções que os ratos podem chamar e todos os eventos `on_` que o jogo chama. Você escreve o programa, o F5 confere em 10 situações e o mapa mostra onde deu errado. Veja [como praticar](TREINO.md#treino-da-api).
- **Catálogo (`catalogo`):** 50 problemas clássicos de algoritmos (20 fáceis, 20 médios e 10 difíceis), com assuntos marcados e uma meta de passos, e 10 conquistas puras. Os enunciados são do RatOS; veja [de onde vem cada ideia](CATALOGO.md).

## RAT-FM

A rádio do jogo toca sozinha, com 10 faixas originais de Atmospheric e Liquid DnB e Jungle, de 146 a 176 BPM, sintetizadas na hora. `Alt+N` passa para a próxima, `Alt+P` volta à anterior e `Alt+M` troca o modo de escuta. No terminal, `radio` mostra o que mais dá para fazer. Veja a [arquitetura de áudio](AUDIO-PIPELINE.md) e a [origem de cada faixa](AUDIO-PROVENANCE.md).

## Saves e pastas

| Sistema | Pasta |
| --- | --- |
| Windows | `%APPDATA%\RatOS` |
| macOS | `~/Library/Application Support/RatOS` |
| Linux | `$XDG_CONFIG_HOME/ratos` (normalmente `~/.config/ratos`) |

Atualizar, reinstalar ou desinstalar **não apaga** essa pasta. Para começar do zero, apague-a você mesmo. Para guardar tudo ao lado do jogo, num pendrive (no Windows e no Linux), crie um arquivo vazio `portable.txt` junto do executável: o jogo passa a usar a pasta `data` ali. `--data PASTA` escolhe outra pasta numa execução.

Junto do jogo vêm dois programas de linha de comando (no Mac, em `/Applications/RatOS.app/Contents/MacOS`):

- `ratvm arquivo.c` roda um arquivo C na mesma máquina virtual, sem abrir a janela.
- `memlab` serve ao laboratório nativo do Rat Memories. Ele só roda cargas próprias, nunca o seu código.
