# Rat Memories

*Cada byte conta uma história.*

Rat Memories é um módulo à parte dentro do RatOS, dedicado ao gerenciamento de memória em C. Digite `memorias` no terminal da mesa. Nada nele depende da campanha, e nada fica trancado.

O jogador não deve sair dali achando que `malloc` é ruim, ou que um alocador especial é sempre melhor. Deve saber quando, como e por que escolher cada estratégia. Por isso todo exercício termina com o texto "Quando escolher".

## Os capítulos

São 111 exercícios em 16 capítulos.

| Capítulo | Conteúdo | Exercícios |
| --- | --- | --- |
| 01 First Bytes | bytes, `sizeof`, ordem dos bytes, arquivos de outra máquina | 7 |
| 02 Beneath the Stack | pilha, memória estática, heap e segmentos | 10 |
| 03 Point of No Return | ponteiros e a conta dos endereços | 8 |
| 04 Memory for Rent | `malloc` | 5 |
| 05 Zero State | `calloc` | 3 |
| 06 Growing Pains | `realloc` | 6 |
| 07 Letting Go | `free`, a vida de um bloco e contagem de donos | 4 |
| 08 Ghost Bytes | vazamentos, ponteiros pendentes, `free` duplo e ciclos | 6 |
| 09 Broken Memories | estouro de buffer, tamanhos vindos de fora e uso depois do `free` | 5 |
| 10 Perfect Alignment | alinhamento, espaços vazios, serialização, fragmentação e mapa de bits | 10 |
| 11 The Arena | Arena Allocator | 8 |
| 12 The Pool | Pool, Slab, tamanho das vagas e endereços alinhados | 7 |
| 13 Memory Kingdom | Stack, Free List e Buddy, com divisão e junção | 8 |
| 14 Beyond malloc | as ideias de jemalloc, mimalloc e TLSF | 6 |
| 15 Allocation Wars | medição, cache, AoS e SoA | 9 |
| 16 The Architect | um alocador próprio | 5 |

O capítulo 14 não roda jemalloc, mimalloc nem TLSF. A RatVM simula as ideias deles em modelos pequenos, e os textos dizem isso. O jemalloc de verdade está no [laboratório nativo](#laboratório-nativo).

## As cinco modalidades

- **Aprender:** um exemplo comentado, para rodar e acompanhar até o último passo da memória.
- **Prever:** responder o que acontece antes de rodar. A resposta certa vem da própria RatVM. O inspetor só abre depois da primeira tentativa, e uma tentativa errada não revela a resposta.
- **Consertar:** um programa com um erro de memória.
- **Construir:** escrever um programa ou uma função. Vale qualquer solução que passe nos casos.
- **Otimizar:** um programa certo que gasta demais. O limite é o número de pedidos ao heap no pior caso, ou o de passos no caso médio. A RatVM conta os dois. Passos não são ciclos de processador.

## Teclas

| Tecla | O que faz |
| --- | --- |
| F1, F2, F3, F4 | teoria, editor, memória, depurador |
| F5 | roda (nas previsões, Enter também confere) |
| F6 | mostra ou esconde a dica |
| F8 | próximo exercício em aberto |
| PgUp, PgDn | no arquivo, vão ao capítulo ao lado; no exercício, rolam a missão; no F3 e no F4, andam um passo |
| Ctrl+J, Ctrl+Shift+J | no F3 e no F4, vão à próxima mudança do heap ou à anterior |
| Ctrl+F1 a Ctrl+F4 | idioma, CRT, movimento e contraste, como na Arena |

## Memory Sandbox

A tecla S, no arquivo, abre uma região de 1024 bytes. Os mesmos pedidos podem ser atendidos por seis alocadores, e Tab passa de um a outro:

| Alocador | Onde o bloco cai | O que volta |
| --- | --- | --- |
| malloc | no primeiro espaço livre em que cabe | qualquer bloco |
| Arena | depois do último | só tudo de uma vez |
| Pilha | depois do último | só o último |
| Pool | na primeira vaga livre, todas de 128 bytes | qualquer bloco |
| Buddy | numa potência de dois, em múltiplo do tamanho | qualquer bloco |
| Classes | numa página de 256 bytes que só guarda aquele tamanho | qualquer bloco |

São modelos simplificados para observar: não são o `malloc` da glibc nem o jemalloc, e os blocos não têm cabeçalho. O que um alocador entrega além do pedido aparece como `-` no mapa.

## Laboratório nativo

A tecla N, no arquivo, abre medidas feitas neste computador, com alocadores de verdade: o `malloc` do sistema, o jemalloc 5.4.0, uma arena e um pool. Enter mede a carga escolhida com cada um, por vez.

| Carga | O que faz | Quem serve |
| --- | --- | --- |
| Blocos iguais | 40 mil blocos de 48 bytes, trocados ao acaso | `malloc`, jemalloc, pool |
| Tamanhos variados | 15 mil blocos de 16 bytes a 8 KB | `malloc`, jemalloc |
| Tudo morre junto | 20 quadros de 20 mil blocos pequenos | `malloc`, jemalloc, arena |
| Quatro threads | quatro threads, e cada uma devolve os blocos da vizinha | `malloc`, jemalloc |
| Buracos | nove em cada dez de 200 mil blocos voltam | `malloc`, jemalloc |
| Tamanhos reais | quantos bytes cada pedido recebe | `malloc`, jemalloc |

O tempo é o de um pedido com a sua devolução, na volta do meio de nove, e inclui o trabalho de sortear, escrever e conferir cada bloco. A memória é a que o processo tem em RAM além do que tinha antes do primeiro pedido, vista no pico e no fim. Os números mudam de um computador para outro, e um pouco de uma vez para outra.

**O código do jogador não chega ali.** Quem mede é o `memlab`, um programa à parte que fica ao lado do jogo. Ele só conhece as seis cargas, escritas em `src/memlab`: não lê arquivos do jogador nem entrada. Cada medida é um processo novo, que o jogo encerra se passar de um minuto. O que o jogador escreve continua a rodar só na RatVM.

O jemalloc entra nos pacotes de Windows, de Linux x86-64 e de macOS. Em outros sistemas, ou numa compilação sem rede (`-DRATOS_BUILD_GAME=OFF`) ou com `-DRATOS_JEMALLOC=OFF`, o laboratório avisa que ele não foi incluído. Detalhes em `third_party/jemalloc/README.md`.

## O que a RatVM mede, e o que ela não é

O inspetor mostra bytes pedidos e ainda não devolvidos, blocos vivos, pico, pedidos e erros. São medidas da RatVM. Ela difere de um alocador real em pontos que os textos do módulo avisam:

- `realloc` sempre muda o bloco de lugar. Num sistema real, às vezes ele cresce onde está.
- Espaços livres vizinhos não se juntam.
- Os bytes de controle de cada bloco não entram na conta.
- Escrever fora de um bloco para o programa na hora. Em C, isso é comportamento indefinido.

Os limites da máquina estão em [C17.md](C17.md).

## Onde fica no código

- `src/memories/`: exercícios, teoria, avaliador, histórico do heap, progresso, sandbox e a leitura do que o `memlab` mede, sem raylib.
- `src/memories/trials_*.c`: os casos e as respostas dos exercícios dos capítulos 01 a 03, dos novos do 07 ao 09 e do 10 em diante, à parte dos textos.
- `src/memlab/`: o programa do laboratório nativo. `src/core/process.c` é quem o inicia e o encerra.
- `src/scenes/memories/`: as telas.
- `src/core/strings/memories.h`: os textos da interface, PT e EN.
- `tests/test_native.c`: roda o `memlab` de verdade em todas as cargas.
- `tests/test_memories.c` e `tests/memories/`: soluções certas e erradas de cada exercício que se escreve, os erros com que os consertos começam e as respostas das previsões feitas à mão.

O progresso fica no save em `memorias.dat`, e cada código em `mem_*.c`.

Para acrescentar um exercício, ponha-o na tabela do capítulo, aumente a contagem em `src/memories/exercises.h` e em `memories.h`, e escreva em `tests/memories/` uma solução certa e os enganos que ele quer pegar. O `id` nomeia o arquivo salvo e não muda depois.
