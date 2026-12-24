# 0011. Alocadores reais são medidos em outro programa

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** execução

## Contexto

O Rat Memories fala de `malloc`, arenas e jemalloc. Na RatVM eles são modelos: não dá para medir tempo nem memória reais. Medir dentro do jogo misturaria os alocadores ao processo da janela.

## Decisão

As medidas ficam no `memlab`, um executável à parte que vai ao lado do jogo. O jogo o inicia uma vez para cada alocador, sem esperar por ele, e lê o que ele escreve na saída. O `memlab` só conhece seis cargas escritas no próprio código: não lê arquivos, entrada nem código do jogador. Uma medida que passa de um minuto é encerrada.

O jemalloc é compilado só em Windows e Linux x86-64. Onde ele falta, o laboratório avisa.

## Consequências

**A favor**

- Cada medida começa em um processo limpo, sem herdar memória de outra.
- Uma falha no `memlab` não derruba o jogo.
- A regra do [ADR 0003](0003-ratvm.md) continua valendo.

**O preço**

- Os pacotes levam mais um executável, e o smoke test precisa conferi-lo.
- `src/core/process.c` tem uma versão para cada sistema.
- Os números mudam de um computador para outro, e os textos precisam dizer isso.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Ligar o jemalloc ao jogo | Trocaria o alocador da janela e contaminaria as medidas |
| Só simular | Não mostraria o custo real, que é o assunto do capítulo |
| Medir o código do jogador | Exigiria compilá-lo fora da RatVM |

## No código

- `src/memlab/`: o programa
- `src/memories/native.c` e `src/core/process.c`: quem o inicia
- `src/memories/native_names.h`: os nomes que os dois lados dividem
