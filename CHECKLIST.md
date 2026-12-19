# RatOS: o que falta

Retrato de 19/12/2026, juntando a Operação 9.8, os roadmaps do repositório e o que já entrou.
Legenda: `[x]` feito · `[~]` parcial · `[ ]` pendente.

## P0: estabilidade

- [x] Fuzzing da RatVM ampliado (blocos de controle no gerador).
- [x] Sanitização no CI: ASan + UBSan rodando `unit` e `generated`, com detecção de vazamento.
- [x] Aviso de estouro em conta com sinal.
- [x] Divergências entre a RatVM e o C17 documentadas em `docs/C17.md`.
- [~] Sessões prolongadas: séries longas de simulação e fuzzing com memória estável; falta uma sessão gráfica de horas, com áudio.
- [ ] Playtests com pessoas reais. Bloqueado: não há pessoas neste ambiente.

## P1: experiência e ensino

- [x] Missões de strings e structs na trilha (`apelido`, `ficha`).
- [x] Catálogo da API no F4 e fichas de memória, ações, leitura do mundo e eventos `on_`.
- [x] Ponte explícita entre a pilha em vetor e a pilha no mural.
- [~] Documentação completa da API: faltam fichas de colônia, obras, equipamentos, feitiços, armadilhas e run, com custos e disponibilidade por modalidade.
- [ ] Dicas progressivas em cinco níveis na Arena (conceitual, estratégica, API, algorítmica, implementação) e restrições por dificuldade.
- [ ] Documentação contextual no editor: ajuda sob o cursor, assinaturas ao digitar, destaque da função do exercício e aviso de função indisponível.
- [ ] Interface adaptável: layouts além do 100 × 30.
- [ ] Missões de grafos (BFS, DFS, Dijkstra, A*).
- [~] Balanceamento das seis condições de vitória: medido; território é raro e a economia é sensível ao tamanho do mapa.
- [ ] Validação de custos e exemplos de toda a API.
- [~] Diagnósticos de diferenças do C: divergências documentadas e estouro avisado; falta o perfil C17 estrito opcional.
- [~] Visualização de memória no RatMonitor: mural e memória individual com alterações marcadas; faltam histórico de leituras/escritas e o rato responsável.
- [ ] Revisão da progressão pedagógica (etapas 24 a 26 e saltos de complexidade).

## P2: maturidade

- [ ] Serialização portátil e versionada dos saves, independente de ABI.
- [ ] Replay persistente em arquivo.
- [~] Debugger e profiler: watchpoints e memória marcada feitos; faltam filtros, watchpoint por região de memória e profiler com chamadas e alocações.
- [ ] C17 restante: `float`/`double`, `goto`, ponteiros para função, struct por valor e macros variádicas.
- [ ] Bancada para runs inteiras.
- [ ] Mouse no editor.
- [ ] Exercícios sobre os eventos de mudança do mapa.
- [ ] Decidir com gente jogando: equipamento no valor final da colônia.

## P3 / fora de escopo agora

- [ ] Multiplayer e torneios assíncronos.
- [ ] RatKernel / sistema operacional educacional.
- [ ] Integração com *The Rats in the (seg)Fault*.
- [ ] Survival, Resource Wars e Optimization Trials.

## O que precisa de pessoas

Playtests, decisões de preço e ritmo, clareza para iniciantes e sessões gráficas de várias horas são os itens que os testes automáticos não substituem.
