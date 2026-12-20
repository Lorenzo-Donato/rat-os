# RatOS: o que falta

Retrato de 19/12/2026, depois da Operação 9.8.
Legenda: `[x]` feito e verificado · `[~]` parcial · `[ ]` pendente.

Na integração, 30 roteiros gráficos passaram no Linux com Xvfb e áudio desligado. A exportação de uma batalha de 150 turnos gerou um arquivo selado. A partir da semente 172000000, a RatVM passou em 100 mil programas gerados e 256 comparações com cada compilador (GCC e Clang). Esses testes não medem a compreensão dos jogadores.

## P0: estabilidade

- [x] Fuzzing da RatVM: o gerador cobre blocos de controle, e a última retomada passou 51,5 milhões de programas (206 blocos de 250 mil, das sementes 120,25 M a 171,5 M) sem divergência.
- [x] Sanitização no CI: ASan + UBSan rodando `unit` e `generated`, com detecção de vazamento.
- [x] Aviso de estouro em conta com sinal, uma vez por linha, sem mudar o resultado.
- [x] Divergências entre a RatVM e o C17 documentadas em `docs/C17.md`.
- [~] Sessões prolongadas: soak de 7.000 partidas com a memória privada estável em ~11,9 MB; falta uma sessão gráfica de horas, com áudio.
- [ ] Playtests com pessoas reais. Bloqueado: precisa de gente.

## P1: experiência e ensino

- [x] Missões de strings, structs e grafo (`apelido`, `ficha`, `rede`): a trilha tem 53 etapas (33 missões + 20 campos).
- [x] Catálogo da API no F4, gerado da própria tabela do jogo, e fichas de memória, ações, leitura do mundo e eventos `on_`.
- [x] `explain`/`inspect` no terminal: cartão de qualquer palavra da API, com teste que exige todas.
- [x] Ponte explícita entre a pilha em vetor e a pilha no mural.
- [x] Exemplos inválidos de `shared()` corrigidos, com teste que os impede de voltar.
- [x] Dicas da Arena com limite por dificuldade e bloqueio em batalha e run.
- [x] Modo turbo na Arena (patamares de 60 e 200 turnos/s, preservando os antigos).
- [~] Dicas progressivas de cinco níveis: conceito, estratégia, API, algoritmo e implementação. Falta revisar a legibilidade em telas menores.
- [x] Documentação contextual no editor: catálogo, ajuda por palavra, assinatura ao digitar (Arena e RatStudio), destaque da função do exercício na RatStudio e aviso de indisponibilidade. O aviso (`word_notice` em `word_help.c`) explica a palavra da API que a modalidade não tem: na RatStudio só existem `ler()`, a biblioteca C e o que a missão define; na Arena, as palavras de um módulo que a run ainda não pegou (`session_locks`). Nome declarado pelo próprio programa não vira aviso (`complete_declared`), e `test_notice` cobre os casos.
- [~] Fichas completas da API: o cartão e o catálogo cobrem as 245 palavras com ajuda básica, e o cartão diz onde a palavra é usada (`WordUse`) e de que módulo vem. Feitiços e armadilhas estão completos (exemplo, por dentro, veja também); faltam colônia, obras, equipamentos e run.
- [x] Metadados da API numa fonte só: a tabela de `src/arena/api_words.c` alimenta o destaque e o autocompletar (`bot_words`), a ajuda (`word_help` e `word_help_basic`), as fichas (`word_card`) e o catálogo do F4. `api_words_complete`, `bot_words_complete` e os testes de `test_player`/`test_materials` cobrem as 245 palavras; o catálogo agora traz ajuda para todas e o paginador deixou de cortar páginas em 200 linhas.
- [x] Validação de custos da API contra o código: `test_api_costs` confere nos dois idiomas cada palavra com preço contra `arena_cost`, `arena_item_cost`, `trap_cost`, `spell_price` e `arena_research_cost`; `test_written_costs` liga os números escritos nas fichas ao comportamento e às constantes do código (memória, mural, calor, ninho, graus, direções, espécies, manutenção do arquivo, aumento do feitiço, período da manutenção, reparo e descanso).
- [ ] Interface adaptável: layouts além do 100 × 30.
- [~] Balanceamento das seis condições: 900 pares em três mapas por tamanho. No 12 × 12, território passou de 8 para 22 vitórias, economia de 19 para 27 e limite de 193 para 175. Desperdício por mil subiu de 40,69 para 40,76 no 12 × 12 e de 28,57 para 28,66 no 64 × 64. Repetir com mais sementes.
- [~] Visualização de memória no RatMonitor: mural e memória individual com alterações marcadas, e a última leitura e a última escrita de cada turno (local e mural) com o rato responsável; faltam o histórico completo e as vistas de estrutura opcionais.
- [~] Pilha antes de DFS em rede, fila antes de BFS em busca e custos positivos em pesos e estrela. Falta avaliar a progressão com jogadores.

## P2: maturidade

- [~] save.ini em texto com versão, verificação de integridade e migração na gravação. A retomada de partidas ainda depende do layout binário.
- [~] Ctrl+J exporta o registro textual da partida finalizada em F1. Falta reimportação.
- [~] Debugger e profiler: watchpoints, memória marcada e mural feitos; faltam filtros, watchpoint por região de memória e profiler com chamadas e alocações.
- [~] A RatVM aceita ponteiros locais inicializados com funções do programa. Faltam `float`/`double`, `goto`, parâmetros de callback, struct/union por valor e macros variádicas.
- [ ] Bancada para runs inteiras.
- [ ] Mouse no editor.
- [ ] Exercícios sobre os eventos de mudança do mapa.
- [ ] Decidir com gente jogando: equipamento no valor final da colônia.

## P3 / fora de escopo agora

- [ ] Multiplayer e torneios assíncronos.
- [ ] RatKernel / sistema operacional educacional.
- [ ] Integração com *The Rats in the (seg)Fault*.
- [ ] Survival, Resource Wars e Optimization Trials.

## Notas

- O repositório é público desde 19/12/2026, e a CI voltou a rodar em todas as verificações.
- O que precisa de pessoas: playtests, decisões de preço e ritmo, clareza para iniciantes e sessões gráficas de várias horas.
