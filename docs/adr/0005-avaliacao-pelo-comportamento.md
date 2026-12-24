# 0005. Uma missão julga o comportamento, não o texto

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** ensino

## Contexto

Há muitas formas certas de resolver o mesmo problema. Comparar o código com um gabarito reprova soluções boas; comparar a saída de um caso só aprova quem escreveu a resposta fixa.

## Decisão

Cada missão compara a saída do programa com a de uma referência em 48 entradas: 24 iguais para todos, das quais as primeiras são pequenas e escolhidas à mão, e 24 sorteadas a partir do próprio texto do jogador. A primeira missão, que não tem entrada, usa um caso só.

- Uma técnica só é exigida quando é o objetivo da etapa, e é procurada no programa compilado (`VmFacts`), nunca no texto.
- Ser lento nunca reprova. Só muda o rendimento da fazenda.
- O diagnóstico de enganos comuns compara o comportamento do programa com o de cada engano conhecido. Sem correspondência, o jogo não inventa um motivo.

## Consequências

**A favor**

- Qualquer estratégia correta passa.
- Quem erra recebe a menor entrada conhecida em que falhou.
- Escrever as respostas à mão não funciona, porque metade das entradas muda com o texto.

**O preço**

- Cada missão precisa de uma referência em C no jogo, além do enunciado e da ajuda.
- Um programa errado em um caso raro ainda pode passar.
- Uma missão com várias respostas certas precisa de um verificador próprio (`accepts`).

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Comparar com um gabarito textual | Reprova soluções equivalentes |
| Procurar palavras no código, como `for` | Um comentário bastaria para enganar a verificação |

## No código

- `src/core/mission.h` e `mission.c`
- `src/core/teaching*.c`: os enganos de cada missão
- `tests/test_campaign.c` e `tests/test_teaching.c`
