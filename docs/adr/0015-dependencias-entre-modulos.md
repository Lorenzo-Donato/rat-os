# 0015. Dependências entre os módulos

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** estrutura

## Contexto

O projeto cresceu por módulos: RatStudio, Arena, História, Catálogo, Rat Memories, RatKernel. Todos compartilham saves, progresso, manual e sugestões. Sem uma direção combinada, cada módulo novo passa a conhecer todos os outros.

A leitura dos `#include` de `src/`, em 24/12/2026 (commit `ab096db`), mostra o que já se sustenta e o que não.

## Decisão

**Regras que toda mudança deve manter.** O código já cumpre as seis primeiras; a sétima tem duas exceções:

1. A raylib só aparece em `main.c`, `app/`, `fx/`, `scenes/` e `term/render.*`.
2. `core/`, `arena/`, `memories/`, `kernel/`, `shell/` e `vm/` não incluem `app/`, `fx/` nem `scenes/`.
3. `vm/` só inclui `core/i18n.h`, para as mensagens de erro.
4. `term/` não inclui outro módulo.
5. `memlab/` só inclui `memories/native_names.h`.
6. `kernel/`, na raiz do repositório, não inclui nada de `src/`.
7. Um cabeçalho `*_parts.h` divide um módulo em arquivos e é interno a ele.

**Dívida conhecida**, medida em número de inclusões:

| Ciclo | Ida | Volta | Motivo |
| --- | ---: | ---: | --- |
| `core` e `arena` | 24 | 45 | `core` tem a base (arquivos, textos, projeto) e também o que fica em torno das batalhas (`battles`, `conquest`, `league`, `bench`) |
| `core` e `memories` | 5 | 26 | manual, rota, assuntos e saves leem o progresso do Rat Memories |
| `app` e `scenes` | 3 | 64 | a apresentação da janela consulta a tela atual |

A regra 7 tem duas exceções hoje: 15 arquivos de `memories/` usam `core/campaign_parts.h`, e `scenes/drill/panel.c` usa `arena/bot_parts.h`.

Um ciclo listado aqui não deve crescer. O caminho indicado para desfazer o maior é separar de `core/` o que depende de `arena/`.

## Consequências

**A favor**

- Dá para testar o núcleo, a VM e a simulação sem a janela.
- Um módulo novo sabe onde se encaixar.
- As regras são simples de conferir por script, a partir dos `#include`.

**O preço**

- Enquanto os ciclos existirem, `core`, `arena` e `memories` só compilam juntos, em uma biblioteca só.
- `core/` acumula responsabilidades diferentes, e o nome não ajuda a dizer o que cabe ali.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Uma biblioteca do CMake por módulo | É o melhor guarda para as regras, mas os ciclos de hoje a impedem |
| Aceitar os ciclos como desenho | Tiraria o sentido das outras regras |

## No código

- `CMakeLists.txt`: a lista de `ratos_core`
- [Diagrama dos módulos](../ARQUITETURA.md#módulos-e-dependências)
