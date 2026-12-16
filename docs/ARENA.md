# Rats: Arena e Rat Worktree

Estado em 16/12/2026. Este documento registra o que foi construído, como as peças se encaixam, o que ficou de fora e por quê.

## Em uma frase

Na mesa, `arena` abre o setor 7: três ratos, migalhas espalhadas, paredes e insetos. O jogador não move os ratos. Ele escreve o programa que cada rato roda a cada turno, compila com F5, roda turnos, lê no F3 o que cada rato decidiu e por quê, e melhora o código.

## O que existe

### RatVM v1 (`src/vm/`)

A VM ganhou o que a Arena precisava, e nada além disso:

- Funções `int` e `void` com até 6 parâmetros `int`, protótipos, recursão com pilha limitada (48 chamadas, 2048 slots).
- Projetos com vários arquivos: cada `.c` é uma unidade de tradução. `#include "x.h"` cola um cabeçalho do projeto: procura ao lado do arquivo, depois em `include/`, depois na raiz. `#include <...>` e guardas de inclusão continuam aceitos.
- Ligação no estilo do `ld`: `referência indefinida para 'f'` e `múltipla definição de 'f'; a primeira está em a.c:1`. Os diagnósticos levam o nome do arquivo.
- API do hospedeiro: o jogo registra funções e constantes nomeadas, e uma função do hospedeiro pode parar o programa com um erro na linha da chamada (`vm_host_fail`).
- `vm_compile` + `vm_call`: compila uma vez e chama uma função com orçamento de passos. `vm_run` mantém o comportamento antigo, e as missões da RatStudio não mudaram.
- Correção: antes, um programa com muitas declarações em blocos separados podia passar do limite de slots e escrever fora do vetor. Agora o compilador recusa.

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
- Para cada rato, a cada turno: primeiro os eventos do turno anterior (`on_enemy_detected`, `on_resource_depleted`, `on_unit_damaged`, `on_route_blocked`, `on_inventory_full`), depois `on_turn_started`. Depois de resolvido o turno vem `on_turn_ended`, onde ações são ignoradas.
- Vale a primeira ação de cada rato no turno. As outras são contadas, com a linha da primeira ignorada.
- Memória persistente controlada pela engine: `remember`/`recall`, 8 inteiros por rato.
- Orçamento de 6000 passos por rato por turno. Um laço infinito ou uma divisão por zero param só aquele rato naquele turno, e o erro aparece com arquivo e linha.
- API completa no F4 e em `bot.h`.

### A interface (`src/scenes/arena/`)

| Tecla | Espaço | O que mostra |
| --- | --- | --- |
| F1 | Operações | tabuleiro com coordenadas e três visões (mapa, "o que o código vê", bytes), inspetor de célula, tabela da colônia, acontecimentos com causa, controle de turnos |
| F2 | Worktree | árvore de arquivos, até 4 abas, editor com destaque de sintaxe, busca, compilação com diagnósticos, F6 vai ao erro |
| F3 | Diagnóstico | por rato: chamadas, passos, intenção, ações ignoradas, erro, memória e saída do `printf`; esta partida contra a anterior; histórico de turnos com sinais |
| F4 | Documentação | ciclo do turno, API, ações, memória, eventos, regras, Worktree, limites, e o problema do caminho reto, sem dar a solução |

- Trocar de espaço não perde nada: arquivo, cursor, posição no tabuleiro e partida em andamento vivem no mesmo estado. A partida continua rodando com o editor aberto.
- Autonomia: manual (Espaço resolve um turno), semiautomático (para em mordida, inimigo, erro ou fim) e autônomo (vai até o fim). Velocidade de 1 a 20 turnos/s, R reinicia com a mesma seed e N troca a seed.
- O log do operador só mostra o que a colônia poderia saber.
- O editor da RatStudio virou um componente compartilhado (`editor_view`), com destaque de sintaxe nas duas telas.

### Campos, ensaio e turno animado

- `fields.*` descreve os campos como dados: mapa, objetivo, dica e programa inicial. Há três tipos de objetivo: guardar bytes, chegar à marca `><` e derrubar insetos. Cada campo tem seu próprio projeto (`arena-<id>.wt`); o setor 7 continua em `arena.wt`.
- `core/trail.*` intercala esses campos com as missões. Só uma vitória do programa conta; o ensaio não.
- Nos campos de lição, compilar recomeça a partida. No setor 7, a build nova entra com a partida em andamento.
- O ensaio usa `match_play_by_hand`: as mesmas regras, com a intenção vinda do teclado para um rato.
- `board.*` desenha o tabuleiro, o objetivo e a lente de código, para F1 e F2. O turno aparece em três fases, na ordem das regras; com `--reduce-motion`, só o resultado.
- A RatVM anota as linhas executadas (`VmCoverage`). O editor só as acende enquanto o texto é igual ao que foi compilado.
- Ela também conta as voltas de cada laço (`×7` no fim da linha) e entrega as variáveis vivas quando o rato pede a ação (`vm_host_memory`), que aparecem na lente e no F3.
- Um turno nunca roda uma versão antiga do projeto: `BotProgram.revision` identifica as fontes da build, e o que não pôde ser salvo fica marcado como "NÃO SALVO".

### Shell na mesa (`src/shell/`, `src/scenes/terminal.c`)

`ls`, `cd`, `pwd`, `tree`, `cat`, `mkdir`, `touch`, `rm [-r]`, `mv`, `edit` e `build` (também `cc`/`make`) trabalham sobre o projeto montado em `~/arena`. Os caminhos passam pelas mesmas regras da Worktree. Ao voltar para a Arena, as abas abertas recarregam o que o shell mudou.

## A progressão do setor 7

O mapa foi desenhado e verificado por simulação, e o teste `test_determinism` garante que continua assim:

| Programa | Resultado com a seed 7 |
| --- | --- |
| O exemplo como vem | 0 bytes. Com a carga cheia, os ratos insistem em `gather` e a ação é recusada (o log diz a linha 55). |
| Exemplo + o TODO (voltar ao ninho e `drop`) | 12 de 15. Os depósitos a céu aberto acabam, e os outros ficam atrás de paredes que o passo reto não contorna. |
| + um desvio com memória (uma de várias saídas) | vence no turno 46 |

Os problemas aparecem na ordem planejada: carga cheia (condicionais, funções), ratos disputando célula e depósito (prioridade, coordenação), paredes (estado, memória, heurística de desvio e, com vetores, BFS), custo de varrer o mapa a cada turno (o F3 mostra cerca de 900 passos por rato; lembrar um alvo custa quase nada) e insetos a partir do turno 45 (eventos).

Dois ajustes vieram dessa simulação:

1. A regra "ninguém anda quando dois querem a mesma célula" travava dois ratos gulosos para sempre. Virou prioridade giratória: a disputa continua visível e explicada, mas não é eterna.
2. O exemplo passou a checar se a célula está livre (`free_cell`). Sem isso, a primeira correção do jogador entregava 3 bytes e travava numa troca de lugar.

## Segurança

- O código do jogador só roda na RatVM: sem arquivos, rede ou memória do hospedeiro, com nós, variáveis, pilha, saída e passos limitados. Também não lê o estado da Arena diretamente: tudo passa pela API, que respeita a névoa.
- As intenções são validadas pela engine antes de mudar o mundo. A simulação não depende do programa ter terminado bem.
- Caminhos são validados em toda entrada: editor, prompt da árvore, shell, `#include` e carga do arquivo salvo.
- Testes de determinismo, conflitos, névoa, isolamento de falhas por rato, persistência, recuperação de arquivo danificado e travessia de caminho (`../../etc/passwd`).

## O que não foi feito, e por quê

| Item | Estado | Observação |
| --- | --- | --- |
| Vetores, ponteiros, heap | sim | Chegaram com a RatVM v2. Ainda não medimos se uma BFS no mapa inteiro cabe no orçamento de passos; o setor 7 é vencido com heurísticas. |
| Structs, globais, `char` | não | Próximos na F4 do roadmap. |
| Classes de tropas | não | Só trabalhadores. O `Unit` já tem os campos por unidade; falta o tipo e as regras. |
| Estratégias adversárias | mínimo | Os insetos seguem um instinto determinístico simples. |
| Replay em arquivo | parcial | A partida é reproduzível (seed + build), e o F3 compara com a anterior, mas não há arquivo de replay nem navegação turno a turno. |
| Passo a passo por rato | sim | F3, com PgUp e PgDn: linha e variáveis de cada passo do último turno, até 150. |
| Breakpoints | não | |
| Histórico e snapshots da Worktree | não | Só o `.bak`. `wt_serialize` já é o formato para snapshots, exportação e importação. |
| Testes automatizados do jogador (`tests/`) | não | A pasta é reservada e fica fora da build. Falta o executor. |
| Mapas procedurais, outros modos (Survival, Resource Wars, Code vs Code, Optimization Trials) | não | O núcleo já recebe intenções de qualquer origem: Code vs Code é dar o lado dos insetos a outro `BotProgram`. |
| Profiling detalhado | parcial | Passos por rato e por turno; sem perfil por função. |
| Layout dividido para telas grandes | não | A grade é fixa em 100×30. |

## Rats ↔ RatOS: viabilidade de um núcleo compartilhado

Este repositório só tem o RatOS. Nada aqui toca *The Rats in the (seg)Fault*. Mesmo assim, a arquitetura foi feita para não fechar essa porta:

- `arena.c` é C17 sem dependências (nem RatVM, nem raylib) e recebe intenções, não código. Um jogo em C++ pode compilá-lo como biblioteca (`extern "C"`) e ter exatamente as mesmas regras, seeds e hashes.
- A API das tropas é uma tabela de funções do hospedeiro (`VmHostFunc`) separada da VM. Uma camada C++ (por exemplo, `class Rat { void move(Dir); }`) pode chamar as mesmas funções.
- O ponto difícil é executar C++ do jogador com segurança. Compilar e rodar nativo não é aceitável. As opções realistas são um interpretador (como a RatVM) ou compilar para WebAssembly e rodar num runtime com medição de passos. Isso precisa de um protótipo antes de qualquer decisão.
- Recomendação: manter `arena.c` como contrato compartilhado e validar com um teste de equivalência, em que o mesmo cenário, com a mesma seed e programas equivalentes nas duas linguagens, tem de produzir o mesmo `arena_hash` turno a turno. Só depois unificar.

## Próximos passos sugeridos

1. **P1 imediato**: replay navegável (guardar as intenções de cada turno; voltar e avançar no F1) e a comparação antes/depois turno a turno.
2. Breakpoints, sobre o passo a passo por rato que já existe no F3.
3. Uma segunda classe (explorador: visão maior, sem carga) e um segundo setor que exija dividir tarefas por `my_id()`.
4. Snapshots da Worktree (`wt_serialize` com data) e restauração pelo F2.
5. Executor de `tests/`: funções `int test_*(void)` chamadas com uma Arena de teste.
6. Com os vetores da RatVM v2: medir uma BFS dentro do orçamento e criar um setor que só se vence bem com ela.
7. Playtest com alguém de fora, ainda pendente desde a F1, agora com a Arena.
