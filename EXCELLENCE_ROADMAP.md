# Operação 9.8 • roteiro de consolidação

## P0 • referência e riscos

Ponto de partida em 1f6f38a (inclui #27 e #28). Release C17 com RATOS_WERROR, 64.368 verificações unitárias sem falhas e 10 programas diferenciais. Neste ambiente o LeakSanitizer exige execução fora do sandbox com ptrace. A referência de desempenho disponível é a da Arena, não uma medição de FPS. Na matriz de 600 partidas do #27, os passos por rato-turno caíram de 295,04 para 287,96 e a fome de 555 para 491. Na matriz de 1.024, a fome passou de 678 para 683. Reavaliar a Engenheira e a Muralha antes de alterar custos. Não usar uma só matriz como garantia de equilíbrio.

A RatVM já limita passos e registra memória e diagnósticos. Há testes de projetos, memória, tipos, comparação com C e replay. O progresso, os projetos, as partidas e as versões têm caminhos próprios de persistência. Antes de alterar formatos, testar interrupção da escrita, migração e recuperação com fixtures antigas. Manter hashes iguais ao repetir uma partida com a mesma configuração. Faltam uma campanha de fuzzing e medições de sessões longas.

## Incremento de leitura e material didático (§17–18)

- O manual pesquisável F9 já abre por contexto. O percurso de R-07 já funciona sem gravar progresso. A campanha usa missões, trilha, dicas e avaliação comportamental. Preservar os identificadores das 44 etapas e os 13 passos do percurso.
- Corrigido o retorno ao topo no manual. A lista chamava show mesmo com deslocamento zero. O texto longo de R-07 agora guarda a posição por fala. Passos interativos curtos continuam entregando as teclas ao jogo. F7 e replay mantêm a função de percorrer a execução.
- O terminal passa de 64 linhas deslocadas em memória a 512 em anel. A leitura é ancorada até o descarte da linha mais antiga. O cursor e o histórico de comandos são independentes. Ajuda por categorias, roda, Alt+setas, Ctrl+End e indicadores nos limites. O registro de operações também acompanha a chegada de eventos.
- Reusar bot_words_complete, word_help, kind_facts e works_full_hp. A ajuda de palavras já consulta dados de classes, itens, técnicas e desbloqueios. Ainda há tabelas manuais em doc_pages.c. A assinatura e o custo de cada função ainda precisam de validação conjunta com a RatVM.
- Os exemplos C marcados no manual passam por compilação e execução com duas entradas de teste. O exemplo de malloc valida tamanho e ponteiro. A oficina de reparo usa o mesmo código nas duas línguas, extraído pelo teste de batalha. Verificar reparo no limite, estoque preservado e recusa na torre íntegra. Uma obra terminada pode ter menos que a vida máxima.
- Reproduzir com cmake --build build, ctest --test-dir build --output-on-failure, python3 -B tests/test_balance.py e xvfb-run -a sh tests/play.sh ./build/ratos. Ver tests/test_player.c, tests/test_battle.c e os roteiros 1 e 5. Os testes de grade variam a altura útil. Ainda testar redimensionamento físico, repetição pelo sistema operacional, roda de alta resolução e leitores de todos os painéis.

## Validação de distribuição

O CI do PR #29 expôs duas regressões da base. Em um HOME novo, criar a pasta de configuração antes de ratos para habilitar saves. No instalador, usar a versão numérica do CMake em VersionInfoVersion e preservar o sufixo de desenvolvimento no nome do artefato. Manter os testes do pacote com perfil vazio e de atualização sem perda de dados.

## Dependências e aceite dos próximos incrementos

1. **P1 • infraestrutura e eventos.** colony.c já separa construção, melhoria e reparo. Há destruição com liberação da casa, eventos, equipamento, armadilhas, registro e replay. Começar por check_repair, repair e resolução de ataques. Definir custo de materiais, prioridade de dano simultâneo, eficiência por integridade, reforço e destroços. Validar propriedade, visão, saldo único, morte durante a ação e replay antes de expor novas operações. Ligar os eventos reais às telas de resultado, sem estado visual na simulação.
2. **P2 • ensino.** Após estabilizar cada regra, entregar o exercício correspondente em PT e EN com casos válidos, recusas, estratégia alternativa e dica. Cobrir destruição, reconstrução, defesa, reforço, armadilhas, equipamentos e logística. Integrar a consulta por assunto ao registro da API e verificar links por identificador. Revisar as 44 etapas individualmente e testar a investigação de falhas no RatStudio, RatMonitor, replay e bancada. A oficina atual é uma prática no manual, sem nova etapa obrigatória.
3. **P3 • estratégia.** Já existem rivais, genética, aprendizagem, farms, dificuldade, bancada, séries com seed e replays. Repetir as matrizes pareadas do #27, separar mapas, perfis, fome e condições de vitória e reservar seeds independentes. Medir impacto de reparos na economia e na vantagem persistente.
4. **P4 • experiência e distribuição.** Há CRT, áudio, controles de acessibilidade e fluxos de CI, pacotes e releases do #28. Inspecionar artefatos e instalação em sistemas limpos, preservação de saves e controle independente dos efeitos. Preparar testes consentidos por nível de experiência, com tempo até a primeira missão, erros, uso da ajuda e transferência de aprendizagem. Nenhum resultado de jogador foi coletado neste ciclo.

Cada mudança de regra deve incluir a revisão de exemplos, dicas, traduções, manual e tutorial no mesmo PR. Bloquear regressões nos testes antes de ampliar o escopo.
