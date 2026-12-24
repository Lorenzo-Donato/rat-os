# 0002. A tela é uma grade de caracteres

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** apresentação

## Contexto

A identidade do jogo é a de um terminal antigo, com brilho de fósforo, linhas de varredura e tremor. Esses efeitos não podem atrapalhar a leitura do código nem esconder informação de quem os desliga.

## Decisão

Toda tela escreve em uma `Grid`: cada célula tem um glifo, dois índices de cor da paleta e atributos. A grade guarda só informação. O renderizador a desenha nítida em uma textura, e o CRT é um pós-processamento opcional sobre ela.

**Regra:** um efeito visual nunca muda o conteúdo da grade.

## Consequências

**A favor**

- Com o CRT desligado, a tela mostra exatamente a mesma informação.
- Os roteiros de teste conferem texto (`expect`) e `--dump-grid` grava a tela sem imagem.
- Alto contraste e movimento reduzido são trocas de paleta e de atributos, sem outra versão das telas.
- A grade cresce de 100 × 30 até 144 × 48 conforme a janela.

**O preço**

- Tudo se alinha a células de 8 × 16 pixels: não há fonte proporcional nem imagem livre.
- Cada tela precisa caber em 100 × 30, nas duas línguas.
- O mouse precisa desfazer a curvatura do CRT para achar a célula (`grid_point`).

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Desenhar cada tela direto com a raylib | Os testes teriam de comparar imagens, e o efeito poderia se misturar à informação |
| Usar o terminal do sistema | Sem controle de fonte, cor, mouse e efeitos; o comportamento mudaria de um sistema para outro |

## No código

- `src/term/grid.h`, `src/term/render.c` e `src/fx/crt.c`
- `src/main.c`: a sequência de um quadro, no comentário do início
