# 0007. Uma partida é guardada como as decisões que a formaram

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** simulação

## Contexto

Uma partida chega a centenas de turnos e uma run pode ser interrompida no meio. O jogador quer voltar a qualquer turno, retomar dali, exportar e continuar em outro computador.

## Decisão

Guardam-se o ponto de partida (cenário ou montagem, semente) e as decisões de cada turno (`TurnInput`), e não uma cópia do mundo. Abrir uma partida é jogá-la de novo a partir do começo.

- O arquivo é texto, com versão e soma de verificação.
- Ao carregar, o turno, o resultado e campos do mundo são comparados com os que foram gravados. Se as regras mudaram e o fim não bate, a partida é recusada.
- O replay da tela guarda um ponto a cada 20 turnos, para não refazer tudo a cada passo.

## Consequências

**A favor**

- O arquivo não depende do tamanho de estruturas nem da ordem dos bytes da máquina.
- Replay, retomada, exportação e bancada usam o mesmo registro.
- Uma run nunca é retomada como algo que ela não foi.

**O preço**

- Mudar uma regra invalida partidas em andamento salvas antes.
- Carregar custa o tempo de simular os turnos.
- As versões 1 a 4 do formato pedem um leitor à parte (`match_old.c`).

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Gravar o estado inteiro em binário | Era o que as versões antigas faziam, e prendia o save à plataforma e ao compilador |
| Gravar todos os estados | Arquivos grandes, e o replay não saberia dizer quem decidiu o quê |

## No código

- `src/arena/match.h` e `match_save.c`
- `src/arena/rewind.c`: volta no tempo
- `tests/old_saves.c`: lê formatos antigos em x86-64, ARM de 32 bits e s390x
