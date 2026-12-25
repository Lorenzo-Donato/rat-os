# Operação 9.8 • roteiro de consolidação

> Registro histórico das rodadas de consolidação. Os números são de cada época. O estado atual está no [roadmap](../ROADMAP.md) e em [Pendências](../PENDENCIAS.md).

## Revisão local de 22/12/2026

O [relatório de prontidão](../../BETA_READINESS.md) registra o ciclo sobre `c6c3f09`. A [matriz da Arena](../VALIDACAO-ARENA.md) separa falhas de treino e limites de passos. A [trilha](../TREINO.md) liga cada etapa aos pré-requisitos e às tarefas observáveis. A prioridade é repetir os cenários em hardware e com grupos de experiência diferentes. Os resultados abaixo pertencem aos ciclos originais.

## P1 • As seis condições de vitória, medidas

Referência `4477439` (depois do aviso de estouro). Comando: `balance csv 1 TAM 0 2 tools/players 10 2 210 0`. São 200 partidas por tamanho: os dez perfis internos, dois de cada lado, duas sementes, ritmo 2, sem falhas. São programas rivais, não pessoas.

| Condição | 12 × 12 | 32 × 32 |
| --- | ---: | ---: |
| valor | 112 (56,0%) | 57 (28,5%) |
| força | 56 (28,0%) | 34 (17,0%) |
| monumento | 9 (4,5%) | 26 (13,0%) |
| conhecimento | 7 (3,5%) | 34 (17,0%) |
| economia | 3 (1,5%) | 37 (18,5%) |
| território | 13 (6,5%) | 12 (6,0%) |

Média de turnos: 124,0 no 12 × 12 e 208,9 no 32 × 32; mediana 150 e 194; partidas no limite: 113 (56,5%) e 57 (28,5%); empates: 0 e 2.

O que os números dizem:

- As seis condições vencem pelo menos uma vez nos dois recortes, então nenhuma é impossível.
- Território é a mais rara nos dois tamanhos: cinco dos nove setores por oito turnos seguidos é o objetivo mais difícil de sustentar.
- No 12 × 12 o limite decide mais da metade das partidas, e o valor leva 56%: o mapa pequeno quase não usa as outras condições.
- Economia é o caso mais sensível ao tamanho (1,5% no 12 contra 18,5% no 32). O alvo de produção é menor no mapa pequeno, então o limite de turnos sozinho não explica: falta investigar espaço para fazendas e pressão das rivais.
- Conhecimento não domina nesta amostra (3,5% e 17%), ao contrário do que a série histórica com quatro rivais sugeria. O Oráculo venceu 42% no 12 × 12 e 52% no 32 × 32.
- Vitórias por perfil no 32 × 32: Coletora 70%, Enxame 70%, Muralha 65%, Aranha 35%, Engenheira 18%, Distraída 20%.

Antes de mexer em limiar: repetir com mais sementes, rodar o 64 × 64 e decidir se o alvo da economia deve acompanhar o tamanho do mapa e se 150 turnos é o limite certo no 12 × 12. Nada foi mudado por causa desta amostra.

## P2 • Duração, fôlego e C17

A referência é d17ef05. A [matriz fixa](../FRONTIER.md) usa quatro sementes, os dez perfis dos dois lados e os mesmos limites e condições de vitória. São 400 partidas por tamanho em cada versão. Os rivais passaram a entregar cargas parciais perto do ninho quando cansados, a esperar antes de ataques sem fôlego e a colher quando faltam materiais para construir. Em mapas grandes a Engenheira prioriza o monumento após a oficina.

| Indicador | 32 × 32 antes → depois | 64 × 64 antes → depois |
| --- | --- | --- |
| Média de turnos | 214,27 → 205,77 | 319,23 → 277,09 |
| Mediana de turnos | 213 → 197,5 | 307 → 247 |
| Partidas no limite | 114 → 103 | 76 → 48 |
| Bloqueios e recusas por mil turnos ativos | 114,81 → 26,62 | 140,62 → 31,08 |
| Recusas por fôlego por mil | 92,10 → 5,33 | 108,84 → 7,08 |
| Passos da VM por turno ativo | 243,09 → 234,06 | 234,48 → 221,10 |
| Recursos colhidos e produzidos por cem turnos ativos | 10,96 → 11,27 | 9,96 → 10,44 |

Parte da queda nas recusas vem de descansos explícitos. A soma de recusas, bloqueios e pedidos de stay() ficou em 109,39 e 128,32 por mil, respectivamente. O CSV anterior não registrava descansos, então a comparação conservadora considera apenas bloqueios e recusas na referência. O percentil 90 continua no limite em ambos os mapas. O Oráculo venceu 66,25% e 65% das posições e a Saqueadora, 51,25% e 46,25%. Persistem diferenças por perfil e terreno. Não houve erro de programa fora da Distraída.

A trilha reúne 144 etapas. O campo folego do ato 8 ensina a entregar um byte quando o rato fica sem energia. A solução foi executada em seis turnos, inclusive pela interface. O tutorial destaca o limite de uma ação por rato. A dica de dentes preserva o retorno após o ataque. Os testes verificam os projetos iniciais, as soluções e os replays. A clareza para iniciantes ainda depende de observação humana.

A [RatVM](../C17.md) ganhou _Bool, stdbool.h e macros com parâmetros fixos. A [validação](../VALIDACAO.md) inclui comparação com compiladores nativos e ensaios por duração.

## Etapa anterior • Oráculo, Saqueadora e tipos compostos

### Arena livre

A referência é a main em 9d4a15d. O PR anterior alterou a documentação e a verificação automática sem mudar a simulação. A [série de dez perfis](../FRONTIER.md) mantém os dois lados, os espelhos e as sementes 210, 211, 1997 e 2081. São 400 partidas por tamanho e 80 posições por perfil. O orçamento de ações e os preços são comuns aos dois lados.

O Oráculo reconhece o mapa antes de pesquisar e, em 64, protege a oficina com uma torre. A Saqueadora preserva sucata para a oficina e as lâminas e recruta um engenheiro depois do primeiro soldado. Em 12 mantêm a abertura anterior. A comparação por perfil agora mostra quantas vitórias vieram de cada objetivo.

Antecipar apenas a torre deixou o Oráculo com 82,5% de vitórias em 32 e 85% em 64. Radar e oficina antes do laboratório, com uma sucata reservada pela Saqueadora, deram 71,25% e 77,5% ao Oráculo. A série selecionada reserva três sucatas e acrescenta a torre em 64. Os planos foram avaliados em conjunto, portanto os resultados não isolam o efeito de cada decisão.

| Indicador | 32 × 32 antes → depois | 64 × 64 antes → depois |
| --- | --- | --- |
| Vitórias do Oráculo | 86,25% → 68,75% | 91,25% → 62,5% |
| Vitórias do Oráculo por conhecimento | 69 → 50 | 73 → 49 |
| Vitórias da Saqueadora | 35% → 50% | 36,25% → 48,75% |
| Vitórias da Saqueadora por força | 12 → 18 | 9 → 14 |
| Turnos médios | 201,50 → 214,27 | 294,25 → 319,23 |
| Partidas no limite | 108 → 114 | 69 → 76 |
| Fome por mil turnos de rato | 0,87 → 0,83 | 0,29 → 0,31 |
| Desperdício por mil turnos de rato | 110,39 → 114,81 | 136,82 → 140,62 |

Os rivais ficaram mais próximos em vitórias. As partidas ficaram mais longas e o desperdício aumentou. O Oráculo ainda venceu por conhecimento em 99 das suas 105 vitórias. Não houve erro de programa fora da Distraída. Após simplificar o código da abertura, foram repetidos os 288 confrontos com os dois perfis alterados. O vencedor e a causa foram preservados em todos. Um confronto com a Engenheira em 64, semente 2081, mudou de 495 para 303 turnos. Os outros 512 registros eram idênticos à base.

### Séries prolongadas no Windows

O [ensaio sem janela](../VALIDACAO.md) usou 10 perfis, nível 1 e as mesmas chaves por versão. O Oráculo participou de 1520 partidas de 32 × 32 por versão, sementes 9101 a 9180. A Saqueadora participou de 684 partidas de 64 × 64 por versão, sementes 12001 a 12036. Ambas as séries usaram a estratégia escolhida antes de simplificar o código da abertura. A repetição da primeira semente de cada série na compilação final preservou vencedor, causa e duração nos 38 confrontos.

| Série | Vitórias | Partidas no limite | Desperdício por mil turnos de rato | Turnos da candidata | Duração | Variação da memória privada |
| --- | --- | --- | --- | --- | --- | --- |
| Oráculo | 81,06% → 61,81% | 23 → 108 | 70,30 → 92,46 | 259069 | 628,21 s | +64 KiB |
| Saqueadora | 41,94% → 51,94% | 103 → 112 | 118,81 → 123,68 | 209061 | 680,89 s | +36 KiB |

Sem erros de programa fora do perfil didático nas duas versões. Os processos concorreram com outros testes. A duração não mede ganho de velocidade. As leituras de memória são amostras, sem janela nem áudio, e não descartam crescimento em sessões de horas.

### RatVM

A [referência de C17](../C17.md) descreve union, _Alignof e _Static_assert. A VM distingue tags de struct e union, compartilha os bytes dos membros de uma union e considera o alinhamento de registros aninhados. Os testes cobrem campos sobrepostos, leitura de bytes ainda não escritos, ponteiros, cópia, vetores e asserções constantes. O gerador inclui laços condicionais sobre um campo da union. O verificador de documentação acompanha os três recursos.

A compilação Release do Windows passou em 65676 verificações unitárias e no verificador de documentação. O gerador executou um milhão de programas a partir da semente 2155000. O GCC reproduziu a saída e o retorno dos 13 programas fixos e a saída de 1024 programas gerados a partir de 92001. Os seis testes Python de balanceamento passaram.

A RatVM aceita reais finitos, callbacks tipados, macros variádicas, argumentos e retornos de registro por valor e `goto`. A VM não acompanha o membro ativo da union. Os números das seções seguintes registram etapas anteriores.

## P2 • Estratégia, execução prolongada e C17

### Arena livre

A Aranha agora prioriza uma segunda fazenda no lugar do radar em mapas de 32 e 64. A Saqueadora mantém a oficina em terceiro lugar e antecipa a segunda fazenda para antes do laboratório. Os planos em 12 permanecem os mesmos. As regras de vitória, o orçamento da VM e os recursos iniciais continuam iguais para os dois lados.

Na matriz de controle, os 1024 registros dos quatro primeiros perfis ficaram idênticos, campo a campo. A [série de dez perfis](../FRONTIER.md) usou as sementes 210, 211, 1997 e 2081. Foram 800 partidas por versão, com 400 por tamanho e 80 posições por perfil em cada tamanho. As setas indicam a passagem da base local para a versão escolhida.

| Indicador | 32 × 32 | 64 × 64 |
| --- | --- | --- |
| Vitórias da Aranha | 22,5% → 50% | 16,25% → 47,5% |
| Vitórias da Saqueadora | 23,75% → 35% | 43,75% → 36,25% |
| Eventos de fome | 664 → 558 | 355 → 326 |
| Desperdício por mil turnos de rato | 113,14 → 110,39 | 137,58 → 136,82 |
| Partidas que atingiram o limite | 129 → 108 | 101 → 69 |
| Vitórias por economia | 44 → 67 | 46 → 86 |
| Itens fabricados pela Saqueadora | 139 → 148 | 119 → 113 |

Os 5552 erros de programa da série final ficaram no perfil didático Distraída, que erra ponteiros de propósito. O custo médio subiu de 237,16 para 237,23 passos por turno de rato. O Oráculo ainda venceu 86,25% e 91,25%. A maior frequência da vitória econômica e a força do Oráculo merecem acompanhamento.

Alternativas descartadas em 32 × 32 incluíram reservar comida para todos, o que elevou o desperdício de 71635 para 83406 e quebrou a coleta no teste de replay. Reservar apenas no recrutamento deixou 615 eventos de fome. Antecipar a fazenda para antes da oficina derrubou a fabricação da Saqueadora de 139 para 3.

A validação posterior usou 7711 em cavernas sem falhas e 8103 em ruínas com falhas. Foram 144 confrontos únicos por versão após unir os filtros rival:4 e rival:5 e remover repetições. A Aranha passou de 20% para 40% em ambos os tamanhos. A Saqueadora passou de 32,5% para 42,5% em 32 e de 12,5% para 15% em 64. A fome total passou de 310 para 217. Em 32, o desperdício subiu de 19235 para 19684. A amostra tem poucas sementes e o efeito sobre a Saqueadora em 64 variou entre as séries.

### RatVM e RatStudio

A [matriz de C17](../TREINO.md) inclui unsigned int, constantes octais e com sufixo U, deslocamentos compostos e novos formatos de printf. O painel de memória interpreta o sinal ao exibir o vetor e calcular as barras. O teste gráfico 29 exige a exibição de 4294967295 junto com o diagnóstico de índice inválido.

O gerador verificou um milhão de programas a partir da semente 125500 em um processo. Uma comparação independente com GCC cobriu 1024 programas gerados a partir de 311. O CI inclui séries variáveis e comparações com GCC e Clang, e a execução 50441393378 passou em Linux e Windows. O ambiente Windows local usou GCC sem sanitizadores. Falta estender o gerador a mais estruturas de controle.

### Sessões prolongadas

O ensaio intermediário em 32 × 32 com a reserva de recrutamento reuniu 480 partidas, 122377 turnos e 181,38 segundos em um processo. A primeira leitura de memória privada foi de 11550720 bytes e a última de 11554816, também o máximo amostrado. O ensaio não mede renderização nem áudio.

Em 12 × 12 com o plano escolhido, as sementes de 5001 a 5100 reuniram 1500 partidas, 211689 turnos e 320,84 segundos em um processo, em paralelo com outros testes. Nas 310 amostras, a memória privada variou de 11558912 a 11628544 bytes (+68 KiB), com pico de conjunto de trabalho de 13697024 bytes. Houve dois aumentos em degraus. A duração é insuficiente para descartar crescimento em sessões de horas. Nenhum erro de programa fora da Distraída. Após ampliar os formatos de printf e recompilar o alvo balance, as 15 partidas da primeira semente repetiram os mesmos registros.

### Verificação local desta etapa

Windows Release passou em 65569 verificações unitárias, 29 roteiros gráficos, seis testes Python e na série fixa do gerador. O GCC aceitou os 46 arquivos verificados com avisos tratados como erros e reproduziu saída e retorno dos 12 programas fixos. Outra série de 256 programas gerados passou após a ampliação de printf. Os resultados abaixo, em Ensino e recuperação, são da etapa anterior.

## P2 • Ensino e recuperação no Windows

Na introdução das três primeiras oficinas, foram mantidos os identificadores anteriores e os 13 passos do tutorial. O ato 8 ganhou as oficinas `forte`, `vigia` e `remessa`. Os testes executam os projetos iniciais, completam os trechos pendentes e repetem as três soluções por replay. As soluções de referência venceram em 7, 4 e 12 turnos, respectivamente. A última também aceita entregas unitárias e recrutamento por estoque.

Na campanha da Arena, D em F1 alterna a dica. R restaura o projeto inicial com histórico, Shift+R mantém a edição, F5 compila e F7 testa um turno. O roteiro 28 verifica a recuperação por `restore 1` até a execução. F4 pesquisa o registro de palavras e suas explicações. A verificação de assinaturas compara nome e número de parâmetros com a API. Falta verificar sistematicamente os custos e os exemplos de cada função.

RatStudio mostra exemplos na edição, destaca a declaração anterior e mostra o endereço, índice e intervalo de acessos a vetores quando a VM conhece o objeto. O manual ilustra os 12 bytes de três inteiros e a diferença entre somar ao endereço e ao conteúdo. A RatVM aceita `signed` e `signed int`. Veja a [matriz de C17 e o protocolo de playtest](../TREINO.md).

### Evidências locais da etapa

Números da etapa em que foram medidos; o estado atual está em [VALIDACAO.md](../VALIDACAO.md), e o subconjunto de C da RatVM, em [C17.md](../C17.md).

- Windows Release, 65.511 verificações unitárias sem falha. Os 29 roteiros gráficos passaram com perfis temporários. Os três testes Python das ferramentas de balanceamento passaram.
- Os 11 programas em `tests/c` tiveram saída e retorno iguais na RatVM e no GCC local sem sanitizadores. Os 39 fontes C modificados passaram na verificação sintática do GCC com os avisos do projeto tratados como erros. O CI Linux ganhou uma comparação adicional com Clang, ainda sem execução neste ambiente.
- A suíte gera 512 casos determinísticos de cálculo com sinais, vetores e ponteiros. Os testes de gravação simulam arquivos temporários parciais, completos e a rotação das cópias. Só um temporário selado e íntegro serve de último recurso para registros de texto.
- Em `balance csv 1 SIZE 0 1 tools/players 8 2 1291 0 rival:7`, foram 15 partidas por tamanho. Os totais de turnos, fome e erros dos programas foram 2.096, 12 e 33 em 12×12, 3.795, 38 e 69 em 32×32 e 6.254, 3 e 104 em 64×64. Uma única semente não basta para reequilibrar rivais.
- `./tools/soak.ps1 -Seeds 5 -Size 12` reuniu 75 partidas em um processo, com sobreposição à amostra anterior. Foram 10.466 turnos em 15,55 s. A memória privada amostrada foi de 11.546.624 bytes na primeira leitura e 11.550.720 na última. Para ampliar a janela, aumente Seeds. Essa medição curta cobre a simulação sem interface.

### Ainda em aberto

Realizar playtests consentidos, medir sessões longas com renderização, ampliar a variedade de programas gerados e os testes com sanitizadores, revisar as matrizes pareadas com sementes independentes e investigar os erros registrados pelos bots. Validar instalação e recuperação entre ambientes, evolução dos formatos binários e os recursos C17 restantes. Não houve coleta de dados de pessoas nem validação multiplataforma nesta etapa.

## P0 • referência e riscos

Ponto de partida em 1f6f38a (inclui #27 e #28). Release C17 com RATOS_WERROR, 64.368 verificações unitárias sem falhas e 10 programas diferenciais. Neste ambiente o LeakSanitizer exige execução fora do sandbox com ptrace. A referência de desempenho disponível é a da Arena, não uma medição de FPS. Na matriz de 600 partidas do #27, os passos por rato-turno caíram de 295,04 para 287,96 e a fome de 555 para 491. Na matriz de 1.024, a fome passou de 678 para 683. Reavaliar a Engenheira e a Muralha antes de alterar custos. Não usar uma só matriz como garantia de equilíbrio.

A RatVM já limita passos e registra memória e diagnósticos. Há testes de projetos, memória, tipos, comparação com C e replay. O progresso, os projetos, as partidas e as versões têm caminhos próprios de persistência. Antes de alterar formatos, testar interrupção da escrita, migração e recuperação com fixtures antigas. Manter hashes iguais ao repetir uma partida com a mesma configuração. Faltam uma campanha de fuzzing e medições de sessões longas.

## Incremento de leitura e material didático (§17–18)

- O manual pesquisável F9 já abre por contexto. O percurso de R-07 já funciona sem gravar progresso. A campanha usa missões, trilha, dicas e avaliação comportamental. Preservar os identificadores das 144 etapas e os 13 passos do percurso.
- Corrigido o retorno ao topo no manual. A lista chamava show mesmo com deslocamento zero. O texto longo de R-07 agora guarda a posição por fala. Passos interativos curtos continuam entregando as teclas ao jogo. F7 e replay mantêm a função de percorrer a execução.
- O terminal passa de 64 linhas deslocadas em memória a 512 em anel. A leitura é ancorada até o descarte da linha mais antiga. O cursor e o histórico de comandos são independentes. Ajuda por categorias, roda, Alt+setas, Ctrl+End e indicadores nos limites. O registro de operações também acompanha a chegada de eventos.
- Reusar bot_words_complete, word_help, kind_facts e works_full_hp. A ajuda de palavras já consulta dados de classes, itens, técnicas e desbloqueios. Agora api_words.c junta as tabelas por assunto (words_*.c), que reúnem nome, assinatura, cor, ajuda e cartão e alimentam o catálogo do F4; as páginas de prosa de doc_pages.c continuam à mão. A assinatura da chamada aparece enquanto se escrevem os argumentos, na Arena e na RatStudio, e a função pedida pela missão fica destacada em âmbar na RatStudio. O custo de cada função ainda precisa de validação conjunta com a RatVM.
- Os exemplos C marcados no manual passam por compilação e execução com duas entradas de teste. O exemplo de malloc valida tamanho e ponteiro. A oficina de reparo usa o mesmo código nas duas línguas, extraído pelo teste de batalha. A primeira versão validava o reparo gratuito. Para os custos atuais, veja o incremento P1 abaixo. Uma obra terminada pode ter menos que a vida máxima.
- Reproduzir com cmake --build build, ctest --test-dir build --output-on-failure, python3 -B tests/test_balance.py e xvfb-run -a sh tests/play.sh ./build/ratos. Ver tests/test_player.c, tests/test_battle.c e os roteiros 1 e 5. Os testes de grade variam a altura útil. Ainda testar redimensionamento físico, repetição pelo sistema operacional, roda de alta resolução e leitores de todos os painéis.

## Validação de distribuição

O CI do PR #29 expôs duas regressões da base. Em um HOME novo, criar a pasta de configuração antes de ratos para habilitar saves. No instalador, usar a versão numérica do CMake em VersionInfoVersion e preservar o sufixo de desenvolvimento no nome do artefato. Manter os testes do pacote com perfil vazio e de atualização sem perda de dados.

## Dependências e aceite dos próximos incrementos

1. **P1 • infraestrutura entregue nas novas batalhas livres.** O relatório já mostra a regra decisiva e os totais da colônia. A primeira resposta tática dos engenheiros foi medida abaixo. Continuar a avaliação de equilíbrio em P3.
2. **P2 • ensino.** Após estabilizar cada regra, entregar o exercício correspondente em PT e EN com casos válidos, recusas, estratégia alternativa e dica. Cobrir destruição, reconstrução, defesa, reforço, armadilhas, equipamentos e logística. Integrar a consulta por assunto ao registro da API e verificar links por identificador. Revisar as 144 etapas individualmente e testar a investigação de falhas no RatStudio, RatMonitor, replay e bancada. A oficina atual é uma prática no manual, sem nova etapa obrigatória.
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

## P2 e P3 • depuração de exercícios e abastecimento

O RatStudio usa as mesmas marcas de linha da Arena. Ctrl+B alterna uma marca, F5 avalia os casos e abre a primeira parada gravada, F7 exibe memória e Ctrl+J ou Ctrl+Shift+J percorrem ocorrências. A gravação tem os 200 primeiros passos do caso exibido e até 56 amostras posteriores. Alterar o código exige outra execução. Ctrl+R restaura o código inicial e limpa as marcas. Ctrl+Z recupera o texto. A aprovação exibe casos, média de passos, meta e ganho efetivo da fazenda. A dica de sensores, o tutorial e o PlayerBook acompanham os controles em português e inglês.

Comparação pareada com `1bbadff`. Usar `balance csv 3 64 0 1 tools/players 10 2 210 0` e repetir com terreno 1, semente 211 e falhas 1. O controle usa 32 no lugar de 64. Para as séries com Engenheira, acrescentar `rival:7`. O histórico inclui os dois cenários originais, 318 e 519 em planície e cavernas e 873 em ruínas. As novas sementes são 941, 1042 e 1173 respectivamente em planície, cavernas e ruínas. Nas sementes adicionais, testar com e sem falhas.

| Recorte | Partidas por versão | Fome dos dois lados | Passos por rato e turno | Custo por unidade | No limite |
| --- | ---: | ---: | ---: | ---: | ---: |
| 32×32 | 200 | 322 → 363 | 258,51 → 241,49 | 2361,50 → 2185,03 | 71 → 70 |
| 64×64 | 200 | 328 → 155 | 262,85 → 242,14 | 2435,07 → 2324,41 | 27 → 49 |
| 64×64 histórico | 228 | 547 → 204 | 274,49 → 236,74 | 3038,74 → 2623,46 | 66 → 86 |
| 64×64 novas sementes | 114 | 315 → 40 | 261,50 → 227,12 | 2504,99 → 2275,87 | 33 → 24 |
| Engenheira × Muralha | 120 | 70 → 10 | 268,88 → 233,06 | 2092,55 → 1863,37 | 14 → 28 |

Nos duelos, cruzar as oito sementes acima mais 1202 e 1231 com três terrenos, as duas opções de falhas e ambos os lados. Selecionar somente os pares 7/2 e 2/7. Há sobreposição entre as séries. A Engenheira passou de 19 para 35 vitórias e teve zero erros. A duração média passou de 175,85 para 224,73 turnos e o trabalho lógico de 321.311 para 440.490 passos por partida. A RatVM retém dois programas compilados, com arquivos e diagnósticos separados, e só reativa na Arena com a mesma API estável e sem bloqueios. Isso acrescentou cerca de 1,49 MiB de armazenamento estático no executável de medição. O tempo de CPU somado dos processos de duelo em Release (usuário mais sistema, Linux local) caiu de 154,19 para 86,00 segundos. Os 120 resultados com a nova IA foram idênticos antes e depois da otimização da VM.

Acompanhar a fome em 32×32 e o tempo até a decisão. A reserva só vale acima de 32, mas os passos afetam iniciativa em todos os mapas. Na matriz geral de 64×64, a Muralha passou de 36 para 16 vitórias em 40 posições, a Engenheira de 20 para 19 e as decisões por saber de 59 para 69. Os erros registrados dos programas passaram de 1793 para 1828. A melhora no confronto direto inclui o efeito da reserva sobre a própria Muralha. Reavaliar a abertura defensiva e esses indicadores antes de alterar custos ou regras.
