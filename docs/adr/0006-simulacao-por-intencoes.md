# 0006. A Arena resolve intenções, de forma determinística

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** simulação

## Contexto

Vários ratos agem no mesmo turno e disputam a mesma célula ou o mesmo depósito. O resultado precisa ser justo, explicável e igual toda vez que a partida for refeita.

## Decisão

O mundo só muda em `arena_resolve_turn`. Ela recebe uma intenção por rato, decidida com o estado do começo do turno, e resolve todas juntas em uma ordem fixa: recusas, mordidas, movimentos, coleta e entregas. Disputas são decididas por uma prioridade que gira a cada turno. O único acaso é um gerador com semente, guardado no próprio estado.

A simulação não conhece tela, relógio nem RatVM. Quem produziu a intenção (programa, ensaio com as setas, instinto dos insetos ou replay) não faz diferença.

## Consequências

**A favor**

- A mesma semente com as mesmas intenções dá sempre a mesma partida.
- Rivais, ensaio, bancada e testes usam exatamente as regras do jogador.
- Cada recusa e cada evento é um dado com motivo e linha, e o texto só é montado ao mostrar.

**O preço**

- Qualquer mudança de regra altera partidas antigas; veja o [ADR 0007](0007-partidas-como-decisoes.md).
- A ordem do turno faz parte do contrato, e mudá-la mexe no equilíbrio.
- Nenhum código da simulação pode usar relógio, `rand()` ou ponto flutuante dependente da plataforma.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Cada rato age na sua vez | Quem está no começo da lista leva vantagem, e a ordem vira uma regra escondida |
| Simulação em tempo real | O resultado dependeria da velocidade do computador |

## No código

- `src/arena/arena.h`: a ordem do turno
- `src/arena/turn*.c`: cada passo
- `src/arena/arena_hash.c`: compara partidas inteiras
