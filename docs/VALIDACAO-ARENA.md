# RatOS | Revisão do balanceamento

## Primeiras batalhas e dificuldade, com o programa inicial (25/12/2026)

Uma revisão apontou 41% de partidas no limite nas primeiras batalhas e 45% de vitórias do programa inicial no Avançado, sem dizer o cenário. `tools/balance.c` aceita agora `exemplo` no campo `SAMPLE`: o programa que vem com o jogo, sem mexer, contra os dez perfis. Nenhuma regra mudou.

```sh
./build/balance csv 2 12 0 24 tools/players 10 2 1 0 exemplo   # Avançado, 12 × 12, campo
```

| Mapa | Dificuldade | Partidas | O inicial vence | No limite | Mediana de turnos |
| --- | --- | ---: | ---: | ---: | ---: |
| 12 × 12 | Iniciante | 720 | 75,0% | 36,4% | 139 |
| 12 × 12 | Intermediário | 720 | 38,9% | 32,8% | 138 |
| 12 × 12 | Avançado | 720 | 36,2% | 32,2% | 138 |
| 12 × 12 | Purista | 720 | 39,4% | 32,6% | 137 |
| 32 × 32 | Iniciante | 60 | 33,3% | 50,0% | 300 |
| 32 × 32 | Intermediário | 60 | 11,7% | 18,3% | 223 |
| 32 × 32 | Avançado | 60 | 5,0% | 21,7% | 219 |
| 32 × 32 | Purista | 60 | 6,7% | 21,7% | 218 |

No 12 × 12 são os três terrenos com as sementes 1 a 24; no 32 × 32, campo com as sementes 1 a 6. O ritmo é o normal, sem falhas.

- **Os números apontados aparecem em amostras pequenas.** O Iniciante em cavernas chega a 41,2% no limite (240 partidas). O Avançado dá 45% nas 20 partidas das duas primeiras sementes em campo e 39% em 240.
- **A duração não é o problema.** No 12 × 12, a metade das partidas passa do turno 137 e o limite é 150: chegar a ele custa poucos turnos a mais. A regra da reta final continua como está.
- **No 12 × 12, a dificuldade só separa o Iniciante dos outros.** Do Intermediário ao Purista o resultado é o mesmo, porque o programa da rival é igual e ela já erra pouco. No Avançado, 63% das vitórias do inicial são por território, e 70% dessas saem nos 20 turnos finais. Nelas, ele tem em média 5,4 ratos, contra 2,9 da rival.

**Ajuste testado e descartado:** no 12 × 12, a rival gastar os bytes em operários a partir do turno 100 e ocupar setores a partir do 124. Das 17 variantes medidas nas sementes de ajuste, foi a que mais ajudou a rival sem levar claramente mais partidas ao limite. Em 720 partidas novas (sementes 201 a 224), as vitórias do inicial só caíram de 42,2% para 39,4%, o limite ficou em 36,9%, e soluções de capítulos da história passaram a perder.

**Vantagem de bytes para a rival, medida e não aplicada** (Avançado, 12 × 12, três terrenos). É o espelho dos 8 bytes que o jogador ganha no Iniciante. As mesmas partidas nas três linhas: sementes 1 a 24 e 201 a 212 para o inicial, 1 a 8 e 201 a 204 para os outros.

| Bytes a mais | Inicial vence (1.080) | No limite | Sábia vence (360) | Construtora vence (360) |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 38,5% | 35,0% | 59,2% | 59,7% |
| 8 | 34,3% | 31,8% | 55,0% | 51,7% |
| 16 | 25,6% | 27,6% | 40,0% | 43,9% |

O inicial muda bastante com as sementes: sem bytes a mais, vence 36,2% nas 1 a 24 e 43,1% nas 201 a 212. O Purista não foi medido com bytes a mais.

**Decisão do Lorenzo (25/12/2026):** o começo continua igual para os dois lados.

São bots contra bots. O programa inicial não representa uma pessoa.

## Rivais que executam o próprio plano (23/12/2026)

Os planos dos rivais já pediam fazenda, quartel e monumento, mas a colônia típica da 12 × 12 terminava com 2 a 4 ratos e parava no segundo ou terceiro passo. A causa estava na execução, não nas regras, que continuam iguais.

**Defeitos corrigidos**

1. **O rato carregado se perdia na volta.** Sem cartografia, `walk_to` anda por tentativa. Em 1.732 entregas na 12 × 12, o caminho mais curto tinha em média 3,1 passos e a volta levava 8,3 turnos; agora leva 5,5. `trilha.c` guarda no mural a distância até os dois ninhos e a corrige a cada passo.
2. **O preço da obra escolhida era gasto em ratos e pesquisa.** A obra era abandonada depois de 22 turnos. Agora o valor fica guardado.
3. **A colônia com menos de três operários não se recuperava.** Agora ela busca comida e recruta antes de voltar às obras.

**Mudanças de estratégia:** com um monumento rival de pé, a obra ainda não começada dá lugar ao quartel. Muralha (32 × 32 e 64 × 64) e Engenheira (32 × 32) fazem a segunda fazenda antes do monumento, e a Muralha também a oficina. Cartógrafa e Saqueadora adiantam a segunda fazenda na 12 × 12. A Aranha faz o quartel antes do laboratório e só reserva sucata na 12 × 12. A Coletora cresce até seis ratos na 64 × 64.

**Sementes que não foram usadas no ajuste, 2.400 partidas por versão e tamanho**

| Medida | 12 × 12 antes | depois | 32 × 32 antes | depois | 64 × 64 antes | depois |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Partidas no limite | 30,2% | 21,9% | 21,9% | 14,2% | 12,5% | 10,8% |
| Vitórias por força | 17,5% | 16,0% | 12,2% | 11,0% | 5,7% | 5,8% |
| Vitórias por monumento | 5,9% | 14,7% | 21,7% | 15,9% | 19,2% | 17,3% |
| Vitórias por economia | 5,8% | 9,5% | 13,3% | 22,3% | 21,2% | 26,8% |
| Colônias com segunda fazenda | 10,2% | 20,1% | 26,3% | 48,7% | 40,7% | 48,5% |
| Colônias com quartel | 31,0% | 35,1% | 37,2% | 39,5% | 36,1% | 38,7% |
| Soldados recrutados por colônia | 0,37 | 0,49 | 1,08 | 1,18 | 1,65 | 1,57 |
| Dano a obras e ninhos por colônia | 3,11 | 3,24 | 3,86 | 3,83 | 2,06 | 1,85 |

Sementes 6101 a 6124, 6201 a 6224 e 6301 a 6324. Nenhum perfil além da Distraída teve erro de programa.

**Vitórias por perfil (%), nas mesmas sementes**

| Perfil | 12 × 12 antes | depois | 32 × 32 antes | depois | 64 × 64 antes | depois |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Distraída | 36 | 29 | 15 | 10 | 15 | 14 |
| Coletora | 65 | 65 | 53 | 54 | 47 | 55 |
| Muralha | 53 | 58 | 53 | 53 | 70 | 67 |
| Enxame | 59 | 53 | 61 | 61 | 50 | 49 |
| Aranha | 53 | 48 | 38 | 35 | 49 | 50 |
| Saqueadora | 59 | 57 | 54 | 54 | 50 | 49 |
| Cartógrafa | 32 | 45 | 52 | 47 | 77 | 66 |
| Engenheira | 51 | 58 | 62 | 65 | 38 | 46 |
| Parasita | 45 | 48 | 54 | 60 | 47 | 50 |
| Oráculo | 43 | 39 | 53 | 60 | 57 | 53 |

**Contra os programas de exemplo de jogador** (12 × 12, Intermediário, 180 partidas cada): Aprendiz 65% → 67%, Construtora 74% → 69%, Escultora 73% → 64%, Sábia 73% → 74%.

**O que continua:** a força quase não mudou. Há um pouco mais de quartéis, mas na 12 × 12 os ninhos ainda terminam as partidas do limite com cerca de 39 de 40 pontos. Atacar em dupla e juntar mais operários antes do ataque não ajudaram, e adiantar a segunda fazenda do Enxame e da Parasita levou os dois a 68% de vitórias. Aumentar a força deve exigir mexer em custo, vida ou dano, que são regras.

## Reta final da 12 × 12 (23/12/2026)

Regra 5 das batalhas livres: nos 20 turnos finais do mapa 12 × 12, a sequência de território também conta com 4 setores, desde que a rival tenha menos. Continuam sendo 6 turnos seguidos, e 5 setores valem a partida inteira. Os mapas 32 × 32 e 64 × 64, a campanha e as runs não mudam. Partidas e replays gravados com a regra 4 continuam com ela.

| Partidas que chegam ao limite | Regra 4 | Regra 5 | Mesmo vencedor |
| --- | ---: | ---: | ---: |
| Ajuste, sementes 4101 a 4124 (2.400) | 45,8% | 27,2% | 86% |
| Reserva 12 × 12, sementes 5101 a 5112 (1.200) | 41,8% | 23,7% | 85% |
| Sementes novas, 6101 a 6124 (2.400) | 51,1% | 30,2% | 87% |

A última coluna olha só as partidas que antes iam ao limite. Os bots não leem a contagem de território, então cada partida é igual nas duas regras até o turno em que acaba. As variantes foram avaliadas sobre a mesma gravação, e a escolhida foi conferida jogando de novo as 2.400 de ajuste (654 no limite).

**Outras alavancas, nas mesmas 2.400 de ajuste (45,8%):** um turno de tolerância na sequência, 44,0%; três, 41,8%; obra que segura o setor, 45,7%; maioria de ocupantes, 45,0%; monumento em 20 turnos, 45,1%; economia com uma fazenda por 15 turnos, 39,7%; 4 turnos de território em vez de 6, 36,0%; 4 setores a partida inteira, 4,5%, com metade das partidas encerrada até o turno 55.

**Bots, em 1.200 partidas (51,3% sem mudança):** segunda fazenda a partir do turno 30, 48,1%; só nos perfis econômicos, 47,2%, com a Parasita em 66% de vitórias; monumento tardio, 50,8% a 55,0%; quartel no turno 60, 58,8%; um operário guardando setor, 52,5%.

**O que muda no equilíbrio (ajuste):** território passa de 22% para 42% dos finais. Vitórias da Oráculo vão de 55% para 49%, da Cartógrafa de 39% para 33% e da Distraída de 29% para 35%. Na reserva, Cartógrafa e Oráculo ficam em 29% e 35%. São bots contra bots: falta ver com pessoas.

## Por que a 12 × 12 chega ao limite de turnos (23/12/2026)

Diagnóstico sem mudança de regra, feito com `tools/stalemate.c` e `tools/stalemate.py`. São as 24 configurações 12 × 12 da matriz de ajuste (sementes 4101 a 4124), com os dez perfis nas duas posições: 2.400 partidas. A ferramenta joga a partida normal e anota, turno a turno, até onde cada colônia foi em cada caminho de vitória. O mesmo programa deu os mesmos números antes e depois da divisão do código em módulos.

```sh
cmake --build build --target stalemate
python3 tools/stalemate.py build/stalemate
```

**Resultado:** 1.098 partidas (45,8%) terminam no turno 150 e são decididas pelo valor da colônia. As outras acabam por território (518), força (421), economia (144), monumento (135) e saber (84).

| O que acontece nas 1.098 partidas do limite | Partidas | % |
| --- | ---: | ---: |
| A contagem de território começou pelo menos uma vez | 730 | 66,5 |
| Melhor sequência de território: 0 / 1 / 2 / 3 / 4 / 5 turnos (são precisos 6) | 368 / 136 / 187 / 174 / 130 / 103 | |
| Monumento de pé no fim, sem os turnos de espera completos | 52 | 4,7 |
| Monumento ainda em obra | 43 | 3,9 |
| Economia: produção pedida alcançada em algum turno | 922 | 84,0 |
| Economia: estoque de 18 bytes em algum turno | 405 | 36,9 |
| Economia: duas fazendas em algum turno | 155 | 14,1 |
| Economia: as três condições no mesmo turno | 18 | 1,6 |

### Causas

1. **O território oscila (causa principal).** Um setor só conta para quem está sozinho nele (`control()` em `src/arena/victory.c`). Em 12 × 12 cada setor tem 4 × 4 casas, e um rato de passagem basta para tirar o setor da conta dos dois lados. A sequência de cinco setores começa em dois terços dessas partidas e sempre se quebra antes do sexto turno.
2. **Ninguém ameaça o ninho.** No fim, os ninhos têm em média 39,5 de 40 pontos, e o dano causado por lado é 1,4, contra 4,4 nas partidas decididas. Há em média 0,25 quartel por colônia. Os perfis de referência brigam por comida no centro e quase não montam ataque.
3. **A economia para por falta da segunda fazenda.** A produção exigida é alcançada em 84% das partidas do limite. Só 14% chegam a ter duas fazendas, e estoque, produção e fazendas quase nunca coincidem.
4. **O monumento começa tarde.** Em menos de 9% dessas partidas há um monumento de pé ou em obra no fim.

### O que não é a causa

- **Falta de tempo, na maior parte.** Dando turnos extras só para o diagnóstico, 695 das 1.098 (63%) continuam sem decisão com mais 60 turnos, e 404 (37%) com mais 150. O vencedor é o mesmo em 849 (77%) e em 740 (67%).
- **Um terreno, um ritmo ou as falhas, sozinhos.** A taxa fica entre 43% e 50% por terreno, 43% e 54% por ritmo, e vai de 44% para 48% com as falhas ligadas.
- **Um perfil só.** Todos os perfis passam de 30%: de 32% (Saqueadora) a 59% (Distraída).
- **A dificuldade ajuda no Iniciante** (28,5%), em que a rival erra mais. Nos outros níveis fica entre 44% e 61%.

**Decisão nesse diagnóstico:** as regras, os preços e os prazos ficaram como estavam. O impasse vem do encontro da regra do setor exclusivo com perfis que investem pouco em força, na segunda fazenda e em monumento. Mudar qualquer um dos dois altera o balanceamento de todos os tamanhos, e as medidas são de bots contra bots. O que falta saber é se partidas de pessoas no 12 × 12 também terminam por valor, e isso depende do playtest. As duas alavancas a medir primeiro, se for o caso, são a segunda fazenda dos perfis econômicos e a tolerância de um turno na sequência de território.

## Rodada ampliada de 10.800 partidas e revalidação `--beta` (22/12/2026)

Esta rodada valida os ajustes de balanceamento dos rivais integrados em `b96c4dd` (verificados byte a byte com o binário atual `build/balance`) contra a base anterior (`c6c3f09` / pré-PR #96), preservando intactas todas as regras centrais da Arena, custos de unidades/obras, condições de vitória e o orçamento de 1.000 passos da RatVM.

### Metodologia e amostragem

- **Matriz principal (10.800 partidas pareadas por versão):** 108 configurações × 100 partidas (90 confrontos ordenados entre perfis distintos em ambas as posições + 10 espelhos por configuração), cobrindo 12 × 12, 32 × 32 e 64 × 64 (3.600 partidas por tamanho), Planície / Cavernas / Ruínas, ritmos Calmo / Normal / Intenso, falhas desligadas e ligadas, e quatro dificuldades (sendo 5.400 partidas no **Purista**, sem bônus de dificuldade).
- **Sementes de ajuste vs. reserva inédita (holdout):** 7.200 partidas em sementes `4xxx` e **3.600 partidas em sementes inéditas `5xxx`** reservadas exclusivamente para validação.
- **Revalidação da matriz `--beta` (2.400 partidas):** mesmas 24 configurações e sementes da rodada anterior (`210`, `211`, `1997`, `2081`, `3111`–`3114`).

```sh
cmake --build build --target balance
python3 -B tools/championship.py build/balance tools/players build/beta-head --beta --jobs $(nproc)
python3 tools/analyze_campaign.py build/campaign-before build/campaign-current
python3 tools/analyze_campaign.py build/beta-head
```

### Resultados por tamanho de mapa (10.800 partidas pareadas: Antes → Depois)

| Recorte | Partidas | Média turnos | Mediana | P95 | No limite | Valor | Força | Monumento | Saber | Economia | Território | Empates |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| **Todos (Antes)** | 10.800 | 207,41 | 162,0 | 493 | 3.526 (32,6%) | 32,6% | 11,7% | 11,5% | 16,2% | 14,0% | 14,0% | 59 |
| **Todos (Depois)** | 10.800 | **194,14** | **150,0** | **481** | **2.825 (26,2%)** | **26,0%** | 12,3% | **15,3%** | 15,6% | 13,3% | **17,4%** | 69 |
| 12 × 12 (Antes) | 3.600 | 127,52 | 150,0 | 150 | 2.030 (56,4%) | 56,2% | 15,4% | 3,5% | 2,2% | 5,0% | 17,7% | 44 |
| **12 × 12 (Depois)** | 3.600 | **120,28** | **138,5** | 150 | **1.612 (44,8%)** | **44,4%** | **18,2%** | **5,4%** | **3,3%** | **6,3%** | **22,2%** | 37 |
| 32 × 32 (Antes) | 3.600 | 210,11 | 204,0 | 300 | 971 (27,0%) | 27,0% | 12,9% | 11,8% | 20,9% | 16,9% | 10,5% | 8 |
| **32 × 32 (Depois)** | 3.600 | **189,89** | **175,0** | 300 | **700 (19,4%)** | **19,3%** | 12,9% | **21,4%** | 19,7% | 13,2% | **13,4%** | 23 |
| 64 × 64 (Antes) | 3.600 | 284,60 | 249,0 | 500 | 525 (14,6%) | 14,5% | 6,8% | 19,2% | 25,5% | 20,2% | 13,8% | 7 |
| **64 × 64 (Depois)** | 3.600 | **272,26** | **245,0** | 500 | **513 (14,2%)** | **14,2%** | 5,8% | 19,2% | 23,9% | 20,5% | **16,4%** | 9 |
| Holdout `5xxx` (Antes) | 3.600 | 210,54 | 172,5 | 478 | 1.222 (33,9%) | 33,8% | 10,8% | 11,6% | 17,1% | 13,0% | 13,7% | 31 |
| **Holdout `5xxx` (Depois)** | 3.600 | **193,34** | **150,0** | **440** | **919 (25,5%)** | **25,4%** | **12,4%** | **15,1%** | 16,0% | 13,5% | **17,6%** | 17 |

### Simetria de posição no Purista (5.400 partidas sem bônus de dificuldade)

- **Purista 32 × 32 (n = 1.800):** Antes `51,4% casa vs. 48,3% fora` → Depois **`49,5% casa (891) vs. 49,4% fora (889)`** (20 empates).
- **Purista 64 × 64 (n = 1.800):** Antes `46,9% casa vs. 52,9% fora` → Depois **`49,6% casa (893) vs. 50,1% fora (901)`** (6 empates).
- **Purista 12 × 12 (n = 1.800):** Antes `44,2% casa vs. 54,6% fora` → Depois **`45,9% casa (826) vs. 53,1% fora (956)`** (18 empates; `at_limit` caiu de `55,8%` para `43,1%`, Monumento subiu de `4,2%` para `7,4%` e Economia de `4,6%` para `7,2%`).

### Taxas de vitória por perfil (10.800 partidas: Antes → Depois)

Todos os 9 perfis competitivos ficaram dentro da faixa experimental de **40–60%** no agregado (`45,74%` a `58,80%`), no Purista (`45,19%` a `58,70%`) e na reserva inédita `5xxx` (`45,69%` a `59,03%`), preservando a Distraída como perfil didático imperfeito:

| Perfil | Antes (%) | Depois (%) | 12 × 12 (%) | 32 × 32 (%) | 64 × 64 (%) | Purista (%) | Holdout (%) | Desperdício/1k | Fome/1k | Passos/RT | `step_errors` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Distraída *(didática)* | 22,22 | 20,32 | 30,00 | 15,83 | 15,14 | 17,41 | 21,81 | 23,38 | 0,14 | 227,3 | **0** *(antes 1.856; `delib` = 55.874)* |
| Coletora | 58,10 | **53,33** | 63,06 | 48,19 | 48,75 | 55,00 | 52,22 | 26,95 | 0,08 | 245,8 | **0** *(antes 10)* |
| Muralha | 52,73 | **55,60** | 46,53 | 53,33 | 66,94 | 56,11 | 57,78 | 56,88 | 0,11 | 256,8 | 0 |
| Enxame | 57,82 | **58,80** | 59,44 | 63,75 | 53,19 | 58,70 | 59,03 | 23,00 | 0,64 | 239,8 | 0 |
| Aranha | 46,30 | **45,74** | 53,19 | 35,14 | 48,89 | 45,19 | 45,69 | 50,86 | 0,19 | 254,7 | 0 |
| Saqueadora | 51,25 | **53,15** | 58,19 | 51,67 | 49,58 | 53,89 | 51,81 | 23,68 | 0,68 | 244,7 | 0 |
| Cartógrafa | 58,33 | **53,70** | 38,19 | 52,64 | 70,28 | 52,41 | 52,64 | 34,26 | 0,86 | 251,6 | 0 |
| Engenheira | 39,91 | **50,56** | 47,36 | 64,17 | 40,14 | 52,13 | 49,31 | **42,39** *(antes 84,07)* | 0,10 | 256,0 | 0 |
| Parasita | 50,88 | **51,71** | 48,06 | 56,81 | 50,28 | 51,11 | 53,33 | 24,05 | 0,60 | 246,9 | 0 |
| Oráculo | 59,72 | **53,89** | 50,83 | 55,28 | 55,56 | 53,98 | 54,03 | 34,26 | 0,53 | 257,7 | 0 |

### Revalidação da matriz `--beta` (2.400 partidas: `c6c3f09` → `b96c4dd`)

| Lado do mapa | Partidas | Média turnos | Mediana | P95 | No limite | Valor | Força | Monumento | Saber | Economia | Território | Empates |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 12 × 12 | 800 | 127,61 | 150,0 | 150 | 427 (53,4%) | 420 | 125 | 49 | 21 | 63 | 122 | 8 |
| 32 × 32 | 800 | 185,28 | 171,0 | 300 | 144 (18,0%) | 144 | 100 | 220 | 166 | 97 | 73 | 12 |
| 64 × 64 | 800 | 254,92 | 230,5 | 500 | 93 (11,6%) | 93 | 44 | 158 | 204 | 180 | 121 | 0 |
| **Todos** | **2.400** | **189,27** | **150,0** | **394** | **664 (27,7%)** | **657** | **269** | **427** | **391** | **340** | **316** | **20** |

Na matriz `--beta`, os esgotamentos de orçamento de passos (`step_errors`) caíram de **250 para 0** (incluindo a correção definitiva do caso reproduzível da Parasita na semente `3112`), preservando as 12.056 falhas didáticas deliberadas da Distraída.

### Custo computacional, fome e desperdício (10.800 partidas)

- **Passos da RatVM por rato ativo/turno:** `236,84` → `246,73` (+4,2%, amplamente abaixo do teto de 1.000 passos).
- **Esgotamentos de orçamento (`step_errors`):** `1.866` (`10` fora da Distraída) → **`0` em todas as 10.800 partidas** (e **`0` nas 2.400 de `--beta`**).
- **Fome por 1.000 ratos-turno:** `0,44` → `0,40`.
- **Bloqueios e recusas por 1.000 ratos-turno:** `36,81` → **`32,63`** (com a Engenheira reduzindo seu desperdício pela metade: `84,07` → `42,39/1k`).

### Alterações realizadas e justificativas

1. **Guarda de orçamento computacional (`src/arena/rival_parts.c`, `src/arena/rivals.c`):** adição de checagens `steps_left() > 360/320/140/80` nas varreduras em anel e em `walk_to`, garantindo que os bots interrompam a busca antes de estourar o limite de 1.000 passos e sempre concluam uma ação no turno. Eliminou 100% dos `step_errors` acidentais (incluindo Parasita/seed `3112` e Coletora).
2. **Espelhamento de orientação por ninho (`src/arena/rival_parts.c`, `src/arena/rivals.c`):** `find_beside`, `walk_to`, `explore` e busca em anel agora invertem a ordem de varredura e o desempate de `slot = (my_id() - 1) / 2` quando `nest_x() >= map_width() / 2`, zerando o viés posicional estrutural em 32 × 32 e 64 × 64 (Purista `49,5%/49,4%` e `49,6%/50,1%`).
3. **Conversão econômica e redução de desperdício (`src/arena/rivals.c`):** limiar explícito para perfis econômicos (`Coletora`, `Aranha`, `Parasita` em 12 × 12) preservarem estoque após 2 fazendas para fechar vitória por Economia, correção de desperdício de obras da `Engenheira` (+10,65 pp de vitória) e teto populacional de soldados em 64 × 64 (`pop_cap = 7`).

### Limitações residuais e pendências de playtest humano

- **Impasses em 12 × 12:** `at_limit` caiu 11,6 pp na matriz de 10.800 jogos (`56,4%` → `44,8%`; Purista `43,1%`), com crescimento de Monumento (`3,5%` → `5,4%`) e Saber (`2,2%` → `3,3%`), sem alterar constantes das regras (`MONUMENT_HOLDS`, `BASE_WORK` e ciclo de fazendas). A taxa continua acima da meta aspiracional de 25–35% porque 150 turnos em mapas compactos mantêm disputas acirradas pelo centro.
- **Assimetria residual em 12 × 12 Purista:** melhorou (`44,2%/54,6%` → `45,9%/53,1%`), mas ainda mostra leve vantagem para a colônia visitante em mapas 12 × 12 devido à ordem de contato inicial.
- **Força em 64 × 64:** permanece moderada (`5,8%`, contra `6,8%` antes), refletindo o custo de deslocamento de tropas em mapas extensos onde Saber (`23,9%`), Economia (`20,5%`) e Monumento (`19,2%`) dominam naturalmente.
- **Amostras sintéticas:** todas as métricas acima são confrontos entre os 10 bots de referência; validação com programas escritos por jogadores humanos continua pendente.

---

## Rodada de beta de 22/12/2026 (referência anterior `c6c3f09`)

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
- Um save real `match 1` do núcleo anterior foi reproduzido até o turno 100 com o mesmo hash `89416431`. A validação cobre o layout local. Desde 24/12/2026 a leitura não depende da arquitetura (teste `old_saves`). A migração não garante que uma IA interna atualizada tome as mesmas decisões futuras.
- Compilação Linux C17 com avisos como erros. CTest passou nas suítes unitária e diferencial, com 63.756 verificações na execução final do núcleo. Passaram também os três testes do comparador, 26 roteiros da interface e 14 verificações gráficas da CI. A suíte instrumentada com ASan e UBSan passou durante a implementação e o teste novo foi executado novamente com esses sanitizadores. Windows não foi testado.
