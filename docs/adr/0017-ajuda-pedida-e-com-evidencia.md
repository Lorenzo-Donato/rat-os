# 0017. A ajuda é pedida, em cinco níveis, e só afirma o que aconteceu

- **Status:** Aceito
- **Registrado em:** 25/12/2026
- **Área:** ensino

## Contexto

Cada módulo tinha a sua dica, com outro formato e outro tamanho. Na Arena, o texto da primeira atividade em campo aberto já levava à busca em largura, que a trilha só ensina mais tarde. Em vários lugares a dica seguinte ao conceito era a resposta pronta. E o jogo mostrava números da partida sem dizer o que eles contam sobre o programa.

## Decisão

- Toda atividade, rodada, tarefa de run e exercício tem **cinco dicas**: conceito, estratégia, estrutura de dados, pseudocódigo e parte do código. Os textos ficam em `src/guide/ladder_*.c`, e todos os módulos leem dali.
- Uma dica aparece quando o jogador pede. Depois de uma derrota, só o conceito aparece sozinho. **Nenhuma dica contém o programa inteiro.**
- As tarefas e os diagnósticos são calculados do estado da simulação ou do relatório da RatVM na hora de mostrar. Nada disso é salvo, e por isso não há formato novo no save.
- Um diagnóstico só entra na lista se houver um número ou uma linha por trás. O que apenas pode explicar o resultado é marcado como palpite.
- Um resultado certo por outro caminho é certo. Eficiência é tarefa opcional.
- **O código do jogador é lido e nunca escrito.**

## Consequências

**A favor**

- A mesma tela (F12) e os mesmos textos servem aos sete lugares em que se escreve código.
- Trocar de rodada ou de objetivo atualiza as tarefas sem código próprio para isso.
- O grafo de pré-requisitos (`needs`, em `topics.c`) pode ser conferido contra a ordem da trilha.

**O preço**

- Uma atividade nova precisa de cinco textos em duas línguas. O teste falha sem eles.
- Um diagnóstico novo precisa de uma medida na simulação antes do texto.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Escrever TODOs no arquivo do jogador | Mudaria o código dele, e ficariam velhos na rodada seguinte |
| Trancar o avançado até o básico ser feito | Contraria o [ADR 0009](0009-nada-trancado.md) |
| Avaliar o algoritmo pelo texto do programa | Contraria o [ADR 0005](0005-avaliacao-pelo-comportamento.md) e erra com soluções diferentes |

## No código

- `src/guide/ladder.*`, `whys.*`, `coach.*` e `topics.*`; a tela é `src/scenes/mentor_view.c`, e cada módulo diz o que está aberto em seu `brief.c`.
- `tests/test_mentor.c` cobra as cinco dicas, os porquês, a ordem dos pré-requisitos, os diagnósticos e cinco perfis de jogador. `tests/play/63-r07.txt` a `65-ingles-r07.txt` usam a tela com teclas reais.
