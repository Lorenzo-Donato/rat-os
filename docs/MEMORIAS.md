# Rat Memories

*Cada byte conta uma história.*

Rat Memories é um módulo à parte dentro do RatOS, dedicado ao gerenciamento de memória em C. Digite `memorias` no terminal da mesa. Nada nele depende da campanha, e nada fica trancado.

O jogador não deve sair dali achando que `malloc` é ruim, ou que um alocador especial é sempre melhor. Deve saber quando, como e por que escolher cada estratégia. Por isso todo exercício termina com o texto "Quando escolher".

## Os capítulos

São 60 exercícios em 12 capítulos. Os números são os do plano inteiro, e os que faltam são capítulos por vir.

| Capítulo | Conteúdo | Exercícios |
| --- | --- | --- |
| 04 Memory for Rent | `malloc` | 5 |
| 05 Zero State | `calloc` | 3 |
| 06 Growing Pains | `realloc` | 6 |
| 07 Letting Go | `free` e a vida de um bloco | 3 |
| 08 Ghost Bytes | vazamentos, ponteiros pendentes e `free` duplo | 4 |
| 09 Broken Memories | estouro de buffer e uso depois do `free` | 4 |
| 11 The Arena | Arena Allocator | 8 |
| 12 The Pool | Pool e Slab | 5 |
| 13 Memory Kingdom | Stack, Free List e Buddy | 7 |
| 14 Beyond malloc | as ideias de jemalloc, mimalloc e TLSF | 6 |
| 15 Allocation Wars | medição, cache e desempenho | 4 |
| 16 The Architect | um alocador próprio | 5 |

O plano tem 16 capítulos: 01 First Bytes, 02 Beneath the Stack, 03 Point of No Return e 10 Perfect Alignment ficam para depois.

O capítulo 14 não roda jemalloc, mimalloc nem TLSF. A RatVM simula as ideias deles em modelos pequenos, e os textos dizem isso. Rodar o jemalloc de verdade pede um laboratório de execução nativa controlada, que o RatOS ainda não tem.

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

## O que a RatVM mede, e o que ela não é

O inspetor mostra bytes pedidos e ainda não devolvidos, blocos vivos, pico, pedidos e erros. São medidas da RatVM. Ela difere de um alocador real em pontos que os textos do módulo avisam:

- `realloc` sempre muda o bloco de lugar. Num sistema real, às vezes ele cresce onde está.
- Espaços livres vizinhos não se juntam.
- Os bytes de controle de cada bloco não entram na conta.
- Escrever fora de um bloco para o programa na hora. Em C, isso é comportamento indefinido.

Os limites da máquina estão em [C17.md](C17.md).

## Onde fica no código

- `src/memories/`: exercícios, teoria, avaliador, histórico do heap, progresso e sandbox, sem raylib.
- `src/memories/trials_*.c`: os casos e as respostas dos exercícios do capítulo 11 em diante, à parte dos textos.
- `src/scenes/memories/`: as telas.
- `src/core/strings/memories.h`: os textos da interface, PT e EN.
- `tests/test_memories.c` e `tests/memories/`: soluções certas e erradas de cada exercício que se escreve, os erros com que os consertos começam e as respostas das previsões feitas à mão.

O progresso fica no save em `memorias.dat`, e cada código em `mem_*.c`.

Para acrescentar um exercício, ponha-o na tabela do capítulo, aumente a contagem em `src/memories/exercises.h` e em `memories.h`, e escreva em `tests/memories/` uma solução certa e os enganos que ele quer pegar. O `id` nomeia o arquivo salvo e não muda depois.
