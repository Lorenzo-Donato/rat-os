# RatOS

> *Todo byte tem uma história. Todo ponteiro leva a algum lugar.*

RatOS é um jogo educacional de programação em C ambientado dentro de um sistema operacional fictício, antigo e parcialmente corrompido, habitado por uma colônia de ratos digitais. O jogador é o novo operador da máquina: escreve C de verdade para restaurar subsistemas, investigar falhas de memória e entender o computador por dentro.

*Uma máquina obsoleta. Um sistema impossível. Uma colônia de ratos mantendo tudo vivo.*

![Boot do RatOS](docs/img/bios.jpg)
![Logo](docs/img/logo.jpg)
![Terminal, memória do setor 7 e o corredor de dados](docs/img/desk.jpg)

## Estado atual: fase F0 (fundação)

- C17 + [raylib](https://www.raylib.com/) 6.2, build com CMake. A raylib é baixada automaticamente.
- Tudo é uma grade lógica de **100 × 30 células** de 8 × 16 pixels (800 × 480), desenhada com uma fonte bitmap embutida (Terminus, OFL 1.1). Sem arquivos de textura.
- Paleta oficial em índices, com variante de alto contraste.
- Efeito CRT opcional como pós-processamento: persistência do fósforo, brilho, scanlines, curvatura, vinheta e um leve tremor. Desligado, a tela mostra exatamente a mesma informação.
- Sequência de boot animada (BIOS, teste de memória, dispositivos, setor 7 falhando, logo) e uma primeira "mesa": shell provisório, memória do setor 7 se desfazendo e R-07 andando pelo corredor.
- Sons sintetizados na hora (bipes, cliques de tecla, alarme), sem arquivos de áudio.
- Português e inglês desde o primeiro texto.

O roadmap completo está em [docs/ROADMAP.md](docs/ROADMAP.md).

## Compilar e rodar

Requisitos: CMake 3.20+, um compilador C17 (GCC, Clang ou MSVC) e git.

**Linux** (Debian/Ubuntu):

```sh
sudo apt install build-essential cmake git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build -j
./build/ratos
```

**Windows** (Visual Studio 2022 com "Desenvolvimento para desktop com C++"):

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\ratos.exe
```

Testes unitários (não abrem janela): `ctest --test-dir build` (no Windows, acrescente `-C Release`).

## Controles

| Tecla | Ação |
| --- | --- |
| F1 | alterna português e inglês |
| F2 | liga ou desliga o efeito CRT |
| F3 | movimento reduzido (sem piscar, tremer ou cintilar) |
| F4 | alto contraste |
| F11 | tela cheia |
| ESC | sair |

No terminal: `ajuda`, `limpar`, `idioma`, `crt`, `boot`, `sobre`, `sair` (ou os equivalentes em inglês).

## Opções de linha de comando

`--lang en`, `--no-crt`, `--reduce-motion`, `--high-contrast`, `--no-audio`, `--scene boot|desk`.
Para testes automáticos e capturas: `--frames N --screenshot arquivo.png` roda N quadros com relógio fixo de 60 fps e salva o último; `--boot-time S` começa o boot em S segundos.

## Organização

```text
src/
├── main.c              pipeline: cena → grade → textura → CRT → janela
├── app/                configurações e argumentos
├── core/i18n.*         todas as strings, PT e EN lado a lado
├── term/               grade de caracteres, UTF-8, paleta, fonte e renderizador
├── fx/                 efeito CRT (shaders) e sons sintetizados
└── scenes/             boot, mesa do operador e arte ASCII
tests/                  testes unitários sem janela
tools/psf2c.py          converte fontes de console PSF em C
assets/fonts/OFL.txt    licença da fonte Terminus
```

Regra de arquitetura: a grade guarda só informação (glifo, cor da paleta, atributos). Efeitos visuais nunca mudam o conteúdo da grade.

## Licenças de terceiros

- [raylib](https://github.com/raysan5/raylib): zlib/libpng.
- Fonte Terminus, de Dimitar Toshkov Zhekov: SIL Open Font License 1.1 ([assets/fonts/OFL.txt](assets/fonts/OFL.txt)).
