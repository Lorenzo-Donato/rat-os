# RatOS

> *Todo byte tem uma história. Todo ponteiro leva a algum lugar.*

RatOS é um jogo para aprender C dentro de um sistema operacional fictício, antigo e meio quebrado, mantido de pé por uma colônia de ratos. Você é o operador da máquina: escreve programas em C de verdade para restaurar subsistemas, investigar falhas de memória e comandar a colônia.

Não é preciso saber programar para começar. O jogo está em português e inglês, para Windows, macOS e Linux.

**[Baixar no itch.io](https://loredonato.itch.io/ratos)** (grátis, pague quanto quiser) · [Ver o trailer](https://youtu.be/ma44abgGbJQ)

**English:** command a colony of rats by writing real C. No compiler needed, and no programming experience either. [Get it for free, on Windows, macOS and Linux,](https://loredonato.itch.io/ratos) or [watch the trailer](https://youtu.be/iLqys_vLtxc).

![R-07 ensinando na RatStudio](docs/img/tutorial.jpg)
![Uma batalha de colônias, com a linha que decidiu o passo do rato](docs/img/batalha.jpg)

## O que há para jogar

| Modo | Comando na mesa | O que é |
| --- | --- | --- |
| RatStudio | `estudio` | Missões curtas, da primeira variável a alocadores, threads e um kernel, com a memória desenhada passo a passo |
| Modo História | `historia` | *Crônicas do Setor 7*, a campanha narrativa |
| Rat Memories | `memorias` | Exercícios só de memória: ponteiros, `malloc`, arenas e um alocador seu |
| Arena | `arena` | Você programa os ratos, e eles agem sozinhos no mapa, um campo por ideia |
| Batalhas | `batalha` | A sua colônia contra outra, cada uma com o seu programa em C |
| Treino da API | `treino-api` | Exercícios rápidos sobre as funções que os ratos entendem |
| Catálogo | `catalogo` | Problemas clássicos de algoritmos |
| RatKernel | `kernel` | Monta um kernel de 32 bits com as suas funções, para iniciar no QEMU |

Nada fica trancado. R-07, o rato que ensina, sugere uma ordem (`rota`), e você segue a que quiser.

## Baixar e instalar

Baixe o arquivo do seu sistema no [itch.io](https://loredonato.itch.io/ratos) ou na página de [Releases](../../releases). O jogo já traz tudo: não é preciso instalar compilador nem biblioteca.

| Sistema | Arquivo | Como abrir |
| --- | --- | --- |
| Windows 10 ou 11 | `...-windows-x64-setup.exe` | Execute o instalador. Ele não pede administrador |
| Windows, sem instalar | `...-windows-x64-portable.zip` | Extraia e abra `ratos.exe` |
| macOS 11 ou mais novo, Apple Silicon e Intel | `...-macos-universal.dmg` | Abra e arraste o RatOS para Aplicativos |
| Linux x86-64 | `...-linux-x86_64.AppImage` | `chmod +x` no arquivo e execute |
| Linux, sem instalar | `...-linux-x64-portable.tar.gz` | Extraia e rode `./ratos` |

É preciso ter OpenGL 3.3 e, no Linux, glibc 2.35 ou mais nova (Ubuntu 22.04 em diante). Os arquivos não têm certificado pago, então o sistema pode mostrar um aviso na primeira vez:

- **Windows:** no SmartScreen, clique em **Mais informações** e em **Executar assim mesmo**.
- **macOS:** abra o RatOS uma vez e feche o aviso. Em **Ajustes do Sistema > Privacidade e Segurança**, aperte **Abrir Mesmo Assim** ([ajuda da Apple](https://support.apple.com/102445)). No macOS 14 ou mais antigo, basta clicar com o botão direito no app e escolher **Abrir**.

## Primeiros passos

1. Na tela inicial, escolha **Tutorial**. São uns cinco minutos, e nada do que se faz ali mexe nos saves.
2. Crie um **Novo jogo**. Você chega à mesa, que é um terminal.
3. Digite `estudio` para abrir a primeira missão. Escreva o programa e aperte **F5** para rodar.
4. Travou? **Ctrl+E** explica a missão, **F12** chama R-07, com tarefas, dicas em cinco níveis e o porquê de cada conta, e **F9** abre o manual em qualquer tela.
5. De volta à mesa, `dica` diz qual é o próximo passo, e `ajuda` lista os comandos.

## Controles essenciais

| Tecla | Ação |
| --- | --- |
| F5 ou Ctrl+Enter | roda o programa |
| Ctrl+E | explica a missão (RatStudio) |
| F7 | mostra a memória (RatStudio) ou anda um turno (Arena) |
| F8 | próxima etapa da trilha |
| F9 | Manual do Operador |
| F12 | R-07: tarefas, dicas, o porquê e o que aconteceu |
| F11 ou Alt+Enter | tela cheia |
| ESC | volta uma tela |

Se as teclas F do seu teclado mudam brilho e volume, use **Ctrl+1 a Ctrl+9** no lugar de F1 a F9. No Mac, **Command** faz o mesmo que Ctrl. Idioma, efeito CRT, contraste, movimento e som ficam em **Configurações**. A lista completa de teclas e comandos está no [guia do jogador](docs/JOGAR.md).

## O seu código e os seus dados

- **O código roda dentro do jogo.** A RatVM, uma máquina virtual própria, interpreta um subconjunto de C17. Ela não acessa seus arquivos nem a rede, e um laço infinito para sozinho. No terminal do jogo, `gcc` e `make` são atalhos dessa máquina, e não o compilador do seu computador. Veja [o que ela aceita e no que difere do GCC](docs/C17.md).
- **O progresso é salvo sozinho** em `%APPDATA%\RatOS`, no Windows, em `~/Library/Application Support/RatOS`, no macOS, ou em `~/.config/ratos`, no Linux. Atualizar ou desinstalar não apaga essa pasta.

## Compilar a partir do código

Com CMake 3.20 ou mais novo, git e um compilador C17:

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

O executável é `build/ratos` no Linux e no macOS e `build\Release\ratos.exe` no Windows. Os pacotes que o Linux precisa, a compilação sem janela, as opções de linha de comando e a publicação de versões estão em [Desenvolvimento](docs/DESENVOLVIMENTO.md).

## Documentação

| Para | Leia |
| --- | --- |
| Jogar | [Guia do jogador](docs/JOGAR.md) e [guia de treino, com a ficha de playtest](docs/TREINO.md) |
| Entender o código | [Arquitetura, com diagramas](docs/ARQUITETURA.md) e [decisões de arquitetura (ADRs)](docs/adr/README.md) |
| Contribuir | [Desenvolvimento](docs/DESENVOLVIMENTO.md) e [validação automatizada](docs/VALIDACAO.md) |
| Saber o estado do projeto | [Prontidão para o beta](BETA_READINESS.md) e [roadmap](docs/ROADMAP.md) |

O [índice da documentação](docs/README.md) lista o resto. O jogo ainda está crescendo: conte o que encontrou em [Issues](https://github.com/Lorenzo-Donato/rat-os/issues), uma página pública.

## Licenças

O RatOS é de Lorenzo Donato e tem [licença própria](https://github.com/Lorenzo-Donato/rat-os/blob/main/LICENSE.txt), em português e inglês. Você pode jogar, gravar vídeos, usar o jogo em aulas, estudar o código e compilá-lo para uso próprio. O código que você escreve no jogo é seu. Redistribuir ou vender o RatOS, ou usar partes dele em outro produto, exige autorização. O código está à vista, mas não é um projeto de código aberto.

O jogo usa [raylib](https://github.com/raysan5/raylib) (zlib/libpng), a fonte Terminus, de Dimitar Toshkov Zhekov (SIL Open Font License 1.1), e, no laboratório nativo, [jemalloc](https://github.com/jemalloc/jemalloc) (BSD de 2 cláusulas). Os textos vão na pasta `licenses/` dos pacotes.
