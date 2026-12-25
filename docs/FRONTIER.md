# Rats: Arena | Ecossistema e estratégia

As regras a seguir valem para novas batalhas livres, incluindo liga, Bancada e modo autônomo. A campanha e as runs mantêm suas condições de vitória. Os seis adversários adicionais também têm preferências de módulos nas runs. Os algoritmos completos de combate e oficina descritos aqui são os do modo livre.

## Treino isolado

As quatro oficinas do ato 8 usam as mesmas verificações de recursos, fôlego, construção e ordens da batalha. Cada oficina tem um alvo próprio. O placar do modo livre e a vitória por eliminação ficam fora dessas missões. A última oficina usa uma rodada curta de 12 turnos. A ordem do último turno ainda conta. Veja [treino](TREINO.md).

## Objetivos

A cada turno, `victory_judge` verifica, em ordem, eliminação da colônia ou do ninho, monumento mantido por 30 turnos, conhecimento, território, economia e, no limite, valor. Duas conquistas do mesmo tipo no mesmo turno usam o valor como desempate. O empate em valor é possível. Uma condição completada no último turno ainda conta pela sua causa.

- **Conhecimento** exige as quatro pesquisas e três tipos de item fabricados com ordenação correta em `on_craft`. Achados, desmontes e receitas híbridas não concedem esse mérito. Consulte `research_price(tech)`. O laboratório custa 7 bytes, 1 pedra e 1 sucata. A oficina custa 6 bytes, 2 madeiras, 1 pedra e 1 sucata. Os preços base de pesquisa são 8, 10, 10 e 13 bytes antes da vocação. O valor em pontos das pesquisas continua independente do desconto.
- **Território** exige 5 dos 9 setores por 6 turnos consecutivos. Nos 20 turnos finais do mapa 12 × 12 bastam 4, desde que a rival tenha menos. Partidas salvas antes dessa regra continuam com a anterior. As faixas das bordas medem `largura / 3` e `altura / 3`, com o resto no centro. Ratos vivos e obras prontas, exceto cercas e canos, ocupam setores. Se os dois lados ocupam um setor, nenhum pontua nele. Uma incursão pode zerar a sequência.
- **Economia** exige 2 fazendas prontas, reserva de 24 bytes e produção acumulada mais entregas de bytes de pelo menos `limite / 3`. Em 12 × 12, a reserva cai para 18 e a produção mais entregas precisa alcançar um quarto do limite. Mantenha as três condições por 10 turnos. Gastar para se defender pode interromper a sequência. Cada fazenda existente acrescenta 50% do preço base à nova fazenda, contra 25% nas demais obras sujeitas a acréscimo.
- **Monumento** custa 18 bytes, 6 madeiras, 6 pedras e 3 sucatas antes de descontos. Requer 33 de trabalho e vale 33 pontos. Soldados recebem +2 no ataque ao ninho e +1 contra obras quando o golpe causa dano. A vida do monumento permanece em 36.

## Colmeias e armadilhas

Os mapas de 32 e 64 têm locais de reprodução em pares. O mapa rápido de 12 não tem colmeias fixas. Ainda pode receber insetos em rodadas de praga. Cada colmeia começa com 8 de biomassa. Com insetos vivos, a cada 12 turnos pode consumir 1 byte de um depósito no raio de 5, 7 ou 9 células para obter 2 de biomassa, com teto 16. Preserva o último byte. Reprodução custa 3, respeita o limite populacional do mapa e o intervalo local mínimo de 12 turnos.

Extração próxima e mortes elevam a pressão. Ela cai em 1 a cada 20 turnos. A cada 30 turnos, a colmeia pode investir em um gene se tiver pressão de pelo menos 2 ou biomassa de pelo menos 7. Os dois primeiros níveis ampliam a coleta e fortalecem novos insetos. Um sobrevivente ferido com 14 turnos pode gastar 2 de uma reserva de pelo menos 3 e ganhar +1 de ataque uma vez. A escolha de espécie depende da seed, do turno, do par de colmeias e da pressão local. Em uma invasão recente, a pressão favorece cupins. Sem esse sinal, ela favorece formigas ou aranhas. Com pouca pressão, uma colmeia evoluída pode investir 8 em um novo ninho no local de um inseto vivo, a pelo menos 4 células dos outros ninhos de insetos e 6 das bases. O novo ninho começa com 4 de biomassa. O teto é de quatro ninhos por mapa, já preenchido no 64 × 64. O ecossistema não consulta a força ou o código de nenhum jogador.

| Espécie | Comportamento | Componente | Receita na oficina |
|---|---|---|---|
| `SPIDER` | Espera em emboscada e usa cola | Seda | 2 bytes + 2 madeiras reforçam a próxima `GLUE` com uma ativação extra |
| `TERMITE` | Dano extra em obras e deterioração por `ROT` | Mandíbula | 3 bytes + 1 madeira + 1 sucata dão `BLADE` |
| `BEETLE` | Blindagem, passagem em parede fina e entulho que imobiliza | Quitina | 3 bytes + 2 sucatas dão `ARMOR` |
| `ANT` | Sinaliza alvos próximos a outras castas e usa `THIEF` | Feromônio | 2 bytes + 1 sucata desviam a perseguição por 12 turnos, sem impedir mordidas adjacentes |
| `MOTH` | Alcance de percepção maior e interferência `NOISE` | Antena | 4 bytes + 2 sucatas dão `LAMP` |
| `CORRUPTOR` | Contaminação reversível por `ROT` | Núcleo | 5 bytes + 2 sucatas e `FAST_CLOCK` dão `NOTES` |

As receitas gastam um componente e usam o slot de fabricação de uma oficina livre, onde as regras de campo valem: `hybrid` é recusado fora delas, e a do caderno pede `TECH_CLOCK` (`FAST_CLOCK`). Os itens híbridos são versões de qualidade 2 dos equipamentos existentes. O saque de componente é creditado à colônia que abateu o inseto no combate, limitado a seis por espécie. Equipamentos largados continuam no mapa. `on_item` dá a nota, `hand` transfere o item vestido e `equip` retira do estoque. Cada rato veste uma peça.

Cada armadilha biológica custa 2 de biomassa, tem uma ativação e expira após 18 turnos. Cada inseto espera pelo menos 8 turnos entre colocações. Espécies da mesma facção não as acionam. Contra armadilhas externas, aranhas resistem a cola, besouros a espinhos e corruptores a podridão. Vapor é especialmente eficaz contra aranhas e formigas. Ruído atordoa os insetos, exceto mariposas.

A colônia paga `trap_cost(kind)` em sucata e espera quatro turnos entre colocações. Não pode colocar outra armadilha sua em uma célula ortogonalmente adjacente. O limite simultâneo por facção é 3, 6 ou 10 conforme o tamanho. Armadilhas comuns têm dois usos. Exploradores e lanternas ajudam a detectar. Engenheiros e pedreiros desarmam sem risco. Outros ratos têm uma chance em três de ativar uma armadilha alheia na tentativa. Desarmar rende uma sucata. A corrupção de `ROT` expira em 12 turnos e admite limpeza antecipada.

## Árvore genética

Cada colmeia pode abrir dois ramos. A raiz custa 4 de biomassa e libera uma entre duas especializações exclusivas de custo 3. Sempre sobra pelo menos 1 após a compra. Uma fundação tem prioridade sobre a mutação daquele turno. Colmeias filhas herdam apenas as raízes. A pressão, os sinais locais e a seed do par orientam a seleção. A adaptação individual por ferimento continua independente.

Os números indicam posições de bits, começando em zero. O monitor mostra a máscara hexadecimal após G, ao lado da biomassa B e do último turno visto T.

| Ramo | Raiz | Primeira especialização | Alternativa |
|---|---|---|---|
| Ataque | 0 · +1 ataque ao nascer | 1 · feridos promovidos ganham +2 em vez de +1 | 2 · novos insetos são cupins demolidores |
| Defesa | 3 · +2 vida ao nascer | 4 · +1 blindagem | 5 · recuperação total na promoção |
| Percepção | 6 · +1 alcance | 7 · +2 adicionais | 8 · sinal de formiga dura 10 turnos em vez de 5 |
| Território | 9 · +3 raio de coleta | 10 · +3 raio de patrulha | 11 · intervalo de armadilha cai de 8 para 5 |
| Reprodução | 12 · nascimento custa 2 | 13 · nascimento custa 1 | 14 · fundação custa 6 em vez de 8 |

## Aberturas

A Coletora mede a distância de Manhattan entre o ninho e o depósito de bytes conhecido mais próximo depois da primeira fazenda. Até quatro passos, prioriza a segunda fazenda. Sem alvo conhecido ou em trajetos maiores, constrói um depósito antes. Guarda a decisão no mural até concluir o plano e preserva a reserva limitando o recrutamento com quatro ratos. A Cartógrafa e o Oráculo reservam dois de cada três IDs para materiais, seguram o recrutamento durante a instalação da oficina e alternam mochila, botas e lanterna.

## Aprendizagem entre batalhas

Em partidas livres e autônomas contra um perfil interno, o jogo consulta até 12 resultados do mesmo perfil e tamanho entre as 40 entradas do save. Para cada abertura, soma 2 por vitória do rival, 1 por empate e 0 por derrota, incluindo um empate inicial virtual. A maior média vence, com preferência pela primeira em caso de empate. A abertura padrão segue o plano original. As outras priorizam torre ou segunda fazenda após a primeira fazenda, antes do turno 70, com os mesmos custos e limites. Uma derrota pode levar à exploração de outra abertura.

Cada inseto sobrevivente vota nas raízes da sua colmeia. Somente uma liderança isolada é registrada. Nos quatro resultados mais recentes o voto histórico vale o dobro. A família predominante orienta a primeira escolha sob baixa pressão, sem invasão. A escolha é congelada na configuração inicial. O replay não relê o histórico. Treinos, controle manual, runs, Bancada, liga e torneios automatizados não treinam o modelo. Os torneios partem da abertura padrão.

## RatVM e RatMonitor

O subconjunto de C aceito pela RatVM, com o modelo de memória e os limites, está em [C17.md](C17.md); a validação automatizada, em [VALIDACAO.md](VALIDACAO.md).

| Chamada | Resultado |
|---|---|
| `opening()` | Abertura do rival interno (0 padrão, 1 defesa, 2 expansão). Para o jogador retorna 0 |
| `genes_at(x,y)` | Máscara de 15 bits, zero sem genes e -1 fora da visão. Teste a visibilidade antes de consultar bits |
| `species_at(x,y)` / `hive_at(x,y)` | Espécie ou nível da colmeia mais um. Zero se ausente, -1 sem visão ou fora do mapa |
| `ally_kind(x,y)` / `ally_item(x,y)` | Classe ou equipamento de um aliado visível. Zero se indisponível |
| `components(species)` | Estoque da espécie na própria colônia |
| `hybrid(species)` / `recycle(item)` | Ordem da colônia no mesmo slot de `craft`. A primeira ordem prevalece |
| `studied(item)` | 1 após desmontar uma peça fina desse tipo. A fabricação normal economiza 2 de trabalho e 1 sucata se custava pelo menos 2 |
| `research_price(tech)` / `trap_wait()` | Preço atual da pesquisa e espera antes de nova colocação |
| `controlled()` / `occupation()` / `prosperity()` | Setores exclusivos, sequência territorial e sequência econômica da própria colônia |
| `void on_species(int x,int y,int species)` | Inseto entrou na visão da colônia |
| `void on_component(int species,int total)` | Componente recuperado e novo total em estoque |

Desmontar consome a peça de menor qualidade do estoque. Mochila devolve uma madeira, demais peças devolvem uma sucata. A oficina precisa estar livre. Apenas as peças com receita comum recebem desconto prático. Os avisos chegam no planejamento seguinte, dentro do orçamento normal de eventos. Use `on_round_started`, `on_trap_found`, `on_item_found`, `on_nest_hit` e `on_unit_damaged` para completar a observação. F4 mostra as assinaturas e custos. F3 mostra inventário, tático, custo por função, eventos e ações perdidas. O tático marca cada colmeia com o último turno de observação e mantém em cinza a última leitura quando se perde a visão. H abre o replay. Na Bancada, E alterna o placar com os totais por espécie, armadilhas, desmontagens e receitas híbridas. Avistamentos contam entradas na visão, inclusive se o mesmo inseto reaparecer. A Parasita usa uma grade de 8 × 8 para contar passagens observadas e reavaliar o alvo depois de 12 turnos.

Experimente armazenar as últimas observações com suas datas em uma matriz. Compare BFS com um caminho de custo ponderado por risco, usando uma fila de prioridade. Invalide o caminho quando uma parede se abrir, a posição ficar desatualizada ou uma armadilha aparecer. Compare tempo até a entrega, passos por rato-turno e danos nas mesmas seeds. `route` continua sem otimizar risco. O exemplo [Sábia](../tools/players/sabia.c) combina ordenação, alocação e coleta orientada pela próxima receita.

## Campeonatos

Compile o alvo `balance`. Os comandos partem da raiz do projeto. O executável C17 roda sem janela. O comparador usa apenas a biblioteca padrão do Python 3.

```sh
cmake --build build --target balance
build/balance csv 1 12 0 10 tools/players 4 2 1 0 > matriz.csv
build/balance csv 3 12 0 2 tools/players 10 2 1 0 > dez.csv
build/balance csv 1 32 0 10 tools/players 1 2 1 0 sabia > sabia.csv
python3 tools/championship.py build/balance tools/players depois --jobs 4
python3 tools/compare.py antes depois > comparacao.csv
```

A ordem dos parâmetros é nível (0–3), tamanho (12, 32, 64), terreno (campo 0, cavernas 1, ruínas 2), seeds por confronto, diretório dos exemplos, quantidade de perfis, ritmo (0–3), primeira seed, falhas (0 ou 1) e, opcionalmente, nome do exemplo. Sem exemplo há confronto de cada perfil com todos, incluindo ele mesmo, nas duas posições. `table` continua disponível. A matriz de 1.024 jogos mantém os quatro perfis originais nas duas versões. Para compilar o coletor com o núcleo do commit `5702035`, use a árvore e os exemplos antigos.

```sh
cc -std=c17 -O3 -DRATOS_BASELINE -I"$OLD/src" tools/balance.c "$OLD/build/libratos_core.a" -lm -o balance-old
python3 tools/championship.py ./balance-old "$OLD/tools/players" antes
```

`home` e `away` identificam os perfis de 0 a 9 na ordem da liga. Exemplos recebem IDs negativos de -1 a -4. O programa inicial (`exemplo`) recebe -5. `result` vale 1, 0 ou -1 para vitória, empate ou derrota de quem joga em casa. `way` identifica valor, força, monumento, conhecimento, economia e território, de 0 a 5. `limit` é o limite configurado e pode coincidir com um objetivo no mesmo turno. Os prefixos `a_` e `b_` separam os lados. `active` soma os ratos vivos antes de cada resolução e `worn` soma os que vestiam uma peça. `errors` contabiliza eventos de erro de script, incluindo os erros propositais da Distraída. `waste` soma recusas e bloqueios dos contadores históricos. A Bancada usa a fração de ações individuais perdidas, sem atribuir ordens coletivas a cada rato.

O custo é passos divididos por coleta mais produção. Para comparar com versões antigas, a coleta da colônia soma bytes, madeira e sucata via ação de coleta. Pedra de escavação entra na carga do rato e nas entregas, fora desse denominador. Sem denominador, o valor é `N/A` e fica fora das médias e dos recordes de custo. O jogo mostra inteiros. O comparador usa os quocientes antes do arredondamento e percentis por posto superior. `check` sinaliza aumento de um indicador de risco, sem inferir causalidade. `idle_both` detecta ausência total de coleta e produção dos dois lados. Isso não detecta todo impasse.

## Compatibilidade

O estado novo fica no fim de `Arena`. `match 3` mantém o tamanho de `TurnInput` e de `MatchStart`. Um arquivo `match 1` ou `match 2` com o layout esperado usa as regras anteriores ao reproduzir as ordens e validar o hash. As versões 1 a 4 são lidas campo a campo a partir do layout em que foram gravadas (`match_old.c`), em qualquer arquitetura. A próxima gravação em match 5 usa campos textuais, sem copiar estruturas nativas. Os zeros ambíguos de custo nos históricos antigos são lidos como indisponíveis. As funções da RatVM foram acrescentadas à parte extensível da API. Projetos salvos continuam independentes dos programas internos das rivais.

## Como comparar alterações de estratégia

Guarde um executável de referência e use duas pastas novas. No Windows, após compilar o alvo balance, rode a partir da raiz.

```powershell
python -B tools/championship.py build/balance-before-iteration.exe tools/players build/base --frontier --jobs 4
python -B tools/championship.py build/Release/balance.exe tools/players build/candidato --frontier --jobs 4
python -B tools/compare.py build/base build/candidato --by-size
```

A opção --frontier combina 10 × 10 posições em dois tamanhos e quatro cenários. Inclui espelhos e inverte os lados de cada confronto. Sem a opção, a matriz cobre 1024 partidas com os quatro primeiros perfis. O comparador exige as mesmas chaves e limites. Os campos hunger_per_1000 e waste_per_1000 usam a soma dos turnos ativos de ratos. O campo errors_except_0 exclui só os erros do próprio perfil 0, a Distraída. Erros de quem joga contra ela continuam visíveis. O total errors inclui todos.

O desperdício soma ações bloqueadas e recusas. Os relatórios recentes detalham bloqueios (blocked), falta de fôlego (tired), ocupação (occupied), recursos insuficientes (poor), ordens recusadas (orders), reforço já aplicado (reinforced) e carga misturada (mixed). Uma ordem pode também ter uma dessas causas. Não some as colunas. Cada taxa por mil usa o total de turnos ativos dos ratos.

A coluna rests conta pedidos explícitos de stay(). A taxa waste_and_rests_per_1000 inclui esses descansos como custo adicional para revelar casos em que esperar só substituiu uma recusa. O comparador omite métricas ausentes de uma das versões.

Para observar memória em uma única execução no Windows, use `./tools/soak.ps1 -Seeds 100 -Size 12 -First 5001`. A cada semente são 15 partidas com a Engenheira em pelo menos um dos lados. O script confere a contagem e guarda os CSVs de partidas e de memória em uma pasta nova. Compare o arquivo matches.csv individualmente, pois memory.csv tem outras colunas. As amostras são aproximadamente por segundo e podem perder picos curtos. A medição cobre a simulação sem janela e sem áudio.

### Aberturas em mapas médios e grandes

Em 12 × 12 o Oráculo mantém fazenda, laboratório e oficina. Em 32 × 32 ele começa por fazenda, radar e oficina antes de pesquisar. Em 64 × 64 protege a oficina com uma torre antes de iniciar o laboratório. A resposta a ataques ainda pode alterar essa ordem. A Saqueadora em 32 e 64 recruta um engenheiro após obter um soldado e mantém três sucatas de reserva ao instalar armadilhas. Os custos e as condições de vitória são os mesmos para o jogador.

Para distinguir as rotas de vitória, consulte as linhas como bot_9_wins_knowledge no comparador. O espelho conta duas posições, mas rende uma única vitória se houver vencedor.
