# RatOS · Prontidão para o beta fechado

Revisão local de 22/12/2026. A base é a main `c6c3f09` e o último commit do jogo nesta revisão é `43caf46`. O binário informa 0.1.0. O número da versão pública foi preservado.

**[PARCIAL] Candidato para avaliação interna em Linux.** A rodada cobre o código e os fluxos automatizados. Ainda faltam sessões prolongadas em um único processo, distribuição verificada nos sistemas de destino e observações com participantes. Nenhum dado desta revisão representa sessões de jogadores.

## Ponto de partida

- **[VERIFICADO]** O repositório local já continha `11ae060`, que protege formatos futuros de saves e comunica recuperação, e `c6c3f09`, que trata limites de alocação, biblioteca e orçamento da RatVM. As mudanças desses commits foram mantidas. A referência em Linux passou em 67.845 verificações unitárias e nos testes de geração, falhas de gravação, documentação e comparação diferencial.
- **[VERIFICADO]** O comparativo inicial incluiu a matriz histórica de 1.024 jogos e os 800 jogos de fronteira. O resultado comparável por chave é o destes últimos. A nova matriz acrescenta tamanhos e configurações sem alterar as regras.
- **[FORA DE ESCOPO]** Campanhas, novos rivais, balanceamento por intuição, troca do motor, reescrita da VM, mudanças de licença e publicação externa ficaram fora da revisão.

## Achados, correções e regressões

| Estado | Evidência e causa | Alteração e teste |
| --- | --- | --- |
| [VERIFICADO] | Um programa podia imprimir a resposta literal em acordar ou resolver filtro na pilha e esconder a técnica exigida em `if (0)`. O verificador contava ocorrências no fonte. | `src/vm/machine.c`, `memory.c`, `src/core/mission.c` e o painel de custo usam execução observada. Os dois casos passaram a indicar conceito ausente. Uma função auxiliar válida passa. Testes em `test_campaign.c` e `test_vm_memory.c`. |
| [PARCIAL] | O pico de heap informa bytes vivos simultâneos e o relatório mantém o máximo entre casos. | A primeira missão avalia uma expressão durante a impressão e filtro exige alocação positiva. Isso não prova dependência causal dos dados nem obriga um algoritmo. Veja [C17](docs/C17.md). |
| [VERIFICADO] | Digitar uma declaração de C no terminal gerava uma mensagem genérica. A remoção de bot.c não guardava a versão automaticamente. | `src/shell/` oferece uma orientação, preserva o projeto e informa como restaurá-lo. A tentativa de remover o arquivo com o histórico inacessível foi repetida duas vezes. O arquivo permaneceu intacto. Cobertura em `test_shell.c` e no roteiro 5. |
| [VERIFICADO] | O monitor exibia uma direção em pedidos sem direção, agrupava o limite de passos com outros erros e mostrava sugestões em contexto competitivo. | `src/arena/waste*`, `src/scenes/arena/waste_view.c` e `troops_view.c` distinguem consultas sem ação, descanso, recusa e limite. Os roteiros 20 e 32 e `test_waste.c` cobrem o comportamento. |
| [PARCIAL] | A observação anterior mostrava apenas parte dos acessos e não resumia padrões de movimento. | O RatMonitor mostra até 12 turnos por rato e os 256 acessos mais recentes do programa, com aviso de descarte. A navegação confere a revisão antes de abrir o código. Testes verificam truncamento e igualdade da simulação com e sem gravação. O registro não é uma gravação persistente da partida. Veja [Arena](docs/ARENA.md#investigar-um-turno). |
| [VERIFICADO] | Em rodadas, dois níveis de dica repetiam o conceito. Listas compridas podiam ficar cortadas. | `side_panels.c` e `ops.c` permitem rolar as dicas. O roteiro 35 abre os cinco níveis, desce e volta. O doccheck verifica presença de estratégia e algoritmo para cada campo. |
| [PARCIAL] | Faltava uma relação explícita de pré-requisitos. O código inicial exigia interpretar deslocamentos, índice e fila. | `src/arena/fields.c`, `field_lessons.c` e `scenarios.c` esclarecem os exemplos. A [matriz](docs/TREINO.md#matriz-da-trilha) cobre 33 missões e 21 campos. O teste de legibilidade reprovou um comentário de BFS maior que 52 colunas nesta revisão. A linha foi encurtada mantendo a asserção. |
| [PARCIAL] | A seleção por mouse dependia da conversão de pixels e o tamanho fixo desperdiçava espaço. | `src/term/grid.c`, `src/core/buffer.c`, `src/scenes/editor_view.c` e as cenas de abertura, tutorial e Arena receberam ajustes. Testes em `test_editor.c`, roteiros 33 e 34 e `tests/layout.py`. Monitor, preparação de partida e algumas telas modais ainda usam grade fixa. |
| [VERIFICADO] | Os primeiros ciclos gráficos usavam tempos de espera inadequados aos roteiros do tutorial. | `tools/soak.py` usa movimento reduzido nesses roteiros. O laço `tests/soak.txt` mantém o desenho contínuo com `--soak` em `src/main.c`. Perfis temporários independentes isolam os saves. |

A lista completa por arquivo pode ser reproduzida com `git diff --name-status c6c3f09..43caf46`. A documentação, os scripts de empacotamento e este relatório complementam o intervalo.

## Evidência técnica

- **[VERIFICADO]** GCC 16.2.1, Linux x86-64, CMake Release e Debug com `RATOS_WERROR=ON`. Release passou nos cinco testes do CTest. Foram 68.149 verificações unitárias sem falhas, incluindo exemplos da API compilados pela RatVM, custos, persistência, replay, projetos e soluções alternativas. Também passaram os oito testes Python de balanceamento e 250.000 programas gerados a partir da semente 173000000.
- **[VERIFICADO]** Os 35 roteiros em janela oculta passaram, com 42 execuções contando repetições e variações. Foram testadas quatro sequências por resolução em nove dimensões de 1024 × 768 a 3840 × 2160, incluindo 2560 × 1080. Os testes medem grade, conteúdo e atalhos. Não avaliam conforto visual. Veja [como repetir](docs/VALIDACAO.md).
- **[VERIFICADO]** Em 2.400 confrontos, os 800 pares de dados comuns à referência mantiveram os valores anteriores. Três coletas repetiram os resultados. A quarta separou os 12.812 acessos deliberadamente inválidos dos 250 limites de passos sem alterar os campos comuns. Não houve erro de execução sem classificação. P95 de 436 turnos e 760 partidas no limite. O mapa pequeno concentrou 473 delas. Veja a [análise por mapa, semente e perfil](docs/VALIDACAO-ARENA.md).
- **[PARCIAL]** Amostras sintéticas apontam diferenças entre posições e entre sementes. Os perfis têm partidas espelhadas e enfrentam a si mesmos. Não há base para afirmar equilíbrio entre jogadores. Os custos e regras permanecem iguais.

## Desempenho e distribuição

- **[PARCIAL]** O teste longo usa o binário do início da revisão gráfica (`071c692`) com o controlador corrigido de `be17db9`. Os processos são reciclados a cada cenário. Na versão `43caf46`, um ciclo curto com duas repetições e áudio concluiu em 11,7 s. O trecho de 381 quadros levou em média 17,20 ms por quadro e no máximo 19,98 ms. Os tempos de atualização de F5 e F7 foram 0,661 e 0,438 ms em média. Incluem a atualização do jogo. Não são medições isoladas do compilador ou da VM.
- **[PARCIAL]** A sessão longa de 30 minutos concluiu 9 ciclos em 1.811,0 s, com 63 processos e CRT, áudio e música ativos nos nove processos de laço. Cada processo de laço durou cerca de 196 a 199 s e desenhou 11.401 quadros, com média entre 17,21 e 17,45 ms e pico por processo entre 19,32 e 44,03 ms. Depois do aquecimento, o RSS ficou entre 127,5 e 129,1 MB, com crescimento de 24 a 28 KiB nos últimos 150 s de cada processo, e os descritores ficaram em 20 (um pico de 21). A VRAM não foi exposta pelo ambiente. O progresso retomado e os arquivos de cada ciclo foram conferidos pelo próprio controlador; não houve observação de uma única sessão de várias horas.
- **[IMPLEMENTADO, NÃO VERIFICADO]** Perfis de duas e seis horas em `tools/soak.py`. Os tempos definem a duração mínima do conjunto. Para testar um único processo por horas é preciso aumentar também as repetições e o tempo limite.
- **[BLOQUEADO PELO AMBIENTE]** Sem leitura de VRAM disponível, Windows nativo, AppImageTool ou segundo sistema limpo para instalar. Mouse físico, teclado ABNT2 e escalas reais de HiDPI precisam de verificação manual. Os testes injetam eventos em coordenadas da grade e conferem a transformação CRT separadamente.

## Critérios de liberação

- **[PARCIAL]** Repetir no executável a distribuir a sessão longa, com áudio e CRT, monitorar recursos em um único processo, retomar o progresso e investigar qualquer crescimento sustentado, travamento ou perda de dados. Conferir execução e remoção em máquina limpa para cada formato oferecido.
- **[DEPENDE DE PLAYTEST HUMANO]** Aplicar a [ficha local de playtest](docs/TREINO.md#playtest-acompanhado) com consentimento. Incluir iniciantes, estudantes de C e pessoas experientes em estruturas de dados. Registrar separadamente autonomia, ajuda, compreensão, transferência, diversão, frustração e abandono. Não há telemetria remota ou resultados humanos neste relatório.
- **[DEPENDE DE PLAYTEST HUMANO]** Antes de ampliar o grupo, verificar se as pessoas explicam por que o rato parou, recuperam uma edição e transferem a solução a outro mapa. Investigar bloqueios recorrentes e repetir os trechos corrigidos. Manter pesos, prazos e regras estáveis até haver evidência comparável.
