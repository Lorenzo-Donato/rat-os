# Rats: Arena e Rat Worktree

Estado em 19/12/2026. Este documento registra o que foi construído, como as peças se encaixam, o que ficou de fora e por quê.

## Treino e consulta

Depois da partida, Ctrl+J em F1 exporta o registro para replay.txt na pasta do save aberto. A exportação durante a revisão usa a partida completa. A anterior fica em replay.txt.bak. O formato textual RatOS-replay 1 guarda cenário, semente, regras, jogadores, recursos iniciais, ordens e ações por turno e resultado. Os turnos começam em zero. Unidades omitidas têm todos os campos zerados. Em F1, fora da run e do ensaio, Ctrl+I abre o replay selado do perfil ativo em uma simulação separada. Espaço pausa ou continua, as setas percorrem turnos, Home e End vão aos extremos e + e - ajustam a velocidade. Esc volta à partida original. O leitor valida as decisões e o resultado sem executar código do arquivo.


A trilha tem 144 etapas. No ato 8, depois de planos, entram `forte`, `vigia`, `folego`, `remessa` e `rodadas`. Os campos usam as regras de colônia com objetivos locais. A simulação e o replay usam a mesma carga de cenário. O histórico e os saves identificam cada campo pelo nome estável. O subconjunto de C da RatVM está em [C17.md](C17.md), e a validação automatizada, em [VALIDACAO.md](VALIDACAO.md).

Em F1, D percorre cinco dicas nos campos de treino: conceito, estratégia, estrutura de dados (com as funções da API que ajudam), pseudocódigo e parte do código. No avançado ficam conceito e estrutura. No purista fica apenas a estrutura. Em batalhas e runs, D abre R-07 (F12) com as dicas da rodada e da tarefa. As tarefas de F12 acompanham a partida e separam o obrigatório, o sugerido e o opcional. F4 pesquisa nomes e explicações da API sem distinguir maiúsculas e acentos. As setas escolhem um resultado e Esc limpa a pesquisa. O [guia de treino](TREINO.md) lista objetivos e experimentos.

## Em uma frase

Na mesa, `arena` abre o setor 7: três ratos, migalhas espalhadas, paredes e insetos. O jogador não move os ratos. Ele escreve o programa que cada rato roda a cada turno, compila com F5, roda turnos, lê no F3 o que cada rato decidiu e por quê, e melhora o código.

## O que existe

### RatVM v1 (`src/vm/`)

A VM ganhou o que a Arena precisava, e nada além disso:

- Funções `int` e `void` com até 6 parâmetros `int`, protótipos, recursão com pilha limitada (48 chamadas, 4096 células, 1100 por quadro).
- Projetos com vários arquivos: cada `.c` é uma unidade de tradução. `#include "x.h"` cola um cabeçalho do projeto: procura ao lado do arquivo, depois em `include/`, depois na raiz. `#include <...>` e guardas de inclusão continuam aceitos.
- Ligação no estilo do `ld`: `referência indefinida para 'f'` e `múltipla definição de 'f'; a primeira está em a.c:1`. Os diagnósticos levam o nome do arquivo.
- API do hospedeiro: o jogo registra funções e constantes nomeadas, e uma função do hospedeiro pode parar o programa com um erro na linha da chamada (`vm_host_fail`).
- `vm_compile` + `vm_call`: compila uma vez e chama uma função com orçamento de passos. `vm_run` mantém o comportamento antigo, e as missões da RatStudio não mudaram.
- Correção: antes, um programa com muitas declarações em blocos separados podia passar do limite de slots e escrever fora do vetor. Agora o compilador recusa.

Depois vieram a v2 (vetores, ponteiros e heap) e a v3 (`char`, textos, structs, `enum`, `typedef`, `switch`, globais, matrizes, operadores de bits e `#define` sem parâmetros).

### Rat Worktree (`src/core/worktree.*`, `src/core/project.*`)

- Os arquivos do projeto ficam na memória e são salvos como um único arquivo (`arena.wt`) na pasta de dados do jogador. A Worktree nunca vira pasta no disco do hospedeiro.
- Cada caminho é resolvido contra um diretório atual, não pode sair da raiz e tem alfabeto, profundidade (4 pastas) e tamanho limitados. Limites: 64 itens, 16 KiB por arquivo, 128 KiB no total.
- Operações: `mkdir`, `touch`, escrever, mover/renomear (uma pasta leva o conteúdo junto e não entra em si mesma), apagar (pasta só vazia, ou recursivo).
- Salvamento atômico: grava `arena.wt.tmp`, guarda o anterior como `.bak` e renomeia. Um arquivo danificado é recusado inteiro, e o jogo abre o `.bak` avisando o jogador.
- O mesmo projeto aparece na mesa (shell) e na Arena (F2). `--no-save` deixa tudo só na memória.

### A simulação (`src/arena/arena.*`)

- C puro, sem tela e sem VM. O mundo só muda em `arena_resolve`, que recebe uma intenção por unidade.
- Ordem do turno: recusas com motivo → mordidas simultâneas → movimentos → coleta → entregas e insetos roendo o ninho → novos insetos, visão, resultado.
- Conflitos justos: quando vários querem a mesma célula, ou quando um depósito tem menos bytes que coletores, uma prioridade que gira a cada turno decide. Trocas de lugar são bloqueadas. Quem fica parado bloqueia quem queria a sua célula.
- Determinismo: o único acaso é um xorshift com seed guardado no estado. `arena_hash` permite comparar partidas inteiras.
- Névoa: a colônia lembra o que viu (`seen`) e só sabe onde estão os insetos que algum rato vê agora.
- Cada evento é um dado estruturado (quem, onde, quanto, linha do código). O texto só é montado na hora de mostrar, em PT ou EN.

### O programa da colônia (`src/arena/bot.*`)

- A build compila todo `.c`/`.h` do projeto, menos `tests/`, a partir de uma cópia: editar depois da build não muda o programa que está rodando.
- Para cada rato, a cada turno: primeiro os eventos do turno anterior (`on_enemy_detected`, `on_resource_depleted`, `on_unit_damaged`, `on_route_blocked`, `on_inventory_full`), depois `on_item`, se há uma peça embaixo dele, e então `on_turn_started`. Depois de resolvido o turno vem `on_turn_ended`, onde ações são ignoradas.
- Vale a primeira ação de cada rato no turno. As outras são contadas, com a linha da primeira ignorada.
- Memória persistente controlada pela engine: `remember`/`recall`, 8 inteiros por rato, e até 24 com um caderno.
- Orçamento de 6000 passos por rato por turno. Um laço infinito ou uma divisão por zero param só aquele rato naquele turno, e o erro aparece com arquivo e linha.
- API completa no F4 e em `bot.h`.

### A interface (`src/scenes/arena/`)

| Tecla | Espaço | O que mostra |
| --- | --- | --- |
| F1 | Operações | tabuleiro com coordenadas e três visões (mapa, "o que o código vê", bytes), inspetor de célula, tabela da colônia, acontecimentos com causa, controle de turnos |
| F2 | Worktree | árvore de arquivos, até 4 abas, editor com destaque de sintaxe, busca, compilação com diagnósticos, F6 vai ao erro |
| F3 | RatMonitor | oito abas (1 a 8, ou Tab): Tropas, Inventário, Economia, Tático, Profiler (P), Eventos, Perdas (A), Analytics; num campo da trilha, só as que têm o que mostrar |
| F4 | Documentação | ciclo do turno, API, ações, memória, as funções on_, regras, Worktree, limites, e o problema do caminho reto, sem dar a solução |

- Trocar de espaço não perde nada: arquivo, cursor, posição no tabuleiro e partida em andamento vivem no mesmo estado. A partida continua rodando com o editor aberto.
- Autonomia: manual (Espaço resolve um turno), semiautomático (para em mordida, inimigo, erro ou fim) e autônomo (começa ao ser escolhido em M e vai até o fim; numa run, até a rodada virar; uma parada marcada por você também o interrompe). O modo é a escolha; o que acontece agora é um só estado (`PlayState`): pausado, passo a passo ou rodando. F7 anda um turno e deixa em passo a passo. Ctrl+P roda ou pausa em qualquer espaço: no manual, passa para autônomo; no semiautomático, mantém o modo e roda até o próximo motivo de parada; a borda de baixo dos painéis mostra sempre o que ele faz agora (`play_hint`). L abre a legenda dos símbolos. O tempo do relógio só decide quando o próximo turno acontece, nunca o que acontece nele. Velocidade de 1 a 200 turnos/s, Shift+R repete com a mesma seed e N troca a seed. Nas missões, R em F1 restaura os arquivos iniciais, guarda a versão anterior no histórico e recompila. Em ensaios e batalhas, R só reinicia a partida. Na árvore em F2, R renomeia.
- O log do operador só mostra o que a colônia poderia saber.
- O editor da RatStudio virou um componente compartilhado (`editor_view`), com destaque de sintaxe nas duas telas.

### Investigar um turno

1. Avance com F7. Abra F3 e a aba 1. Escolha o rato com ↑ e ↓. V percorre as visualizações, entre elas o resumo dos últimos 12 turnos observados. Compare origem, destino pedido e ação. Um padrão de posições repetidas pode ser uma patrulha útil. O resumo não aumenta a contagem de perdas.
2. Pressione L para abrir ou fechar o histórico. Use ← e → por acesso, PgUp e PgDn por página ou a roda para percorrer os registros. C abre a linha quando a revisão compilada ainda corresponde ao editor. O histórico junta leituras e escritas locais do rato e acessos ao mural pelo programa do jogador, inclusive os de outros ratos. Uma escrita mostra o valor anterior e o novo.
3. O limite de 256 acessos vale para o conjunto, antes de filtrar por rato. Quando a lista enche, os mais antigos saem e aparece um aviso. Os dados ficam na memória da sessão. Um replay não recupera essa lista. Para investigar uma recusa, compare o pedido com a aba Perdas quando disponível.
4. Em F1, D percorre as dicas do treino. PgUp, PgDn e a roda percorrem o texto da dica aberta. O modo avançado mostra conceito e estrutura. O purista mostra só ela. Em partidas competitivas, D abre as dicas da rodada em F12.

### Campos, ensaio e turno animado

- `fields.*` descreve os campos como dados: mapa, objetivo, dica e programa inicial. Além das quatro oficinas de batalha, há três objetivos básicos de campo como guardar bytes, chegar à marca `><` e derrubar insetos. Cada campo tem seu próprio projeto (`arena-<id>.wt`); o setor 7 continua em `arena.wt`.
- `field_lessons.c` tem as quinze lições para as batalhas: mão na parede, pilha de passos, busca com fila, o que vale o desvio (função de avaliação), ordens no mural (Command), estados (State), uma tabela de funções por estado, alarme (Observer), planos (Strategy) e um papel por rato (ponteiros para função), mais as oficinas forte, vigia, folego, remessa e rodadas (defesa, armadilhas, fôlego, logística e eventos de rodada). Em cada uma faltam peças do programa, e o editor abre nelas. Um teste confere que o programa como vem perde e que a menor resposta vence.
- `core/trail.*` intercala esses campos com as missões. Só uma vitória do programa conta; o ensaio não.
- Nos campos de lição, compilar recomeça a partida. No setor 7, a build nova entra com a partida em andamento.
- O ensaio usa `match_play_by_hand`: as mesmas regras, com a intenção vinda do teclado para um rato.
- `board.*` desenha o tabuleiro, o objetivo e a lente de código, para F1 e F2. O turno aparece em três fases, na ordem das regras; com `--reduce-motion`, só o resultado.
- A RatVM anota as linhas executadas (`VmCoverage`). O editor só as acende enquanto o texto é igual ao que foi compilado.
- Ela também conta as voltas de cada laço (`×7` no fim da linha) e entrega as variáveis vivas quando o rato pede a ação (`vm_host_memory`), que aparecem na lente e no F3.
- Um turno nunca roda uma versão antiga do projeto: `BotProgram.revision` identifica as fontes da build, e o que não pôde ser salvo fica marcado como "NÃO SALVO".

### Shell na mesa (`src/shell/`, `src/scenes/terminal.c`)

`ls`, `cd`, `pwd`, `tree`, `cat`, `mkdir`, `touch`, `rm [-r]`, `mv`, `edit` e `build` (também `cc`/`make`) trabalham sobre o projeto montado em `~/arena`. Os caminhos passam pelas mesmas regras da Worktree. Ao voltar para a Arena, as abas abertas recarregam o que o shell mudou.

Ao remover o arquivo principal com `rm bot.c`, o terminal guarda o projeto no histórico do próprio campo e mostra o número para `restore`. Se a gravação do histórico falhar, o arquivo fica no lugar. A recuperação substitui todo o projeto. A proteção automática dessa operação se aplica ao arquivo da raiz do projeto.

### Batalhas de colônias

**Arena ou Batalha?** A Arena é o treino: uma colônia só, contra o mapa, um campo por ideia. Ali nada se constrói e ninguém se cansa. A Batalha é o jogo inteiro: duas colônias no mesmo mapa espelhado, com obras, materiais, fôlego, oficina, rodadas e seis jeitos de vencer no modo livre. A conquista é feita de runs, e a liga, de batalhas do modo livre.

#### A run: programar durante a partida

No começo a batalha era ganha antes de começar: escrevia-se um programa e assistia-se. Um teste no próprio jogo mostrou isso, e a partida principal mudou. O que havia virou o **modo livre**.

- **Cinco rodadas** (`run.c`, `run_types.h`): de 40 em 40 turnos no mapa pequeno. Em cada virada o jogo para, e só segue quando o jogador manda.
- **Módulos** (`modules.c`): dez conjuntos de palavras da API. A colônia começa sem nenhum. Usar uma palavra de um módulo que falta é erro de compilação (`bot_locks`), e a mensagem diz de qual módulo ela é. Um módulo traz material, um arquivo e uma função que o jogo chama (`on_walls`, `on_atlas`...); sem código nela, nada acontece.
- **Tarefas** (`tasks.c`): nove tipos (sequência, peneira, cofre, relógio, encomenda, chuva de telhas, dupla, vigília e prova do módulo), com a regra sorteada. A prova (`task_proof.c`) pede o último módulo que a colônia pegou, usado em dois turnos que cumpram uma conta; fora deles, o uso zera a contagem. O aliado deixa esse módulo quieto até a prova acabar. Uma run salva antes dos nove tipos continua com os seis que tinha. O programa recebe os números das marcas, nunca a regra: ela só existe em palavras, na tela. Por isso nenhum programa pronto resolve a tarefa de uma run nova.
- **Cartas:** três; duas para quem não resolveu a última tarefa. A quarta opção são 10 bytes.
- **Código que cresce** (`run_tasks.c`, `run_modules.c`, `run_lib.c`): o que vem escrito em `tarefa.c` depende da dificuldade: lacunas no iniciante e no intermediário, só as palavras no avançado, nada no purista. Os arquivos da run são um projeto à parte (`run_files.c`); o que sai de uso vai para `guardados/` e volta quando serve de novo.
- **Ensaio** (`run_desk.c`): até 30 turnos numa cópia da partida; 3, 2, 1 ou nenhum por rodada.
- **A rival** (`run_rival.c`): escolhe cartas e escreve código pelas mesmas regras, alguns turnos depois da virada, conforme a dificuldade. Às vezes não entende a tarefa.
- **Aliado** (`coach` em `match.c`): uma das colônias do jogo dirige metade dos ratos. Escreve a economia e os módulos que a colônia tem, e não recebe a tarefa. A exceção é a chuva de telhas, de que ela tira os próprios ratos: sem isso a tarefa era impossível com aliado (0 de 31 nas medições; agora 14 de 31, contra 15 de 32 sem aliado). A vitória não entra no recorde. Na conquista não há aliado.
- **Duas línguas, um código** (`run_text.*`): os comentários dos arquivos saem na língua do jogo. Trocar de língua no meio da rodada não mexe no que você escreveu.
- **Run guardada** (`match_save.c`, `run_keep.c`): ficam no save as decisões de cada turno. Na versão 5, a retomada confere o checksum do texto, reproduz as decisões e compara o turno, o resultado e campos do mundo antes de restaurar as memórias.
- **Fim:** o ninho que cair ou, no turno final, o valor, com 10 pontos por selo. Monumento e conhecimento não encerram uma run.

`build/runs` mede se vale a pena programar durante a partida. Três jogadores: o exemplo, sem mexer; um que escreve uma vez, antes da primeira rodada; e um que resolve cada tarefa e usa cada módulo. Vitórias em 8 runs por caso, 12 × 12, em campo, contra Distraída, Coletora, Muralha e Enxame:

| Programa | iniciante | intermediário | avançado | purista |
| --- | --- | --- | --- | --- |
| exemplo, sem mexer | 50 25 62 50% | 12 0 0 12% | 0 0 0 0% | 0 0 0 0% |
| escreve uma vez | 75 75 87 62% | 25 37 12 25% | 0 25 0 0% | 0 0 0 0% |
| adapta a cada rodada | 100 100 87 100% | 100 87 100 50% | 87 75 87 37% | 62 62 62 12% |

Na conquista (`build/runs sectors`, 4 runs por setor), escrever uma vez não toma nenhum setor na primeira tentativa no intermediário nem no avançado. Adaptar toma entre 25% e 100% conforme o setor no intermediário, e entre 0% e 100% no avançado, em que a Despensa é o mais duro. São poucas partidas por caso, e o jogador que adapta é um programa que sempre acerta a regra: gente erra, e ainda não houve teste com gente.

Na mesa, `batalha`; na Arena, B. As regras completas, com preços e chamadas, estão no F4.

- **Mapas** (`mapgen.c`): 12, 32 ou 64 células de lado, em campo, cavernas ou ruínas, a partir de uma seed. Uma metade é a outra girada; um mapa em que algo não pode ser alcançado é descartado.
- **Regras** (`colony.c`): quatorze instalações, oito classes de ratos, quatro pesquisas, produção e manutenção. Tudo é pedido pelo programa: `build`, `repair`, `reinforce`, `salvage`, `dig`, `recruit`, `research`, `craft`, `adopt`, `equip`, `hand`. A estalagem cura, abriga mais ratos e protege do frio; a tubulação entrega de longe, cobra 1 byte e para inteira se um cano quebra.
- **Falhas** (`faults.c`): com a opção ligada, memória corrompida, vazamento e laço infinito viram problemas no mapa, para os dois lados. Nunca nos campos de lição nem na RatStudio.
- **Rivais** (`rivals.c`): dez projetos em C na mesma RatVM, com a mesma API, o mesmo orçamento e a mesma névoa. Um deles erra de propósito. Quem vence recebe o código.
- **Mapa na tela:** câmera, zoom, minimapa, tela inteira e visões de ameaças, de vida e obras, e do que o código vê.
- **Relatório:** as duas colônias lado a lado e a partida anterior.
- **Ofícios** (`classes.c`): cada classe faz algo que nenhuma outra faz, e um operário pode aprender um ofício (`train`) ao lado do ninho.
- **Pensar custa** (`thinking.c`): quem gastou menos passos age primeiro quando dois querem a mesma coisa; quem pensa muito por vários turnos esquenta e perde um. Só nas batalhas.
- **Replay** (`rewind.*`, `chronicle.*`): H. O jogo guarda um ponto a cada 20 turnos e roda de novo os programas a partir dele, com o código que cada lado tinha ali; por isso o F3 mostra linhas e variáveis do passado. A crônica desenha a curva das duas colônias, marca os momentos importantes, acha o turno da virada e diz o que mais pesou em cada rodada. R retoma a rodada com o código de agora.
- **Conquista** (`core/conquest.*`): oito setores em fila, cada um uma run. A colônia leva adiante pesquisas e parte dos bytes; as rivais também começam com vantagem, que perde um quarto a cada derrota do jogador ali (menos no purista).
- **Aliado:** dois programas na mesma colônia, ratos alternados, mural em comum.
- **Partida autônoma** (`session_sealed`, `director.*`): as regras do modo livre, com o programa lacrado do primeiro turno ao último. F5 só confere o que está no editor, e a mudança vale na próxima; a rodada não pode ser retomada. A tela segue o rato mais perto do acontecimento de maior peso do turno, por alguns turnos, e diz se o programa tem função para ele; Tab a faz esperar. Tem contagem própria de partidas e vitórias.
- **Avisos** (`deliver_news` em `bot.c`, `reactions.*`): `on_rat_lost`, `on_work_lost`, `on_nest_hit`, `on_hungry` e `on_enemy_spell` chegam à colônia no turno seguinte, depois de `on_round_started` e antes de `on_colony_turn`, nas batalhas e nas runs, para os dois lados. Com aliado, cada programa dirige a colônia em turnos alternados e ouve os avisos dos dois. O jogo conta quantas vezes cada aviso foi ouvido ou não tinha função; aparece em F3, Eventos, avisos. A contagem continua numa run retomada do save.
- **Liga** (`core/league.*`): o programa atual contra todos os adversários, no mesmo mapa (L), ou contra as versões anteriores do próprio projeto (V). Cada batalha guarda o código que lutou, até dez.
- **Bancada** (`core/bench.*`, `bench_view.*`): C, no modo livre. O programa de agora contra o inicial, o campeão ou uma versão, em 8 a 64 mapas seguidos a partir da seed, com o mesmo rival e os mesmos deslizes. As partidas são as mesmas que se jogam na tela (`battle_start` serve às duas). Compara aos pares, mapa por mapa, com o teste do sinal: só diz que um é melhor se a sorte explicaria a diferença em até 5 de 100 comparações. Mostra a vantagem turno a turno e onde os placares se separam; Enter joga no mapa escolhido. 
- **Bancada da run** (`core/run_script.*`): C, no modo run ou na conquista. Cada run terminada fica no save (`run-ultima.dat`, e a de antes em `run-anterior.dat`) com o código em vigor a cada turno e os módulos escolhidos. A bancada a repete em outros mapas do mesmo tamanho, contra o mesmo rival, e compara com a run anterior ou com o código da rodada 1 levado até o fim. Em cada mapa as rodadas pedem as mesmas tarefas e oferecem os mesmos módulos; mudam o terreno, o lugar das marcas e os números. No mapa original o placar é o da própria run. Quando a rodada anterior ficou sem solução naquele mapa e o módulo não veio entre as cartas, a run fica com os bytes, e o código que dependia dele tem as ações recusadas. Enter não começa uma partida dali: uma run sorteia as próprias cartas. Runs em que alguém dirigiu um rato à mão não são guardadas.
- **Últimas partidas** (`core/matches.*`, arquivo `partidas.dat` do save): as 40 mais recentes, com placar, turnos perdidos, custo e versão do código; aparecem em F3, Analytics. Numa run a versão fica vazia, porque foram várias.
- **Adversários de gente:** o código de outro save deste computador, ou um arquivo recebido (`export`, `import`, `desafiar`).

#### Peças no chão

`gear.c` cuida do que se veste e do que está no chão; `crafts.c`, do que a oficina faz.

- **De onde vêm:** pares espelhados no mapa desde o começo (2 no 12 × 12, 4 no 32, 8 no 64), em cantos a pelo menos um terço do mapa de distância dos dois ninhos; mais um par a cada rodada (dois no 64); o que vestia quem morreu; e um em cada quatro insetos derrubados. O sorteio tem um gerador próprio, tirado da seed: os mapas de antes não mudaram.
- **O que são:** as cinco da oficina e três que a oficina comum não fabrica: ventoinha (perde mais calor), cantil (mais fôlego) e caderno (mais lugares em `remember`). Todas as oito podem ser achadas no mapa ou cair de quem morre, mesmo fora do modo livre; o caderno também sai de receita híbrida com o núcleo de um corruptor, onde as regras de campo valem. As três fora da oficina tomam um lugar da carga, o que não custa nada a quem não carrega. O grau vai de 0 a 3; metade sai comum e uma em vinte sai a melhor.
- **Quem pega:** o rato parado em cima pergunta a `int on_item(int item, int grade)` a nota da peça e a da que veste, e fica com a maior. Não gasta o turno. Sem a função, vale `gear_suits`, uma tabela por classe. A resposta entra no `TurnInput`, então o replay não precisa dos programas.
- **Névoa:** cada colônia só sabe do que viu. `finds()` e `find_x/y/item/grade(i)` listam o que ela acredita que está no chão, do mais perto do ninho ao mais longe; uma peça levada pela rival fica na lista até alguém olhar de novo.
- **Distribuir:** `hand(dir)` entrega a peça ao ninho ou à oficina, ou troca com um dos nossos. `equip(dir, PEÇA)` veste a melhor do ninho. Nas runs, essas palavras são de todos desde o começo; a oficina libera o que fabrica.
- **Na tela:** `¤` no mapa, com o grau; o nome e o efeito no painel da célula; a aba Inventário do RatMonitor, com o que está no chão, no ninho e em cada rato.

Medido em `build/runs`, com quem resolve as tarefas, 10 runs por rival: no 12 × 12, desviar até as peças rende perto de 20 pontos a mais do que pegar só as do caminho; no 32 e no 64, empata. As rivais do modo livre só desviam até 3 passos, porque com mais do que isso perdiam a colheita do começo.

#### Materiais, fôlego, oficina e vocações

Nenhuma ação é de graça, e cada coisa que se ganha tira outra. Tudo isto só existe nas batalhas.

- **Materiais** (`materials.c`): além dos bytes, madeira (bosques, que crescem de novo se não forem raspados), pedra (`dig` nas paredes, o que também abre caminho para o rival) e sucata (montes, ratos rivais caídos e obras destruídas). Um rato leva um material por vez, e a pedra pesa o dobro. Cada obra pede a sua mistura; `salvage` devolve metade.
- **Fôlego** (`effort.c`): andar, colher, cavar, construir e atacar gastam. Sem fôlego, a ação é recusada e o rato descansa. Estalagem, cozinha e clínica são três casas com usos diferentes: descanso, refeição por 1 byte, cura e cabeça fria.
- **Tropas novas:** o atirador acerta a três casas em linha reta e cai fácil; o pedreiro derruba uma parede por turno.
- **Oficina** (`crafts.c`): `craft` põe na bancada uma mochila, lâmina, couraça, botas ou lanterna. Sem código, a peça sai comum. Se o projeto tiver `on_craft(int *piece, int n)`, o jogo entrega as partes fora de ordem, e ordená-las deixa a peça fina. A pilha vem misturada, quase pronta, ao contrário ou com poucos tamanhos, com 20, 32 ou 48 partes, e cada 500 passos somam um turno: por isso nenhuma ordenação é a melhor sempre. O manual traz os passos medidos de oito delas.
- **Arquivo** (`archive.c`): memória que dura entre turnos, pedida com `grab(n)` e devolvida com `release(i)`. O que fica preso sem uso entra na manutenção.
- **Vocações** (`vocations.c`): até o turno 15, `adopt` escolhe uma de cinco, sem volta. Cada uma dá uma vantagem e cobra outra.
- **Seis vitórias no modo livre** (`victory.c`): força (derrubar o ninho), monumento (erguer um e mantê-lo de pé por 30 turnos, à vista do rival), conhecimento (as quatro pesquisas e peças finas de três tipos), economia, território ou valor, quando o tempo acaba. Veja [os limiares, os componentes e a RatVM](FRONTIER.md).
- **Explicado no jogo:** a tabela que `api_words.c` monta a partir de `words_*.c`, um arquivo por assunto, guarda nome, assinatura, cor, ajuda, cartão, onde a palavra é usada (`WordUse`) e o módulo de que ela vem; com o cursor sobre qualquer uma, o painel do editor diz o que ela faz e o preço de agora (`word_help.c`; testes cobrem todas). O cartão mostra `Onde:` quando a palavra não vale em toda partida (só com regras de colônia, ou só numa run) e `Módulo:` para as palavras de módulo; os exemplos das fichas são compilados pelos testes. Dentro dos parênteses de uma chamada, o painel da Arena e a linha da RatStudio mostram a assinatura e os argumentos enquanto se digita (`complete_call_at`, `complete_signature`); na RatStudio, a função pedida pela missão (`Mission.function`) fica destacada em âmbar e também aparece nas sugestões (`complete_words_goal`), e o F4 monta o catálogo e as fichas da mesma tabela. Digitar `on_` oferece as funções que o jogo chama, já com os parâmetros. Quando o cursor está numa palavra da API que a modalidade não tem, a linha de mensagem diz por quê (`word_notice` em `word_help.c`): na RatStudio só existem `ler()`, a biblioteca C e o que a missão define; na Arena, as palavras de um módulo que a run ainda não pegou ficam de fora até ele ser escolhido (`session_locks`). O manual tem sete páginas novas, e o F4 foi reescrito.

#### Rodadas: o mapa muda o código, e o código muda o mapa

- **Rodadas** (`rounds.c`): de tantos em tantos turnos (conforme o mapa e a linha Rodadas da tela da batalha) sai um evento: calmaria, desabamento, passagens, fartura, seca, apagão, interferência, frio, praga ou feira. Em toda virada algumas paredes também mudam. Tudo vale para uma célula e para a espelhada, e nenhum caminho se fecha.
- **O editor da rodada** (`round_words.c`, `round_view.c`): o jogo para quando a rodada vira. Ao lado do código ficam o evento, uma ideia de estrutura ou padrão que ajuda nele, a média de passos por rato, a carga e os feitiços. Fora isso a batalha corre sozinha, e só um erro no programa a interrompe; as teclas 1 a 6 ligam outros motivos. As palavras que a rodada derrubou ficam em vermelho, as que ela favorece em âmbar, e F6 leva à primeira linha afetada do projeto.
- **Feitiços** (`spells.c`): cinco formações de ratos, em qualquer rotação. Cada uma ajuda numa coisa e atrapalha em outra, custa carga, e fica 2 mais cara a cada vez. Os dois lados veem o que o outro lançou (`rival_spell`).
- **Estruturas como estratégia:** houve uma versão com contratos, perguntas que pagavam por pilha, fila ou heap. Pareciam uma prova no meio da batalha e saíram. Agora a estrutura se paga pelo mapa: uma busca com fila acha caminho quando a interferência derruba `route()`, uma tabela no mural lembra dos lugares no apagão, e menos passos viram carga. Ensinar ficou com a trilha.
- **Carga e repertório:** a cada 8 turnos, uma média abaixo de 350 passos por rato rende 1 de carga, e abaixo de 200, 2. Fazer algo pela primeira vez rende mais 1. Cada coisa nova também vale 1 ponto.
- **As rivais reagem pelas mesmas regras:** `rodada.c` escolhe a obra conforme o evento, e `spell_plan` responde ao seu feitiço.

#### Dificuldade

Iniciante, intermediário, avançado e purista (`src/battle/difficulty.c`) valem para a Arena e para a RatStudio e ficam no save. O programa da rival é o mesmo em todas; muda quantas ordens saem erradas (25%, 5%, 2%, 0) quantas vezes o código novo dela não compila na virada da rodada, e quantos turnos ela leva para perceber a virada (10, 6, 3, 0). Muda também quantas retomadas de rodada valem por batalha (3, 1, 0, 0). Os erros são sorteados da seed e gravados no replay. No iniciante, o jogador também começa com 8 bytes a mais e vê o próximo evento sem radar, e a vitória não vale recorde. Na RatStudio muda a ajuda: da dica um degrau mais cedo até só o contraexemplo.

#### Equilíbrio medido

Na primeira rodada de validação, no conjunto pareado de 1.024 partidas, 970 chegaram ao limite antes da atualização e 635 depois. O p95 caiu de 300 para 237 turnos, mas a mediana continuou em 150. A média de passos por rato-turno subiu de 390,31 para 460,05. Consulte o [protocolo e as limitações](FRONTIER.md#campeonatos).

#### Referência histórica anterior ao ecossistema

O mesmo programa dos dois lados deve vencer metade das vezes. A primeira medição mostrou cerca de 75% para o canto de cima nos mapas 32 × 32. A causa eram empates resolvidos na ordem de varredura e rivais que exploravam como se nascessem sempre no mesmo canto. Depois de espelhar os empates, cada canto vence entre 40% e 62%, conforme a rival e o terreno, em 120 a 400 partidas por caso. `test_fair_ties` cobre as rotas.

`tools/balance.c` joga sem tela e conta quem vence: o exemplo como vem, quatro programas em `tools/players/`, cada um com um plano, e os das rivais. Vitórias em 24 partidas por caso, em campo, contra Distraída, Coletora, Muralha e Enxame, nesta ordem:

| Programa | iniciante, 12 | intermediário, 12 | purista, 12 | intermediário, 32 | purista, 32 |
| --- | --- | --- | --- | --- | --- |
| exemplo, sem mexer | 95 66 75 95% | 37 41 29 33% | 37 29 29 16% | 0 0 0 0% | 0 0 0 0% |
| aprendiz (colhe, constrói pouco) | 100 100 100 87% | 91 75 79 70% | 79 83 75 50% | 100 79 58 20% | 100 83 54 25% |
| construtora (valor) | 100 95 100 91% | 79 83 66 54% | 75 58 75 58% | 95 91 62 29% | 95 62 70 16% |
| escultora (monumento) | 95 100 100 100% | 83 66 83 50% | 70 50 66 70% | 95 62 79 70% | 95 79 75 54% |
| sábia (conhecimento) | 100 87 100 95% | 83 54 75 45% | 79 45 75 58% | 95 91 91 50% | 95 83 87 41% |

A tabela acima descreve somente a versão anterior. O exemplo só ganha no mapa pequeno. O Enxame é a rival mais dura em 32 × 32: quem só constrói perde para ele quatro em cada cinco vezes. São programas escritos por quem fez o jogo, não por jogadores.

Estes números são do modo livre. Os da run e da conquista estão na seção da run.

**Guardar vale metade.** No fim contam o preço do que está de pé e metade dos bytes no ninho. Antes contavam todos, e o programa de exemplo, que só colhe, vencia cerca de 90% das batalhas de 12 × 12 no intermediário.

O ritmo das rodadas foi escolhido por simulação, não por gente jogando. Ninguém de fora jogou a conquista ainda.

### Ferramentas do programador

- **Testes** (`bot_tests.c`): funções `void test_*(void)` em `tests/` rodam numa sala de 12 × 12 com `put_tile`, `put_rat`, `asked`, `play_turn`, `expect` e `expect_equal`. Ctrl+R no F2, ou `test` na mesa.
- **Paradas** (`breaks.c`): Ctrl+B marca uma linha; a partida para no fim do turno em que ela rodar, com as variáveis daquele momento. No modo semiautomático, as teclas 1 a 6 escolhem em que acontecimentos parar.
- **RatMonitor** (`monitor.*`, uma aba por arquivo: `troops_view.c`, `stores_view.c`, `economy_view.c`, `tactics_view.c`, `profiler_view.c`, `events_view.c` e `told_view.c`, `waste_view.c`, `ranking_view.c`; barras em `graph.*`): F3. Cada aba faz uma pergunta e leva a outro lugar: o evento ao turno no replay, a função e a perda à linha do código, o ranking ao rato. Na aba Tropas, a memória do rato seguido e o mural compartilhado aparecem juntos, e o que mudou no turno fica em âmbar. Abaixo deles ficam a última leitura e a última escrita do turno, na memória do rato e no mural, com o número do rato que fez cada uma (`MemoryAccess` em `BotReport`). Shift+W vigia a região de memória que o turno tocou, e Shift+X limpa as vigias: se a região for acessada de novo, a partida para no fim do turno e diz qual.
  - Os números por turno e por rato vêm de `ledger.*`, um livro-caixa alimentado depois de cada turno só com o estado da arena, as entradas e o registro de eventos. Ele se refaz inteiro a partir das entradas da partida, então retomar uma rodada ou uma run guardada dá os mesmos números; um teste compara os dois campo a campo.
  - "Ativo" é a parte dos turnos em que o rato andou, carregou, trabalhou ou lutou, e a regra aceitou. É uma medida de uso, não de mérito: por isso o ranking tem quatro ordens, mostra o ofício, e deixa no fim quem tem menos de 10 turnos.
  - Da rival aparece só o que está à vista agora (`visible`), e os eventos que a colônia percebeu. No fim da batalha, tudo.
  - Numa partida retomada, tudo isso continua lá: o save guarda cada versão do código que jogou, e ao voltar o jogo refaz a partida com elas (`rewind_relive`, menos de um segundo no maior mapa). Se o resultado não bate com o salvo, nada é inventado: a tela diz que falta o código da época.
- **Custo por função** (`profile.c`): aba 5 do F3, ou P. Passos, chamadas e alocações de heap por função, e a linha mais cara de cada uma. F filtra entre todas, as que alocam e as mais caras.
- **Ações perdidas** (`waste.*`, `waste_text.c`, `waste_view.*`): aba 7 do F3, ou A. Depois de cada turno, `waste_note` dá um motivo a cada ação recusada ou bloqueada, e separa os encontros pelo que o rato da frente fazia: parado, trabalhando, também na fila, inimigo. A soma fecha com `refused + blocked` de `ColonyStats`, e um teste confere isso a cada turno de quatro runs inteiras. Ir e voltar, não pedir nada, chegar a um depósito esgotado e falhar contam à parte (`*`).
  - Um lugar é motivo + arquivo + função + texto da linha, não o número: assim ele continua o mesmo quando a linha muda de posição entre dois builds. O registro vai com a run guardada; retomar uma rodada corta o que veio depois.
  - O que não é medido: o motivo de um pedido ruim. A tela mostra as variáveis daquela hora e faz uma pergunta; a causa no raciocínio é trabalho de quem escreveu. Ações de um aliado e de ensaios à mão aparecem como "fora do seu código".
  - **Primeiro caso.** Uma run vencida por 229 a 183 perdeu 913 de 2285 turnos (39%). Parecia aperto; a maior causa (331, 36%) era um `gather` do código inicial: seis ratos com um pouco de madeira pediam migalhas turno após turno. O `bot.c` que o jogo entrega ganhou um TODO que pergunta por esse rato. Com uma condição corrigida, a mesma run na mesma seed perdeu 720 de 2426 (29%) e terminou 249 a 189: o motivo sumiu da lista, e o que sobrou é fila e disputa de célula.
- **Vigia no passo a passo** (`troops_view.c`): em F3, aba Tropas, `W` percorre as variáveis vivas do passo e `N` salta para o próximo passo em que a vigiada muda de valor; a linha mostra o nome e o valor.
- **Versões** (`core/history.*`): `commit`, `log`, `diff` e `restore`, com até 20 versões por projeto.

## A progressão do setor 7

O mapa foi desenhado e verificado por simulação, e o teste `test_determinism` garante que continua assim:

| Programa | Resultado com a seed 7 |
| --- | --- |
| O exemplo como vem | 0 bytes. Com a carga cheia, os ratos insistem em `gather` e a ação é recusada (o log diz a linha 55). |
| Exemplo + o TODO (voltar ao ninho e `drop`) | vence com 12 bytes no turno 31, só com os depósitos a céu aberto, em qualquer das 24 seeds testadas |
| + um desvio com memória (uma de várias saídas) | vence no turno 32 |

Até a beta 4 a meta era 15 bytes, e o último byte exigia contornar paredes: isso só é ensinado depois, em `desvio`, `fio` e `busca`. A meta agora é o que a trilha já ensinou, e contornar paredes é uma escolha.

Os problemas aparecem na ordem planejada: carga cheia (condicionais, funções), ratos disputando célula e depósito (prioridade, coordenação), paredes (estado, memória, heurística de desvio e, com vetores, BFS), custo de varrer o mapa a cada turno (o F3 mostra cerca de 900 passos por rato; lembrar um alvo custa quase nada) e insetos a partir do turno 45 (eventos).

Dois ajustes vieram dessa simulação:

1. A regra "ninguém anda quando dois querem a mesma célula" travava dois ratos gulosos para sempre. Virou prioridade giratória: a disputa continua visível e explicada, mas não é eterna.
2. O exemplo passou a checar se a célula está livre (`free_cell`). Sem isso, a primeira correção do jogador entregava 3 bytes e travava numa troca de lugar.

## Segurança

- O código do jogador só roda na RatVM: sem arquivos, rede ou memória do hospedeiro, com nós, variáveis, pilha, saída e passos limitados. Também não lê o estado da Arena diretamente: tudo passa pela API, que respeita a névoa.
- As intenções são validadas pela engine antes de mudar o mundo. A simulação não depende do programa ter terminado bem.
- Caminhos são validados em toda entrada: editor, prompt da árvore, shell, `#include` e carga do arquivo salvo.
- Testes de determinismo, conflitos, névoa, isolamento de falhas por rato, persistência, recuperação de arquivo danificado e travessia de caminho (`../../etc/passwd`).

## O que falta, e por quê

| Item | Estado | Observação |
| --- | --- | --- |
| Replay em arquivo | sim | Ctrl+J exporta a partida terminada para `replay.txt` no save, e Ctrl+I a abre. |
| Breakpoint no meio do turno | parcial | A partida para no fim do turno; o passo a passo do F3 mostra até 150 passos dele. |
| C da RatVM | parcial | Faltam `long long` e o operador vírgula. Veja `docs/C17.md`. |
| Duas pessoas ao mesmo tempo | adiado | Hoje cada uma escreve no próprio save, ou manda um arquivo. Não há rede. |
| Padrões de projeto | parcial | Command, State, Observer e Strategy têm uma lição cada; com Template Method, estão também no manual e no código das rivais. O jogo não confere se o jogador os usa. |
| Reescrever sozinho pela rival | não | A rival troca de plano pelo programa que já tem; ela não escreve código novo durante a partida. |
| Fazenda e batalhas | adiado | Vencer batalhas não rende nada na fazenda da RatStudio. |
| Survival, Resource Wars, Optimization Trials | não | A liga e a conquista cobrem parte da ideia. |
| Layout dividido para telas grandes | sim | A grade vai de 100×30 a 144×48 com a janela, e os painéis têm divisórias que se arrastam. |
| Integração com *The Rats in the (seg)Fault* | não | Ver abaixo. |

## Rats ↔ RatOS: viabilidade de um núcleo compartilhado

Este repositório só tem o RatOS. Nada aqui toca *The Rats in the (seg)Fault*. Mesmo assim, a arquitetura foi feita para não fechar essa porta:

- `arena.c` é C17 sem dependências (nem RatVM, nem raylib) e recebe intenções, não código. Um jogo em C++ pode compilá-lo como biblioteca (`extern "C"`) e ter exatamente as mesmas regras, seeds e hashes.
- A API das tropas é uma tabela de funções do hospedeiro (`VmHostFunc`) separada da VM. Uma camada C++ (por exemplo, `class Rat { void move(Dir); }`) pode chamar as mesmas funções.
- O ponto difícil é executar C++ do jogador com segurança. Compilar e rodar nativo não é aceitável. As opções realistas são um interpretador (como a RatVM) ou compilar para WebAssembly e rodar num runtime com medição de passos. Isso precisa de um protótipo antes de qualquer decisão.
- Recomendação: manter `arena.c` como contrato compartilhado e validar com um teste de equivalência, em que o mesmo cenário, com a mesma seed e programas equivalentes nas duas linguagens, tem de produzir o mesmo `arena_hash` turno a turno. Só depois unificar.

## Próximos passos sugeridos

1. Playtest com alguém de fora, pendente desde a F1: a trilha, uma batalha e os três primeiros setores da conquista. É ele que diz se o ritmo das rodadas está certo.
2. Salvar o replay em arquivo, para mandar junto com o projeto.
3. Operador vírgula e `long long` na RatVM.
4. Protótipo de equivalência com *The Rats in the (seg)Fault*.

## Defesa de instalações nas novas batalhas livres

Procure **torre** em F9 para ver o programa completo. Em F1, confira a vida da obra visível. Em F3, compare o pedido com o evento registrado. O primeiro pedido de ação do rato conta.

| Operação | Efeito |
|---|---|
| `int integrity(int x, int y)` | Porcentagem de vida de uma obra visível. Retorna 0 se ausente ou oculta. Consulte `building_at` para distinguir os lados e `work_left` para o trabalho restante da sua obra. |
| `void attack(int dir)` | Ataca na direção indicada conforme a classe, por 2 de fôlego. Uma instalação destruída libera a casa e rende sucata à colônia atacante. A perda do ninho decide a batalha. |
| `void repair(int dir)` | Operário, engenheiro ou médico adjacente restaura até o máximo por 1 madeira e 1 de fôlego. Cura de unidades, limpeza de corrupção e simples redução de dívida não gastam madeira. |
| `void reinforce(int dir)` | Engenheiro adjacente gasta 1 pedra e 1 de fôlego para dar a uma obra aliada pronta e íntegra um quarto da vida máxima adicional, arredondado para cima. Não acumula. |
| `void build(int dir, int kind)` | Na casa livre, paga uma nova construção. Na obra em andamento, continua o trabalho. Na pronta, pede melhoria se disponível. Cada ação custa 1 de fôlego. |

A obra está crítica de 1 a 25%, danificada de 26 a 99%, íntegra a 100% e reforçada acima disso. A reserva absorve dano sem elevar a produção. Torres atacam com força reduzida, farms perdem colheitas e farms e estalagens podem abrigar menos unidades. Um ataque que fere a obra ou o reparador interrompe o reparo. O fôlego da tentativa é gasto, mas a madeira fica no estoque.

Runs e partidas de versões anteriores mantêm as regras originais. A mudança de formato afeta partidas novas e não cria uma nova etapa obrigatória da campanha.

## Ler o resultado da batalha

O símbolo [+], [X] ou [=] identifica vitória, derrota ou empate. A primeira linha traz o valor das duas colônias, a regra e o turno. O valor pode ser menor para quem venceu por outro objetivo. Em caso de objetivos simultâneos, o valor desempata. O histórico marca empates novos com =.

Obras inclui conclusões de melhorias. Reparos conta ações de reparo, inclusive de unidades. Reforços registra aplicações e Obras perdidas exclui o ninho. H abre o replay. Compare o destaque com o turno anterior e procure recusas em F3, aba 6. F9 traz o exercício em **Ler o resultado**.

Os engenheiros rivais verificam madeira e fôlego antes de reparar o ninho. Para manutenção adjacente, podem reparar fazenda, estalagem, torre ou monumento a até metade da vida, guardando uma madeira. Uma torre ou monumento a 100% pode receber reforço se houver inimigo avistado e mais de cinco pedras. A memória compartilhada limita essa manutenção a uma tentativa por turno.

## Custo de busca e manutenção

Uma chamada a `nearest_x` ou `nearest_y` determina as duas coordenadas. Ao pedir o mesmo tipo de terreno na mesma decisão, a segunda consulta reutiliza o resultado, inclusive quando o alvo está ausente. Cada chamada continua custando passos da RatVM. O resultado não passa de um rato para outro nem da colônia para a tropa. Na sala de testes, alterar o terreno, reposicionar o rato ou avançar o turno invalida a consulta.

Durante interferência, a busca local dos rivais consulta a memória do mapa em distâncias de 1 a 7. Em cada distância, percorre as colunas da esquerda para a direita e verifica a casa superior antes da inferior. Nas extremidades as duas casas coincidem. Só uma consulta é necessária.

No projeto atual dos rivais, a posição 4 da memória individual indica o primeiro turno em que o engenheiro pode voltar a reparar uma instalação. As posições 5 e 6 guardam a coluna acrescida de um e a linha do recurso. O mural 23 coordena a manutenção entre engenheiros. As posições 100 a 243 guardam a trilha até os dois ninhos (`trilha.c`), e a 24, o alvo do ataque a que ela se refere. Projetos antigos já copiados pelo jogador conservam seu código.

Para comparar um rival nas duas posições, rode `balance csv 3 64 1 1 tools/players 10 2 211 1 rival:7`. O último argumento seleciona a Engenheira, de índice 7. São 19 partidas e 20 participações, pois o confronto espelhado conta para os dois lados. Sem esse argumento, a matriz tem 100 partidas. Compare arquivos com as mesmas configurações usando `python3 -B tools/compare.py antes.csv depois.csv`.

### Reserva em mapas grandes

Em mapas com largura acima de 32, os rivais consultam `stored()` antes de planejar gastos. Abaixo de quatro unidades, suspendem pedidos de materiais, novos canteiros, fabricação, pesquisa e recrutamento. Uma obra já iniciada ainda pode avançar. A fazenda pode consumir a reserva ao abrir um canteiro. A reserva é uma decisão do programa e não altera os preços nem a regra de fome.

Depois da fazenda e da torre, a Engenheira pode priorizar o monumento até o turno 60 inclusive, com pelo menos nove unidades no estoque. Ainda precisa reunir os materiais e pagar pela construção. Para investigar uma derrota, compare a primeira indicação de `rival_monument()` com o estoque e a distância das entregas no replay. No RatMonitor, use Ctrl+B na linha da decisão para marcar ou remover uma parada.
