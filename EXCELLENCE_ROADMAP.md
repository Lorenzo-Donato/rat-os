# Operação 9.8 • roteiro de consolidação

## P0 • referência e riscos

Ponto de partida em 1f6f38a (inclui #27 e #28). Release C17 com RATOS_WERROR, 64.368 verificações unitárias sem falhas e 10 programas diferenciais. Neste ambiente o LeakSanitizer exige execução fora do sandbox com ptrace. A referência de desempenho disponível é a da Arena, não uma medição de FPS. Na matriz de 600 partidas do #27, os passos por rato-turno caíram de 295,04 para 287,96 e a fome de 555 para 491. Na matriz de 1.024, a fome passou de 678 para 683. Reavaliar a Engenheira e a Muralha antes de alterar custos. Não usar uma só matriz como garantia de equilíbrio.

A RatVM já limita passos e registra memória e diagnósticos. Há testes de projetos, memória, tipos, comparação com C e replay. O progresso, os projetos, as partidas e as versões têm caminhos próprios de persistência. Antes de alterar formatos, testar interrupção da escrita, migração e recuperação com fixtures antigas. Manter hashes iguais ao repetir uma partida com a mesma configuração. Faltam uma campanha de fuzzing e medições de sessões longas.

## Incremento de leitura e material didático (§17–18)

- O manual pesquisável F9 já abre por contexto. O percurso de R-07 já funciona sem gravar progresso. A campanha usa missões, trilha, dicas e avaliação comportamental. Preservar os identificadores das 44 etapas e os 13 passos do percurso.
- Corrigido o retorno ao topo no manual. A lista chamava show mesmo com deslocamento zero. O texto longo de R-07 agora guarda a posição por fala. Passos interativos curtos continuam entregando as teclas ao jogo. F7 e replay mantêm a função de percorrer a execução.
- O terminal passa de 64 linhas deslocadas em memória a 512 em anel. A leitura é ancorada até o descarte da linha mais antiga. O cursor e o histórico de comandos são independentes. Ajuda por categorias, roda, Alt+setas, Ctrl+End e indicadores nos limites. O registro de operações também acompanha a chegada de eventos.
- Reusar bot_words_complete, word_help, kind_facts e works_full_hp. A ajuda de palavras já consulta dados de classes, itens, técnicas e desbloqueios. Ainda há tabelas manuais em doc_pages.c. A assinatura e o custo de cada função ainda precisam de validação conjunta com a RatVM.
- Os exemplos C marcados no manual passam por compilação e execução com duas entradas de teste. O exemplo de malloc valida tamanho e ponteiro. A oficina de reparo usa o mesmo código nas duas línguas, extraído pelo teste de batalha. A primeira versão validava o reparo gratuito. Para os custos atuais, veja o incremento P1 abaixo. Uma obra terminada pode ter menos que a vida máxima.
- Reproduzir com cmake --build build, ctest --test-dir build --output-on-failure, python3 -B tests/test_balance.py e xvfb-run -a sh tests/play.sh ./build/ratos. Ver tests/test_player.c, tests/test_battle.c e os roteiros 1 e 5. Os testes de grade variam a altura útil. Ainda testar redimensionamento físico, repetição pelo sistema operacional, roda de alta resolução e leitores de todos os painéis.

## Validação de distribuição

O CI do PR #29 expôs duas regressões da base. Em um HOME novo, criar a pasta de configuração antes de ratos para habilitar saves. No instalador, usar a versão numérica do CMake em VersionInfoVersion e preservar o sufixo de desenvolvimento no nome do artefato. Manter os testes do pacote com perfil vazio e de atualização sem perda de dados.

## Dependências e aceite dos próximos incrementos

1. **P1 • infraestrutura entregue nas novas batalhas livres.** O relatório já mostra a regra decisiva e os totais da colônia. A primeira resposta tática dos engenheiros foi medida abaixo. Continuar a avaliação de equilíbrio em P3.
2. **P2 • ensino.** Após estabilizar cada regra, entregar o exercício correspondente em PT e EN com casos válidos, recusas, estratégia alternativa e dica. Cobrir destruição, reconstrução, defesa, reforço, armadilhas, equipamentos e logística. Integrar a consulta por assunto ao registro da API e verificar links por identificador. Revisar as 44 etapas individualmente e testar a investigação de falhas no RatStudio, RatMonitor, replay e bancada. A oficina atual é uma prática no manual, sem nova etapa obrigatória.
3. **P3 • estratégia.** Já existem rivais, genética, aprendizagem, farms, dificuldade, bancada, séries com seed e replays. Repetir as matrizes pareadas do #27, separar mapas, perfis, fome e condições de vitória e reservar seeds independentes. Medir impacto de reparos na economia e na vantagem persistente.
4. **P4 • experiência e distribuição.** Há CRT, áudio, controles de acessibilidade e fluxos de CI, pacotes e releases do #28. Inspecionar artefatos e instalação em sistemas limpos, preservação de saves e controle independente dos efeitos. Preparar testes consentidos por nível de experiência, com tempo até a primeira missão, erros, uso da ajuda e transferência de aprendizagem. Nenhum resultado de jogador foi coletado neste ciclo.

Cada mudança de regra deve incluir a revisão de exemplos, dicas, traduções, manual e tutorial no mesmo PR. Bloquear regressões nos testes antes de ampliar o escopo.

## P1 • integridade das instalações

O ataque a obras e ninhos, a remoção da ocupação, a sucata para a colônia atacante, salvage e a construção paga já existiam. Mantivemos o fluxo de destruição e o reaproveitamento da casa. O ninho destruído decide a partida. Ele não pode voltar por um reparo pendente.

- Nas novas batalhas livres, uma ação de reparo estrutural efetiva custa uma madeira. O reforço custa uma pedra, aumenta os PV de uma obra pronta em um quarto da vida máxima arredondado para cima e não se acumula. O dano consome primeiro essa reserva. O limite vem de works_full_hp, inclusive para pedreiros.
- Antes do combate, guardar os alvos dos pedidos em memória temporária. Depois, conferir dano, ocupação, classe, propriedade e estoque na ordem da simulação. Um ataque pode interromper o trabalho sem consumir material. Finalizar em equipe não deve comprar outra melhoria. A simulação não consulta o histórico visual para decidir se houve dano.
- Torres perdem potência, farms perdem colheitas e a capacidade de farms e estalagens cai conforme a integridade. Construção e melhoria continuam desativando a obra. As outras instalações mantêm suas funções até cair. Não há novos obstáculos persistentes. A sucata existente é recuperada uma só vez.
- O formato de partida v4 identifica as novas regras sem alterar o tamanho das estruturas gravadas. Runs e partidas antigas conservam sua economia, inclusive ao retomar e reproduzir decisões antigas. Fixtures externas v1, v2 e v3 retomaram o turno 100 com hashes 89416431, 83cddc85 e e2afaf8e. O teste de fronteira também reconstrói o estado da v3.
- Em PT e EN, a missão Válvula de segurança aplica limites ao reparo. R-07 leva o jogador à busca por torre. O exemplo de F9 roda na RatVM contra uma torre real nos testes e cobre visão, reparo, reforço, ataque e reconstrução. F4 e a ajuda do editor descrevem as operações.
- Evidências em tests/test_battle.c, tests/test_rounds.c, tests/test_frontier.c e tests/play/1-primeiro-dia.txt. Repetir CTest e a suíte gráfica no CI. Ainda medir o impacto estratégico em séries pareadas antes de extrapolar para runs. Não houve playtest com pessoas.

## P1 • eventos, encerramento e resposta dos rivais

- A classificação de eventos em `arena/feedback.c` serve ao RatMonitor, às mensagens, à câmera e ao relatório. A cronologia acumula ações e conserva o destaque visível de maior prioridade. A regra que decidiu a partida vem de `victory_judge`. Um destaque sozinho não prova a causa de uma derrota.
- Vitória, empate e derrota têm sinais, mensagens e sons próprios. O histórico aceita 0 e 1 antigos e grava 2 para empates novos. Não é possível recuperar empates antigos apenas pelo placar. A lição O pico da noite, o tutorial e F9 ligam a busca de máximo ao replay em PT e EN.
- A Engenheira reparou uma torre no cenário controlado de `test_battle.c`. Testes de replay cobrem neblina, recontagem, corte, desempate de eventos e os três resultados nos dois idiomas. O roteiro gráfico 10 verifica o relatório e o retorno do replay.

### Comparação com f63bd30

Usar `balance csv 3 TAM TERRENO 1 tools/players 10 2 SEED FALHAS` e `tools/compare.py`. Em cada tamanho foram 100 pares ordenados por configuração, incluindo espelhos. Combinações de terreno, semente e falhas foram (0, 210, 0) e (1, 211, 1). Foram 400 partidas por versão, sem alterar o orçamento da VM.

| Indicador antes → depois | 32×32 | 64×64 |
| --- | --- | --- |
| Passos por rato e turno | 265,64 → 266,12 | 279,32 → 281,33 |
| Passos por unidade coletada ou produzida, média | 2417,52 → 2421,81 | 2602,51 → 2618,96 |
| Fome | 329 → 330 | 327 → 323 |
| Decisões por saber | 50 → 50 | 59 → 59 |
| Vitórias da Engenheira | 52,5% → 52,5% | 50% → 45% |
| Erros da Distraída | 1101 → 1103 | 1807 → 2136 |

Os demais nove perfis tiveram zero erros. A Distraída executa falhas deliberadas em `slip()`. O custo subiu nos dois tamanhos e a Engenheira perdeu duas vitórias em 40 participações no maior. Em P3, avaliar a reserva de materiais e a manutenção com sementes independentes e separar terreno de falhas. A amostra não estabelece superioridade estratégica nem substitui testes com jogadores.

## P3 • Engenheira e custo em mapas grandes

Comparação pareada com `ba6b941` nas mesmas configurações de P1. Cada tamanho tem 200 partidas por versão. Em 64×64, acrescentei 152 partidas com a Engenheira em ambas as posições, cruzando sementes 318 e 519, planície e cavernas, falhas ligadas e desligadas. O espelho ocupa duas posições na contagem de vitórias. O filtro `rival:7` de `balance csv` permite reproduzir esse recorte. Na base foi aplicada a mesma seleção de pares.

| Antes → depois | 32×32 | 64×64 | 64×64 com Engenheira, sementes 318 e 519 |
| --- | --- | --- | --- |
| Vitórias da Engenheira | 21 → 20 de 40 | 18 → 20 de 40 | 62 → 60 de 160 |
| Passos por rato e turno | 266,12 → 258,51 | 281,33 → 262,85 | 288,53 → 277,44 |
| Custo médio por unidade | 2421,81 → 2361,50 | 2618,96 → 2435,07 | 3237,56 → 3123,15 |
| Fome | 330 → 322 | 323 → 328 | 359 → 365 |
| Decisões por saber | 50 → 50 | 59 → 59 | 32 → 32 |
| Partidas no limite | 70 → 71 | 32 → 27 | 51 → 51 |

A Engenheira recuperou os dois confrontos com a Saqueadora na semente 211 por monumento. Isolando a Engenheira na matriz original de 64×64, os passos por rato e turno caíram de 297,16 para 272,10. A fome dela passou de 12 para 18 nessa amostra e de 128 para 120 nas sementes adicionais. As duas perdas adicionais foram contra a Muralha na mesma planície de semente 318 com e sem falhas. A Aranha caiu de 15% para 10% na matriz original de 64×64. Acompanhar esses confrontos em mais sementes. Não há evidência de vantagem universal.

- O programa dos rivais evita a patrulha completa sem alvo próximo. A manutenção usa a posição 4, separada das coordenadas 5 e 6. Sob interferência, a busca conserva a ordem de desempate e elimina a visita duplicada nas extremidades. Os custos de recursos, o limite de passos, a visão e as condições de vitória continuam iguais.
- A API reutiliza as coordenadas na mesma decisão. Em cinco medições locais com 30 mil pares de consultas de migalhas em 64×64, a mediana de CPU caiu de 488 para 264 ms. Essa medida isola a busca, sem estimar o tempo da partida inteira.
- Testes em `test_battle.c`, `test_rounds.c` e `test_versions.c` cobrem as decisões, o orçamento, a busca e a invalidação na sala de testes. A dica da lição de vetores, o tutorial de memória e a oficina de torre em F9 explicam o uso de índices distintos em PT e EN.

**Verificação adicional em ruínas.** Com a versão escolhida, semente inédita 873, terreno 2, tamanho 64 e falhas desligadas e ligadas, foram 38 partidas por versão. A Engenheira passou de 16 para 18 vitórias em 40 participações. O custo médio geral caiu de 3162,10 para 3100,76 e os passos de 276,09 para 266,80 por rato e turno. O custo isolado da Engenheira ficou em 2730,68 ante 2727,27. As decisões por saber permaneceram em 8, a fome geral passou de 113 para 125 e as partidas no limite de 8 para 11. Repetir em mais ruínas antes de rever economia ou duração.
