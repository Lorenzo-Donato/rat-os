# Desenvolvimento

Como compilar, testar, empacotar e publicar o RatOS. A organização do código está em [Arquitetura](ARQUITETURA.md), e o motivo das escolhas, nos [ADRs](adr/README.md).

## Compilar

Requisitos: CMake 3.20 ou mais novo, um compilador C17 (GCC, Clang ou MSVC), git e acesso à rede na primeira configuração, quando o CMake baixa a raylib 6.2.

**Linux** (Debian e Ubuntu):

```sh
sudo apt install build-essential cmake git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build -j
./build/ratos
```

**macOS** (Xcode Command Line Tools e CMake, com `brew install cmake`):

```sh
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

**Sem janela:** sem a raylib, sem rede e sem os pacotes de X11, dá para compilar e testar o núcleo, a RatVM (`ratvm`) e as ferramentas de balanceamento. Ficam de fora o executável `ratos` e o jemalloc do laboratório nativo.

```sh
cmake -S . -B build-headless -DRATOS_BUILD_GAME=OFF
cmake --build build-headless -j
ctest --test-dir build-headless
```

| Opção do CMake | Padrão | Efeito |
| --- | --- | --- |
| `RATOS_BUILD_GAME` | `ON` | compila a janela do jogo; `OFF` dispensa raylib e rede |
| `RATOS_USE_SYSTEM_RAYLIB` | `OFF` | usa a raylib 6.2 já instalada, em vez de baixar |
| `RATOS_BUILD_TESTS` | `ON` | compila os testes |
| `RATOS_JEMALLOC` | `ON` | baixa o jemalloc do laboratório nativo; só vale com a janela e a raylib baixada |
| `RATOS_WERROR` | `OFF` | trata avisos como erros, como faz a CI |

## Testar

```sh
ctest --test-dir build --output-on-failure         # no Windows, acrescente -C Release
xvfb-run -a ./tests/play.sh ./build/ratos          # joga com teclas reais; no Linux, sem tela
python3 -B tools/doccheck.py                       # confere a documentação contra o código
```

O CTest não abre janela. O que cada camada cobre, as sessões longas e os limites da evidência estão em [Validação automatizada](VALIDACAO.md).

## Linha de comando do jogo

| Opção | Efeito |
| --- | --- |
| `--version` | mostra a versão e sai |
| `--lang en` | escolhe o idioma |
| `--no-crt`, `--crt 1\|2\|3`, `--crt-always` | desliga o efeito CRT, escolhe a intensidade ou não o suaviza ao ler código |
| `--reduce-motion`, `--high-contrast`, `--no-audio` | acessibilidade e som |
| `--data PASTA`, `--no-save` | usa outra pasta de dados, ou nenhuma |
| `--scene boot\|title\|desk\|studio\|arena\|memories` | começa em uma tela |
| `--grid 80x30`, `--grid 144x48` | fixa a grade; 80 colunas só servem à RatStudio |

Para testes e capturas:

| Opção | Efeito |
| --- | --- |
| `--frames N --screenshot arquivo.png` | roda N quadros com relógio fixo de 60 por segundo e salva o último |
| `--dump-grid arquivo.txt` | grava a tela como texto, sem mostrar a janela |
| `--boot-time S` | começa o boot em S segundos |
| `--mission ID`, `--view mission\|memory\|campaign`, `--step N` | abre a RatStudio em uma missão, uma visão e um passo |
| `--field ID`, `--workspace ops\|code\|diag\|docs`, `--turns N` | abre a Arena em um campo e um espaço, depois de N turnos |
| `--title new\|load\|options`, `--tutorial N` | abre nessas telas |
| `--script arquivo.txt` | joga sozinho, com teclas de verdade |
| `--record ARQUIVO` | grava cada quadro (RGBA cru, 60 por segundo) e o som em `ARQUIVO.wav`; com um FIFO, o ffmpeg faz o vídeo na hora |

Um roteiro aperta teclas (`key Ctrl+S`, `type texto`, `wait quadros`) e confere a tela (`expect texto`, `absent texto`, `until texto`). `slow N` digita em ritmo de gente. Roteiros e capturas com número fixo de quadros usam 100 × 30 por padrão. Há exemplos em `tests/play`.

## Acrescentar conteúdo

O conteúdo são tabelas em C, com os textos em português e inglês lado a lado ([ADR 0010](adr/0010-conteudo-como-dados.md)). Os testes cobram o que faltar.

| Para acrescentar | Mexa em |
| --- | --- |
| Uma missão | `src/core/campaign_*.c` e `teaching_*.c` do assunto, as cinco dicas em `src/guide/ladder_*.c`, `src/guide/trail.c`, `src/guide/topics.c` e a matriz de [TREINO.md](TREINO.md) |
| Um campo da Arena | `src/arena/field_*.c`, `src/guide/trail.c`, `src/guide/topics.c`, as cinco dicas em `src/guide/ladder_fields.c` e a matriz de [TREINO.md](TREINO.md) |
| Um problema do Catálogo | `src/core/catalog_*.c`, `src/guide/ladder_problems.c`, `src/guide/topics.c` e [CATALOGO.md](CATALOGO.md), que diz o que pode ser trazido de outros lugares |
| Um exercício do Rat Memories | a tabela do capítulo, `src/guide/ladder_memories.c` e as contagens; o passo a passo está em [MEMORIAS.md](MEMORIAS.md#onde-fica-no-código) |
| Uma palavra da API da Arena | `src/arena/words_*.c` e o `bot_api_*.c` do assunto |
| Uma peça do RatKernel | os quatro lugares descritos em [KERNEL.md](KERNEL.md#o-código) |
| Uma faixa da RAT-FM | [AUDIO-PIPELINE.md](AUDIO-PIPELINE.md) e [AUDIO-PROVENANCE.md](AUDIO-PROVENANCE.md) |

O `id` de uma missão, campo, problema ou exercício dá nome ao arquivo do save. Depois de publicado, ele não muda.

## Empacotar

`scripts/build-local.sh` (Linux e macOS) e `scripts/build-local.ps1` (Windows) compilam, testam, empacotam, rodam o smoke test e gravam tudo em `dist/out`, com `SHA256SUMS.txt`. Precisam de Python 3. O instalador exige o [Inno Setup 6](https://jrsoftware.org/isdl.php); sem ele, o script avisa e segue. O AppImage exige `curl`, ou `APPIMAGETOOL=` com o caminho da ferramenta.

```sh
scripts/build-local.sh [--skip-tests] [--no-appimage]
powershell -File scripts\build-local.ps1 [-SkipTests] [-NoInstaller]
```

| Peça | Onde |
| --- | --- |
| versão, em um lugar só | `project(RatOS VERSION x.y.z)` no `CMakeLists.txt`; vai para `ratos --version`, os metadados do `.exe` e o nome dos arquivos |
| pasta portátil, `.zip`, `.tar.gz` e somas | `scripts/package.py` |
| instalador do Windows | `packaging/windows/ratos.iss` e `ratos.rc.in` (ícone e versão do `.exe`) |
| AppImage, `.desktop` e menu | `packaging/linux/` |
| `RatOS.app` e imagem de disco | `packaging/macos/`. O app serve para Apple Silicon e Intel, e a versão mais antiga do macOS está em `CMAKE_OSX_DEPLOYMENT_TARGET`. A assinatura é local (ad hoc): sem um certificado da Apple em `SIGN_IDENTITY`, o macOS pede confirmação na primeira vez |
| ícones | `tools/make_icons.py` gera `assets/icons/*` e `src/app/icon_data.h`; as saídas são versionadas |
| smoke test dos pacotes | `scripts/smoke_test.py`, com os programas de `tests/smoke/` |
| `cmake --install build --prefix DIR` | instala `ratos`, `ratvm`, `memlab`, documentação e licenças |

Para conferir um download, use `sha256sum -c SHA256SUMS.txt --ignore-missing` no Linux, `shasum -a 256 arquivo` no macOS ou `Get-FileHash arquivo -Algorithm SHA256` no Windows.

## Integração contínua

O `ci.yml` roda a cada push na `main` e a cada PR. Ele chama o `package.yml`, que gera os mesmos arquivos de uma publicação e testa cada um: o smoke test compila e roda código de jogador a partir de outro diretório, e o instalador do Windows é instalado, testado e desinstalado, conferindo que `%APPDATA%\RatOS` sobrevive. O app do Mac é compilado e jogado em um Apple Silicon, e o mesmo arquivo é jogado de novo em um Intel. O diagrama está em [Arquitetura](ARQUITETURA.md#integração-contínua-e-publicação).

## Publicar uma versão

1. Aumente a versão no `CMakeLists.txt` e faça o commit. Um beta usa a versão que ele antecede.
2. Crie e envie a tag: `git tag vX.Y.Z && git push origin vX.Y.Z`. A de um beta é `vX.Y.Z-beta.N`, e a de um candidato, `vX.Y.Z-rc.N`.
3. O `release.yml` recusa a tag se ela não bater com o `CMakeLists.txt`. Se bater, gera os cinco arquivos e o `SHA256SUMS.txt` e os publica no GitHub Releases, com notas automáticas.

Uma tag com sufixo sai marcada como pré-lançamento, e o sufixo entra no nome dos arquivos. Dentro do jogo aparece só `X.Y.Z`. Os betas 1 e 2 foram publicados à mão, porque a conferência ainda não aceitava o sufixo.

## Ferramentas

| Arquivo | Para quê |
| --- | --- |
| `tools/ratvm.c` | a RatVM na linha de comando, usada na comparação diferencial |
| `tools/balance.c`, `tools/players/` | mede as batalhas do modo livre com programas que jogam; `tools/compare.py antes.csv depois.csv` compara duas versões |
| `tools/runs.c` | mede as runs: quem escreve uma vez contra quem escreve a cada rodada |
| `tools/soak.py`, `soak_single.py`, `soak.ps1` | sessões longas |
| `tools/ost_export.c`, `scripts/export_ost.sh` | exporta a trilha sonora e mede o volume |
| `tools/psf2c.py` | converte fontes de console PSF em C |
| `tools/doccheck.py` | confere links, contagens e a referência da RatVM |

O protocolo das simulações está em [FRONTIER.md](FRONTIER.md#campeonatos), e os resultados, em [VALIDACAO-ARENA.md](VALIDACAO-ARENA.md).
