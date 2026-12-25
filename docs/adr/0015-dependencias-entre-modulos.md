# 0015. Dependências entre os módulos

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** estrutura

## Contexto

O projeto cresceu por módulos: RatStudio, Arena, História, Catálogo, Rat Memories, RatKernel. Todos compartilham saves, progresso, manual e sugestões. Sem uma direção combinada, cada módulo novo passa a conhecer todos os outros.

A leitura dos `#include` de `src/`, em 24/12/2026 (commit `ab096db`), mostrou dois ciclos grandes: `core` com `arena` (24 inclusões de ida, 45 de volta) e `core` com `memories` (5 e 26). `core/` tinha a base (arquivos, textos, saves) e também o que fica em cima das partidas e do progresso.

## Decisão

**Regras que toda mudança deve manter.** `tools/archcheck.py` confere todas, no teste `architecture` do CTest:

1. A raylib só aparece em `main.c`, `app/`, `fx/`, `scenes/` e `term/render.*`.
2. O que fica em `ratos_core` não inclui `app/`, `fx/` nem `scenes/`.
3. `vm/` só inclui `core/i18n.h`, para as mensagens de erro.
4. `term/` não inclui outro módulo.
5. `memlab/` só inclui `memories/native_names.h`.
6. `kernel/`, na raiz do repositório, não inclui nada de `src/`.
7. Um cabeçalho `*_parts.h` divide um módulo em arquivos e é interno a ele.
8. Nenhum arquivo inclui a si mesmo por meio de outros. O ciclo abaixo é entre pastas, não entre arquivos.
9. Os cabeçalhos do sistema operacional só aparecem em `core/files.c`, `core/process.c`, `core/saves.c` e `memlab/os.c`, e só `core/process.c` inicia outro programa.
10. `vm/` e `arena/` não leem o relógio nem usam `rand()`: uma partida refeita precisa dar o mesmo resultado.
11. Todo módulo que guarda algo do save aberto tem uma função `x_forget`, e `scenes/game.c` chama todas quando outro save abre.
12. Todo `.c` de `src/` pertence a um alvo do CMake.
13. As pastas formam camadas, de baixo para cima: `term`, `vm` e `core`; `arena` e `memories`, que não se conhecem; `story`; `progress`; `battle`; `guide` e `shell`; e as telas. Uma pasta só inclui as que estão abaixo dela, conforme a tabela `LAYERS`, e a própria tabela não pode ter ciclo.

**Como os dois ciclos grandes foram desfeitos** (25/12/2026). O que dependia da Arena ou do Rat Memories saiu de `core/` para uma pasta com um assunto só: `story/`, `progress/`, `battle/` e `guide/`. Três pontos pediram mais do que mover:

- `core/saves.c` conhecia os arquivos de todos os módulos. Agora `saves_init` recebe a lista, que está em `progress/save_files.c`. Ela é um parâmetro obrigatório porque um arquivo fora da lista ficaria para trás quando o save fosse apagado.
- `core/cases.*` separou de `campaign_parts.h` as entradas de teste que o Rat Memories também usa.
- `core/text.*` tomou o lugar de uma função interna do bot que uma tela usava.

**Dívida conhecida**, medida em número de inclusões:

| Ciclo | Ida | Volta | Motivo |
| --- | ---: | ---: | --- |
| `app` e `scenes` | 3 | 64 | a apresentação da janela consulta a tela atual |

Um ciclo listado aqui não pode crescer: `LAYER_DEBTS` e `PARTS_DEBTS`, em `tools/archcheck.py`, nomeiam cada exceção, e o teste falha com uma nova ou com uma que já foi paga e continua na lista.

## Consequências

**A favor**

- Dá para testar o núcleo, a VM e a simulação sem a janela.
- Um módulo novo sabe onde se encaixar.
- Uma mudança que quebra uma regra falha na CI, com o arquivo e o motivo.

**O preço**

- `vm` e `core` ainda se conhecem dos dois lados: a VM lê os textos em `core/i18n.h`, a única porta permitida.
- `core/` ainda junta a base com as missões, o Catálogo e a rádio.
- Uma ferramenta que abre saves precisa passar `save_file_name` a `saves_init`.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Uma biblioteca do CMake por módulo | O teste `architecture` já aponta o arquivo e o motivo, sem dividir a compilação |
| Aceitar os ciclos como desenho | Tiraria o sentido das outras regras |

## No código

- `tools/archcheck.py`: as regras e as exceções
- `tests/test_archcheck.py`: cada regra pega um exemplo que a quebra
- `CMakeLists.txt`: a lista de `ratos_core`
- [Diagrama dos módulos](../ARQUITETURA.md#módulos-e-dependências)
