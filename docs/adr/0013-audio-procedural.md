# 0013. O som é sintetizado, e a música roda na thread de áudio

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** áudio

## Contexto

A trilha sonora toca por horas enquanto se programa. Ela não pode falhar quando a janela perde o foco ou um quadro demora, e a origem de cada faixa precisa ser clara para distribuir o jogo.

## Decisão

A RAT-FM é um sintetizador em C no núcleo (`src/core/radio*.c`), sem arquivos de áudio. `src/fx/music.c` a executa dentro da callback de áudio da raylib. A thread da janela só deixa pedidos em variáveis atômicas, e o motor não aloca memória enquanto toca.

O mesmo motor exporta as faixas sem abrir o jogo, com o mesmo resultado para a mesma semente.

## Consequências

**A favor**

- Arrastar a janela ou um quadro lento não corta a música.
- O pacote não leva áudio de terceiros.
- A síntese é testada sem placa de som.

**O preço**

- Compor uma faixa é escrever dados e código.
- Nada na callback pode alocar, bloquear ou usar estado da janela.
- A qualidade só se confirma ouvindo, o que ainda depende de pessoas.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Arquivos OGG | Pacote maior e licenças para acompanhar, sem a adaptação ao contexto do jogo |
| Gerar o som no laço da janela | Uma pausa na tela viraria um corte no som |

## No código

- `src/core/radio.h` e `src/fx/music.h`
- [AUDIO-PIPELINE.md](../AUDIO-PIPELINE.md) e [AUDIO-PROVENANCE.md](../AUDIO-PROVENANCE.md)
- `tools/ost_export.c`
