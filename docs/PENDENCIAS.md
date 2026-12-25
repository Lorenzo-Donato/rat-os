# Pendências

Revisão local de 22/12/2026 sobre `c6c3f09`. Consulte o [relatório do beta](../BETA_READINESS.md) e os [resultados de balanceamento](VALIDACAO-ARENA.md). O registro anterior de 20/12 usa a main 5474d19.
Legenda: `[x]` feito e verificado · `[~]` parcial · `[ ]` pendente.

Registro de 20/12. Validação local em Windows e Ubuntu x86-64. O roteiro 18-run (semente 7, mapa 12, turno 40) gerou run.dat idêntico byte a byte nos dois sistemas. Cada sistema retomou o arquivo do outro com 19-run-guardada. No Linux, passaram os 30 roteiros com Xvfb sem áudio e duas repetições da retomada sem o arquivo principal. Na rodada da RatVM a partir da semente 172500000, passaram 500 mil programas gerados e 256 comparações com cada compilador (GCC e Clang), além dos 20 exemplos diferenciais. Esses resultados não medem a compreensão dos jogadores.

- [x] Proteção de bot.c no terminal com restauração e falha de escrita simulada.
- [x] Testes de código inalcançável em acordar e filtro e de pico de heap.
- [x] [Matriz das etapas e ficha de avaliação](TREINO.md). A ordem e os pré-requisitos são conferidos por doccheck.
- [~] Mouse no editor com seleção, arraste, rolagem e conversão de coordenadas do CRT. Faltam dispositivos físicos e escalas HiDPI.
- [ ] Aplicar o roteiro com consentimento aos três grupos e registrar dificuldade e abandono.

## P0: estabilidade

- [x] Recuperação de cabeçalho danificado. Teste altera cada byte do registro. Runs e replays tentam a próxima geração se a leitura do conteúdo falhar. Roteiro 19 cobre cabeçalho e partida inválida com checksum correto.
- [x] [Simulação de disco cheio e interrupções de gravação](VALIDACAO.md#falhas-de-gravação) em processos isolados. O teste cobre recuperação e nova tentativa. Falhas físicas de hardware ficam fora da simulação.

- [x] Limites de profundidade para expressões, operadores unários, comandos e definições de registros. O gerador testa entradas profundas e truncadas e recompila após o erro.

- [x] Fuzzing da RatVM: o gerador cobre blocos de controle, e a última retomada passou 51,5 milhões de programas (206 blocos de 250 mil, das sementes 120,25 M a 171,5 M) sem divergência.
- [x] Sanitização no CI: ASan + UBSan rodando `unit` e `generated`, com detecção de vazamento.
- [x] Aviso de estouro em conta com sinal, uma vez por linha, sem mudar o resultado.
- [x] Divergências entre a RatVM e o C17 documentadas em [C17.md](C17.md).
- [x] Sessões prolongadas: soak de 7.000 partidas com a memória privada estável em ~11,9 MB, e uma sessão gráfica de duas horas em um só processo, com CRT e áudio, no Linux ([relatório](../BETA_READINESS.md)); outra de duas horas passou em um PC com Windows 11, e a versão do beta repetiu as duas horas nos dois sistemas.
- [x] Retomada de run sem run.dat principal com uma geração selada .bak ou .tmp. O teste gráfico cobre os dois caminhos separadamente.
- [x] Validação da missão sem main() indica missao.c no editor. O relógio de replay acumula frações e processa até oito turnos por quadro, com teste de 200 turnos/s a 60 quadros/s.
- [ ] Playtests com pessoas reais. Bloqueado: precisa de gente.

## P1: experiência e ensino

- [x] Missões de `main` e `return 0`, desenhos com laços, funções, `static`, tipos primitivos, vetores, matrizes 2D, ponteiros, ponteiro para ponteiro, passagem por valor e por endereço, heap dinâmico, strings, `char **`, structs, grafo, BFS na grade, bitwise, ponteiros para função e callbacks, C avançado, Data-Oriented Design e threads: a trilha tem 144 etapas (120 missões + 24 campos).
- [x] Catálogo da API no F4, gerado da própria tabela do jogo, e fichas de memória, ações, leitura do mundo e eventos `on_`.
- [x] `explain`/`inspect` no terminal: cartão de qualquer palavra da API, com teste que exige todas.
- [x] Ponte explícita entre a pilha em vetor e a pilha no mural.
- [x] Exemplos inválidos de `shared()` corrigidos, com teste que os impede de voltar.
- [x] Dicas da Arena com limite por dificuldade e bloqueio em batalha e run.
- [x] Modo turbo na Arena (patamares de 60 e 200 turnos/s, preservando os antigos).
- [~] Dicas progressivas de cinco níveis: conceito, estratégia, API, algoritmo e implementação. A grade compacta mantém 36 colunas de texto para a ajuda e separa a assinatura da dica quando necessário. Falta avaliar a leitura com jogadores.
- [x] Documentação contextual no editor: catálogo, ajuda por palavra, assinatura ao digitar (Arena e RatStudio), destaque da função do exercício na RatStudio e aviso de indisponibilidade. O aviso (`word_notice` em `word_help.c`) explica a palavra da API que a modalidade não tem: na RatStudio só existem `ler()`, a biblioteca C e o que a missão define; na Arena, as palavras de um módulo que a run ainda não pegou (`session_locks`). Nome declarado pelo próprio programa não vira aviso (`complete_declared`), e `test_notice` cobre os casos.
- [x] Fichas completas da API: o cartão e o catálogo cobrem as 245 palavras com ajuda básica, e o cartão diz onde a palavra é usada (`WordUse`) e de que módulo vem. As categorias pedidas (colônia, obras, equipamentos, feitiços, armadilhas e run) têm por dentro e veja também, e exemplo onde ele ensina algo; `test_examples` compila todos os exemplos e `test_api_costs` confere os preços.
- [x] Metadados da API numa fonte só: as tabelas por assunto em `src/arena/words_*.c`, reunidas por `api_words.c`, alimentam o destaque e o autocompletar (`bot_words`), a ajuda (`word_help` e `word_help_basic`), as fichas (`word_card`) e o catálogo do F4. `api_words_complete`, `bot_words_complete` e os testes de `test_player`/`test_materials` cobrem as 245 palavras; o catálogo agora traz ajuda para todas e o paginador deixou de cortar páginas em 200 linhas.
- [x] Validação de custos da API contra o código: `test_api_costs` confere nos dois idiomas cada palavra com preço contra `arena_cost`, `arena_item_cost`, `trap_cost`, `spell_price` e `arena_research_cost`; `test_written_costs` liga os números escritos nas fichas ao comportamento e às constantes do código (memória, mural, calor, ninho, graus, direções, espécies, manutenção do arquivo, aumento do feitiço, período da manutenção, reparo e descanso).
- [x] Todas as telas ajustam a grade à janela, de 100 × 30 a 144 × 48, incluindo o monitor, a preparação da partida, a bancada, a liga e o replay importado; as cartas da run ficam no centro. A RatStudio admite a partir de 80 × 30.
- [~] Balanceamento das seis condições: 900 pares em três mapas por tamanho. No 12 × 12, território passou de 8 para 22 vitórias, economia de 19 para 27 e limite de 193 para 175. Desperdício por mil subiu de 40,69 para 40,76 no 12 × 12 e de 28,57 para 28,66 no 64 × 64. Repetir com mais sementes.
- [~] Visualização de memória no RatMonitor: mural e memória individual com alterações marcadas, e a última leitura e a última escrita de cada turno (local e mural) com o rato responsável; a tecla V alterna vetor local, pilha e fila na aba de tropas. L mostra até 256 acessos na sessão e C retorna à origem. Replay e retomada não reconstroem o histórico inteiro.
- [~] Pilha antes de DFS em rede, fila antes de BFS em busca e custos positivos em pesos e estrela. Falta avaliar a progressão com jogadores.

## P2: maturidade

- [x] save.ini em texto com versão, verificação de integridade e migração na gravação. match 5 grava campos em texto com checksum, reproduz as decisões e restaura as memórias. As versões 1 a 4 são lidas campo a campo (`match_old.c`), sem depender da ABI. Migração ao gravar novamente. `old_saves` lê arquivos do formato antigo em x86-64 e, na CI, em ARM de 32 bits e s390x (big-endian) emulados.
- [x] Ctrl+J exporta a partida finalizada em F1. Ctrl+I abre o replay selado do perfil fora de runs e ensaios. O roteiro 15 verifica navegação e volta à partida original.
- [x] Debugger e profiler: watchpoints por linha e por região de memória (marcada com Shift+W no monitor, limpa com Shift+X), memória marcada, mural, e o profiler conta chamadas e alocações de heap por função, com filtros por alocação e por custo.
- [~] A RatVM aceita short, long de 32 bits, float e double finitos, argumentos e retornos de struct e union por valor, `goto`, ponteiros para função em variáveis, vetores, campos e parâmetros, macros variádicas e continuação de diretivas. Faltam `long long` e o operador vírgula fora do `for`. Limites em [C17.md](C17.md).
- [x] F7 preserva os 200 primeiros passos e até 56 amostras recentes, uma a cada 16 passos. Teste de laço longo verifica ordem, início e proximidade do fim.
- [x] Bancada para runs inteiras: a última run terminada é repetida em outros mapas com o código, as tarefas e os módulos de cada rodada, contra a run anterior ou contra o código da rodada 1 (`run_script.c`, `test_bench`, roteiro 45).
- [x] Exercícios sobre os eventos de mudança do mapa: o campo `rodadas` ensina `event()` numa rodada de interferência, em que as buscas calam e o ninho e o depósito têm de ser guardados; `test_trail` confere que o programa inicial perde e a solução vence.
- [ ] Decidir com gente jogando: equipamento no valor final da colônia.

## P3 / fora de escopo agora

- [ ] Multiplayer e torneios assíncronos.
- [~] RatKernel / sistema operacional educacional: inicia no QEMU com 22 funções do jogador, pelo próprio bootloader, rola a tela, para com uma mensagem de pânico, atende o relógio e o teclado, reparte a própria memória, com paginação, reveza tarefas e atende comandos num shell. As etapas planejadas estão prontas. O que falta decidir e testar com jogadores está no [roadmap](ROADMAP.md#f6-ratkernel-checklist).
- [ ] Integração com *The Rats in the (seg)Fault*.
- [ ] Survival, Resource Wars e Optimization Trials.

## Notas

- O repositório é público desde 19/12/2026, e a CI voltou a rodar em todas as verificações.
- O que precisa de pessoas: playtests, decisões de preço e ritmo, clareza para iniciantes e sessões gráficas de várias horas.
