# RatOS

> *Todo byte tem uma história. Todo ponteiro leva a algum lugar.*

RatOS é um jogo educacional de programação em C ambientado dentro de um sistema operacional fictício, antigo e parcialmente corrompido, habitado por uma colônia de ratos digitais. O jogador é o novo operador da máquina: escreve C de verdade para restaurar subsistemas, investigar falhas de memória e entender o computador por dentro.

*Uma máquina obsoleta. Um sistema impossível. Uma colônia de ratos mantendo tudo vivo.*

![Boot do RatOS](docs/img/bios.jpg)
![Logo](docs/img/logo.jpg)
![Terminal, memória do setor 7 e o corredor de dados](docs/img/desk.jpg)

## Estado atual: campanha dos Atos 1 a 6 (fases F2 a F4)

Na mesa, digite `estudio`. São 15 missões, de variáveis até `malloc` e `free`. O código roda em várias entradas: qualquer solução correta passa, e uma errada recebe a primeira entrada em que falha. O que falta em cada fase está no [roadmap](docs/ROADMAP.md).

| Tecla na RatStudio | Ação |
| --- | --- |
| F5 | roda a missão |
| F6 | lista de missões e o RatBrain, que sugere o próximo passo |
| F7 | visão de memória: pilha, heap e para onde cada ponteiro aponta |
| PgUp / PgDn | anda passo a passo na execução |

### Base


- C17 + [raylib](https://www.raylib.com/) 6.2, build com CMake. A raylib é baixada automaticamente.
- Tudo é uma grade lógica de **100 × 30 células** de 8 × 16 pixels (800 × 480), desenhada com uma fonte bitmap embutida (Terminus, OFL 1.1). Sem arquivos de textura.
- Paleta oficial em índices, com variante de alto contraste.
- Efeito CRT opcional como pós-processamento: persistência do fósforo, brilho, scanlines, curvatura, vinheta e um leve tremor. Desligado, a tela mostra exatamente a mesma informação.
- Sequência de boot animada (BIOS, teste de memória, dispositivos, setor 7 falhando, logo) e uma primeira "mesa": shell provisório, memória do setor 7 se desfazendo e R-07 andando pelo corredor.
- Sons sintetizados na hora (bipes, cliques de tecla, alarme), sem arquivos de áudio.
- Português e inglês desde o primeiro texto.

### Rats: Arena

Na mesa, digite `arena`. Três ratos, um setor com migalhas, paredes e insetos. Você não move os ratos: escreve o programa em C que cada um roda a cada turno. F1 operações, F2 Worktree (arquivos e editor), F3 diagnóstico, F4 documentação. Detalhes, limites e próximos passos em [docs/ARENA.md](docs/ARENA.md).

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
| Ctrl+F1..F4 | o mesmo, em qualquer tela (na Arena, F1..F4 trocam o espaço de trabalho) |
| F11 | tela cheia |
| ESC | sair |

No terminal: `ajuda`, `limpar`, `idioma`, `crt`, `boot`, `sobre`, `estudio`, `arena`, `sair` (ou os equivalentes em inglês), e, sobre o projeto da Arena em `~/arena`: `ls`, `cd`, `pwd`, `tree`, `cat`, `mkdir`, `touch`, `rm [-r]`, `mv`, `build`.

## Opções de linha de comando

`--lang en`, `--no-crt`, `--reduce-motion`, `--high-contrast`, `--no-audio`, `--no-save`, `--scene boot|desk|studio|arena`.
Para testes automáticos e capturas: `--frames N --screenshot arquivo.png` roda N quadros com relógio fixo de 60 fps e salva o último; `--boot-time S` começa o boot em S segundos; `--workspace ops|code|diag|docs` e `--turns N` abrem a Arena num espaço de trabalho depois de N turnos; `--mission ID`, `--view mission|memory|campaign` e `--step N` abrem a RatStudio numa missão, numa visão e num passo da execução; `--dump-grid arquivo.txt` grava a tela como texto, sem mostrar a janela.

## Organização

```text
src/
├── main.c              pipeline: cena → grade → textura → CRT → janela
├── app/                configurações e argumentos
├── core/i18n.*         todas as strings, PT e EN lado a lado
├── core/worktree.*     arquivos de projeto virtuais, caminhos seguros, salvamento atômico
├── core/campaign.c     as missões: textos, entradas e respostas de referência
├── core/mission.*      confere o código do jogador e monta o contraexemplo
├── core/brain.*        RatBrain: domínio, erros recorrentes e sugestões
├── core/farm.*         a fazenda: uma parcela por missão
├── shell/              comandos de arquivos da mesa
├── vm/                 RatVM: subconjunto de C, vários arquivos, API do hospedeiro
├── arena/              Rats: Arena: regras determinísticas, API das tropas, setores
├── term/               grade de caracteres, UTF-8, paleta, fonte e renderizador
├── fx/                 efeito CRT (shaders) e sons sintetizados
└── scenes/             boot, mesa, RatStudio, Arena, editor compartilhado
tests/                  testes unitários sem janela
tools/ratvm.c           RatVM na linha de comando (testes diferenciais)
tools/psf2c.py          converte fontes de console PSF em C
assets/fonts/OFL.txt    licença da fonte Terminus
```

Regra de arquitetura: a grade guarda só informação (glifo, cor da paleta, atributos). Efeitos visuais nunca mudam o conteúdo da grade.

## Licenças de terceiros

- [raylib](https://github.com/raysan5/raylib): zlib/libpng.
- Fonte Terminus, de Dimitar Toshkov Zhekov: SIL Open Font License 1.1 ([assets/fonts/OFL.txt](assets/fonts/OFL.txt)).
