# 0009. O jogo sugere uma ordem e não tranca nada

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** ensino

## Contexto

O jogo atende quem nunca programou e quem já programa. Uma ordem fixa ajuda o primeiro e afasta o segundo. O autor definiu o princípio: *"O conhecimento deve ser descoberto progressivamente, mas nunca artificialmente proibido."*

## Decisão

A ordem existe como sugestão, em três níveis: a trilha ordena missões e campos, a rota liga os módulos, e o manual guiado mostra primeiro o que já foi apresentado. Tudo abre a qualquer momento, e o manual completo está a uma tecla.

- A rota não grava nada. Ela lê o progresso que cada módulo já guarda.
- O manual grava só que um assunto foi apresentado. O que foi praticado também sai do progresso dos módulos.
- **A Arena é livre:** API, linguagem e documentação completas desde o início, sem exigir campanha nem dar vantagem por progresso.

A exceção são os módulos de uma run, que liberam palavras da API durante a partida. Eles são uma regra do jogo, iguais para os dois lados, e não dependem do progresso.

## Consequências

**A favor**

- Saves antigos recebem sugestões corretas sem migração.
- Quem já sabe C começa onde quiser.
- Mudar a ordem sugerida não invalida progresso.

**O preço**

- Alguém pode abrir uma etapa difícil cedo demais; o jogo avisa, mas não impede.
- Toda atividade nova precisa entrar na tabela de assuntos e na rota, o que os testes cobram.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Desbloquear por etapa concluída | Contraria o princípio e pune quem já sabe |
| Não sugerir ordem | O iniciante fica sem saber por onde seguir |

## No código

- `src/guide/trail.c`, `route.c`, `topics.c` e `knowledge.c`
- `src/guide/activity.h`: as perguntas comuns a todos os módulos
- `tests/test_route.c` e `tests/test_knowledge.c`
