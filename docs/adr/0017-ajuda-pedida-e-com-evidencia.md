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
- **O próximo passo fica à vista, sem pedir** (cartão AGORA): a tarefa, a situação, o lugar, como conferir e o porquê. Ele aponta e explica, mas não traz pseudocódigo nem código: isso continua nas dicas.
- O estado de um TODO vem da comparação do texto atual com o arquivo inicial, sem comentários nem espaços, e do resultado da última execução. A marca é desenhada na tela e não entra no arquivo.
- Na Arena, `src/arena/trace.*` junta as linhas que rodaram desde a última compilação. É a prova de que o TODO foi testado, sem esperar o fim da partida e sem julgar o algoritmo.
- Cada TODO da Arena tem um critério que o jogo mede (`src/arena/signs.*`), escrito ao lado do texto em `src/guide/now_fields.c`. `tests/test_trail.c` e `tests/test_story.c` cobram: o código inicial nunca o cumpre, e o TODO pronto sempre cumpre. Onde não há o que contar, vale ter rodado inteiro.
- Um TODO feito fica guardado pela soma do seu trecho de código durante a sessão, e vale nas partidas seguintes.
- Numa batalha, os passos são: encher a colônia, erguer uma obra, passar à frente e vencer. Cada um tem número. Nas medições do capítulo 3, erguer uma fazenda subiu as vitórias de 52% para 87% (40 partidas); poupar fôlego e anotar a comida no apagão não mudaram o resultado (200 partidas), e por isso não são mais o próximo passo.
- O cartão só fala do que a colônia já viu no mapa.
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
- Um campo ou capítulo novo precisa também da linha dele em `now_fields.c`: por que importa e o que muda no mapa.
- Um diagnóstico novo precisa de uma medida na simulação antes do texto.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Escrever TODOs no arquivo do jogador | Mudaria o código dele, e ficariam velhos na rodada seguinte |
| Trancar o avançado até o básico ser feito | Contraria o [ADR 0009](0009-nada-trancado.md) |
| Avaliar o algoritmo pelo texto do programa | Contraria o [ADR 0005](0005-avaliacao-pelo-comportamento.md) e erra com soluções diferentes |

## No código

- `src/guide/ladder.*`, `whys.*`, `coach.*` e `topics.*`; a tela é `src/scenes/mentor_view.c`, e cada módulo diz o que está aberto em seu `brief.c`.
- `src/guide/live_code.*` lê os TODOs do texto atual; `coach_steps.c`, `coach_tasks.c` e `coach_match.c` montam as tarefas; `src/scenes/todo_notes.c` desenha as marcas.
- `tests/test_now.c` cobra o cartão de toda atividade nas duas línguas e que ele mude com o código, a execução e a partida. `tests/play/67-agora.txt` e `68-ingles-agora.txt` fazem isso com teclas reais.
- `tests/test_mentor.c` cobra as cinco dicas, os porquês, a ordem dos pré-requisitos, os diagnósticos e cinco perfis de jogador. `tests/play/63-r07.txt` a `65-ingles-r07.txt` usam a tela com teclas reais.
