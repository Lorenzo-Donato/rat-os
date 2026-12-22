# RatOS | Revisão do balanceamento

## Rodada de beta de 22/12/2026

A referência é o código local em `c6c3f09`. A rodada usa `tools/championship.py --beta`, com 24 configurações de modo livre. Cada uma inclui 90 jogos entre perfis diferentes, com as duas ordens de cada par, e 10 jogos de um perfil contra ele mesmo. As sementes 210, 211, 1997 e 2081 repetem os cenários puristas. A matriz acrescenta 3111 (iniciante), 3112 (avançado), 3113 (intermediário) e 3114 (purista). As duas últimas foram reservadas para conferência. Há planície, cavernas e ruínas, falhas ligadas e desligadas, sempre no ritmo 2. Cada semente fixa uma combinação. Isso limita o que se pode atribuir a cada fator.

```sh
cmake --build build --target balance
python3 -B tools/championship.py build/balance tools/players build/rodada-a --beta --jobs 5
python3 -B tools/championship.py build/balance tools/players build/rodada-b --beta --jobs 5
python3 -B tools/compare.py build/rodada-a build/rodada-b --by-size
```

As duas primeiras coletas deram arquivos idênticos. Uma terceira execução após mudar a RatVM manteve os resultados. Na coleta que acrescentou `step_errors`, foram conferidos os 2.400 identificadores e todos os valores anteriores. Houve igualdade também nos campos comuns aos 800 jogos de referência de `--frontier`. As repetições verificam determinismo e não aumentam a amostra.

| Lado do mapa | Partidas | Média de turnos | Mediana | P95 | No limite | Valor | Força | Monumento | Saber | Economia | Território | Empates |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 12 | 800 | 130,14 | 150 | 150 | 473 | 467 | 126 | 14 | 32 | 42 | 119 | 12 |
| 32 | 800 | 208,64 | 204 | 300 | 191 | 189 | 117 | 142 | 161 | 118 | 73 | 3 |
| 64 | 800 | 274,38 | 248 | 500 | 96 | 96 | 58 | 162 | 209 | 178 | 97 | 2 |
| Todos | 2.400 | 204,39 | 164,5 | 436 | 760 | 752 | 301 | 318 | 402 | 338 | 289 | 17 |

O motivo registrado inclui os empates. Encerrar no último turno pode coincidir com uma condição diferente de valor. A primeira posição venceu 1.280 vezes e a segunda 1.103. Nos 600 jogos de 210/211 foram 262 e 333, com cinco empates. Em 1997/2081 foram 271 e 322, com sete empates. Na reserva houve 350 e 248, com dois empates. Os bônus das dificuldades e os mapas mudam junto com a semente.

| Perfil | Vitórias / 480 lados | % | Mínimo a máximo por semente (%) | Vitórias na reserva / 120 |
| --- | ---: | ---: | ---: | ---: |
| Distraída | 119 | 24,79 | 11,67 a 43,33 | 23 |
| Coletora | 264 | 55,00 | 50,00 a 60,00 | 65 |
| Muralha | 291 | 60,62 | 48,33 a 81,67 | 60 |
| Enxame | 259 | 53,96 | 41,67 a 65,00 | 66 |
| Aranha | 207 | 43,12 | 31,67 a 55,00 | 56 |
| Saqueadora | 263 | 54,79 | 50,00 a 63,33 | 71 |
| Cartógrafa | 270 | 56,25 | 45,00 a 60,00 | 70 |
| Engenheira | 198 | 41,25 | 33,33 a 50,00 | 51 |
| Parasita | 230 | 47,92 | 36,67 a 60,00 | 59 |
| Oráculo | 282 | 58,75 | 41,67 a 70,00 | 77 |

Cada perfil ocupa 60 lados por semente ao reunir os três tamanhos. A faixa mostra variação observada. Não é um intervalo de confiança. A Muralha lidera no conjunto, mas cai para 60/120 na reserva. Em 12 × 12, 59,1% das partidas atingem o limite e só 14 terminam por monumento. Convém revisar esses resultados em mais mapas com a mesma dificuldade antes de mexer em preço, alcance ou prazo. As regras foram preservadas.

### Falhas e recursos

Dos 13.062 eventos de erro, 12.812 vieram de acesso fora do vetor em `slip` da Distraída. Os outros 250 foram esgotamentos do orçamento de passos, sendo 1, 105 e 144 nos tamanhos 12, 32 e 64. A Distraída respondeu por 249 deles. O evento da Parasita foi reproduzido no turno 102, rato 4, em `lib.c` linha 120 do projeto simulado, com limite de 1.000 passos. Para repetir, use `build/balance csv 2 12 2 1 tools/players 10 2 3112 1 rival:8` e filtre home 3 e away 8. Nenhum erro ficou sem classificação. O contador de acessos deliberados cobre o erro específico da função de treino. Vazamentos intencionais têm outra mecânica.

A média foi de 230,82 passos por rato ativo por turno. Houve 34,85 bloqueios e recusas por mil turnos de rato, 1.995 eventos de fome, 261.264 unidades coletadas, 197.652 produzidas, 482.435 gastas, 16.546 eventos de construção, 803 de reparo e 595 de destruição de estruturas. Uma execução sem pedido de ação pode ser intencional. O CSV separa inatividade, descanso e recusa. Ao comparar com capturas antigas, métricas ausentes permanecem indisponíveis.

## Medições históricas

> Registro histórico: os números abaixo são da etapa em que foram medidos. O estado atual da validação automatizada está em [VALIDACAO.md](VALIDACAO.md).

A matriz de 1.024 partidas foi repetida após a revisão das rotas, reservas de recrutamento e regras de colmeia. Os quatro adversários originais permaneceram nas duas posições, com as mesmas condições da primeira rodada. A tabela separa as duas etapas para mostrar o custo de cada revisão.

| Indicador | Base 5702035 | Primeira rodada | Revisão |
|---|---:|---:|---:|
| Passos por rato-turno | 390,31 | 460,05 | 269,72 |
| Custo médio por unidade | 3.162,56 | 3.878,09 | 2.203,95 |
| Episódios de fome | 948 | 971 | 716 |
| Mutações | 0 | 9 | 49 |
| Fim no limite | 970 | 635 | 636 |
| Média / mediana / p95 | 167,8 / 150 / 300 | 145,7 / 150 / 237 | 144,29 / 150 / 200 |
| Vitórias em casa / fora / empates | 572 / 435 / 17 | 483 / 524 / 17 | 509 / 505 / 10 |

A navegação descarta vizinhos bloqueados antes de calcular a distância e reutiliza as coordenadas na avaliação das armadilhas. A Parasita registra passagens por setor e investe em uma segunda fazenda nos mapas maiores. A Bancada ganhou comparação por espécie e o monitor preserva a data e os valores da última observação. As colmeias reservam biomassa para desenvolvimento e podem fundar novos núcleos até o limite de locais do mapa.

Ainda há margem para ajustar a competição. Na matriz de quatro perfis, a Coletora venceu 60,94% das participações e nenhuma partida terminou por conhecimento. As métricas são descritivas. O limite foi atingido uma vez a mais que na primeira rodada, com redução na média e no p95. Para reproduzir, consulte [o protocolo](FRONTIER.md#campeonatos).

---

# RatOS | Primeira rodada de validação do modo livre

Registro histórico anterior aos ajustes de navegação, expansão das colmeias e painel de ecologia da Bancada.

Base de comparação `57020351fc12f0515e1bb3f95bf821a538784c50` da `main`. A atualização modifica o simulador C17, os programas RatVM, o monitor, o manual, os testes e as ferramentas locais. O [guia técnico](FRONTIER.md) detalha custos, consultas, callbacks, receitas e comandos de reprodução.

## O que prolongava as partidas

Nos 768 jogos de campo 12 × 12 no intermediário, 742 esgotaram o tempo. Nenhum dos quatro perfis completou pesquisa nesse recorte. A Muralha não concluiu monumentos. O Enxame costumava ter um quartel, mas encerrou apenas 16 partidas pela força. Não houve colocação ou desarme de armadilhas pelos programas. Havia disputa e movimento, mas o investimento raramente virava uma condição de vitória.

A atualização mudou as prioridades de construção, reserva para recrutar, pesquisa, coleta de insumos e ataque. Reduziu os materiais do laboratório e do monumento, ajustou o trabalho e os pontos do monumento, manteve os pontos de vida das obras e aumentou o dano de cerco. Também criou objetivos sustentados de economia e território. Os limites de 150, 300 e 500 turnos foram mantidos. Como os ajustes foram medidos juntos, o efeito isolado de cada mudança permanece desconhecido.

## Resultados pareados

A matriz contém as 16 combinações ordenadas de Distraída, Coletora, Muralha e Enxame em 64 configurações por versão. Foram mantidos seed, dificuldade, terreno, dimensão, ritmo, falhas e posição de cada perfil. As 768 partidas principais usam seeds 1 a 48. As outras 256 variam as condições, incluindo cavernas, ruínas, mapas grandes e as demais dificuldades. Os dois executáveis usam o mesmo coletor CSV com a contagem de mutações desativada na versão anterior.

| Medida | Antes | Depois |
|---|---:|---:|
| Limite no recorte de 160 jogos, seeds 1 a 10 | 156 (97,50%) | 107 (66,88%) |
| Limite em 768 jogos no intermediário 12 × 12 | 742 (96,61%) | 506 (65,89%) |
| Limite no conjunto de 1.024 jogos | 970 (94,73%) | 635 (62,01%) |
| Média de turnos | 167,80 | 145,70 |
| Mediana | 150 | 150 |
| P10 / P90 / P95 | 150 / 150 / 300 | 89 / 150 / 237 |
| Fim por valor / força / monumento | 970 / 45 / 9 | 633 / 150 / 100 |
| Fim por conhecimento / economia / território | 0 / 0 / 0 | 0 / 49 / 92 |
| Vitórias em casa / fora / empates | 572 / 435 / 17 | 483 / 524 / 17 |
| Maior população de uma colônia | 19 | 9 |
| Baixas / ações recusadas ou bloqueadas | 6.522 / 203.593 | 4.944 / 114.580 |
| Materiais entregues, incluindo bytes | 94.502 | 70.451 |
| Unidades coletadas e produzidas por 100 ratos-turno | 11,69 | 12,23 |
| Passos da VM por rato-turno | 390,31 | 460,05 |
| Custo médio por unidade, por colônia e jogo | 3.162,56 | 3.878,09 |
| Ratos-turno com equipamento | 24,39% | 33,76% |
| Peças fabricadas / tecnologias concluídas | 125 / 16 | 437 / 218 |
| Armadilhas colocadas por colônias / desarmes | 0 / 0 | 2.906 / 7.869 |
| Ativações sobre ratos / episódios de fome | 21.052 / 948 | 3.836 / 971 |
| Eventos de surgimento de insetos / mutações | 3.000 / 0 | 1.870 / 9 |

As seeds originais das 160 partidas informadas não estavam disponíveis. O recorte reproduz o cenário, sem alegar os mesmos 96,25%. Duas partidas novas atingiram um objetivo exatamente no último turno. Por isso 635 chegaram ao limite e 633 foram decididas por valor. As contagens acumuladas também caem quando há menos turnos. Os passos da VM medem trabalho do programa, não tempo de CPU.

## Diversidade e posição

Na matriz principal, as taxas de vitória por participação mudaram de 39,06% para 44,14% na Distraída, 57,62% para 59,77% na Coletora, 53,91% para 43,75% na Muralha e 46,09% para 49,02% no Enxame. No recorte purista de 160 jogos, a casa passou de 84 vitórias para 74, a visitante de 74 para 84 e houve dois empates em cada versão. Fora do purista, a dificuldade também afeta a reação da rival. Não é possível atribuir a mudança apenas ao mapa.

Em 200 partidas extras no purista, campo 12 × 12, seeds 1 e 2, os dez perfis jogaram em ambas as posições. A Coletora ganhou 80% das 40 participações. Cartógrafa e Parasita ganharam 30% cada. O Oráculo venceu uma vez pelo saber. O resultado pede mais seeds e ajustes de estratégia, sobretudo na defesa contra a expansão. A equipe de dez não participou da comparação histórica.

No teste separado da Sábia contra a Distraída, em campo no intermediário, seeds 1 a 10 em cada dimensão, o exemplo atualizado venceu 29 de 30. Foram 21 vitórias tecnológicas, uma em 12 × 12 e dez em cada tamanho maior. Antes, o exemplo verificava todos os materiais para qualquer peça e podia interromper a fila. Agora consulta o custo de pesquisa, recolhe sucata por desarme e reserva os insumos de cada receita. Esse teste mostra viabilidade contra uma rival específica. Nenhum dos quatro perfis da matriz principal venceu pelo saber.

## Verificações e limites

- A segunda execução atualizada de 1.024 partidas produziu 24 CSVs idênticos byte a byte. A validação também cobre replay, hash, recarga, névoa, avisos, consumo único de recursos, armadilhas, fim no turno 500 e interrupção das duas novas metas.
- O mapa inicial permaneceu espelhado nas 64 configurações testadas. A busca a partir do ninho alcançou o ninho oposto e todas as fontes de bytes, madeira e sucata. Em 26 mapas havia ao todo 106 células de piso isoladas, sem mudança entre versões.
- Nos primeiros 160 jogos de cada versão, nenhum terminou com 20 turnos seguidos sem movimento, coleta, produção, gasto, baixa, entrega, fabricação ou mudança de vida dos ninhos. Esse indicador não exclui rotas em ciclo, produção passiva ou partidas estrategicamente perdidas.
- O custo por rato-turno aumentou 17,9%. Os erros de script caíram de 11.787 para 9.786 com a Distraída incluída. Nos outros três perfis, subiram de 32 para 63. O crescimento da fome e o custo das verificações táticas merecem investigação. Não houve teste de desempenho em hardware variado.
- O ecossistema usa castas e duas melhorias de colmeia, com expansão do raio de coleta. Não cria novas colmeias no mapa. A adaptação usa pressão, danos e posições observadas. Não há árvore genética completa, aprendizagem persistente ou modelo de rotas comerciais de longo prazo. Cupim e Corruptor compartilham o efeito de deterioração. As receitas usam itens e efeitos existentes. As regras biológicas completas ficam fora das runs e dos exercícios.
- O RatMonitor mostra estoque, sequências e ameaças visíveis. Os eventos alimentam o histórico e os diagnósticos existentes. Ainda não há atribuição causal de cada perda econômica a uma linha de código, histórico persistente de cada colmeia nem análise de todas as métricas por espécie na Bancada.
- Um save real `match 1` do núcleo anterior foi reproduzido até o turno 100 com o mesmo hash `89416431`. A validação cobre o layout local. A migração não garante portabilidade entre arquiteturas, nem que uma IA interna atualizada tome as mesmas decisões futuras.
- Compilação Linux C17 com avisos como erros. CTest passou nas suítes unitária e diferencial, com 63.756 verificações na execução final do núcleo. Passaram também os três testes do comparador, 26 roteiros da interface e 14 verificações gráficas da CI. A suíte instrumentada com ASan e UBSan passou durante a implementação e o teste novo foi executado novamente com esses sanitizadores. Windows não foi testado.
