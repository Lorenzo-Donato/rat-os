# 0001. C17, raylib e um núcleo sem janela

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** plataforma

## Contexto

O jogo ensina C, roda em Windows e Linux e precisa de testes que passem em máquinas sem placa de vídeo. As regras (missões, simulação, saves) mudam muito mais do que a forma de abrir uma janela.

## Decisão

O jogo é escrito em C17, sem extensões do compilador (`CMAKE_C_EXTENSIONS OFF`), com CMake. O código se divide em dois alvos:

- `ratos_core`, uma biblioteca estática com regras, conteúdo, RatVM, simulação e síntese de áudio. Não usa raylib.
- `ratos`, o executável, com janela, telas, CRT e saída de som. É o único que liga com a raylib, fixada na versão 6.2.

Com `-DRATOS_BUILD_GAME=OFF`, o núcleo e os testes compilam sem raylib e sem rede.

## Consequências

**A favor**

- A suíte unitária roda sem janela, em qualquer máquina.
- `ratvm` e as ferramentas de balanceamento usam o mesmo núcleo do jogo, sem copiar regras.
- O jogador recebe um executável que não depende de instalação de bibliotecas. No Windows, até o runtime de C vai junto.

**O preço**

- Todo arquivo-fonte é listado à mão no `CMakeLists.txt`.
- Nada em `ratos_core` pode usar um tipo da raylib, nem por conveniência.
- Memória e strings são geridas à mão, o que exige os sanitizadores do [ADR 0014](0014-camadas-de-teste.md).

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Um motor de jogos (Godot, Unity) | A tela é uma grade de texto e a RatVM precisa ser em C; o motor pesaria mais do que ajudaria |
| Um alvo só, com raylib em tudo | Os testes passariam a exigir janela ou uma imitação da raylib |
| C++ | O código deixaria de ser um exemplo da linguagem que o jogo ensina |

## No código

- `CMakeLists.txt`: os alvos `ratos_core` e `ratos`
- `.github/workflows/ci.yml`: o trabalho `headless` compila e testa sem rede
