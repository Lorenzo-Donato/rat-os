# 0008. Saves em arquivos de texto verificados, com cópia anterior

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** persistência

## Contexto

Perder progresso é o pior defeito de um jogo de estudo. O processo pode ser morto, o disco pode encher e o jogador pode abrir o save em uma versão mais antiga do jogo.

## Decisão

Cada save é uma pasta com um arquivo por assunto. O progresso é gravado em texto, com uma linha final que soma o resto. Toda gravação passa por um arquivo `.tmp` sincronizado com o disco, guarda o anterior como `.bak` e só então troca o nome.

- A leitura tenta o principal, depois o `.bak` e por fim um `.tmp` íntegro.
- Um arquivo de versão mais nova é preservado e nunca sobrescrito.
- Cada módulo cuida do próprio arquivo. `saves.c` diz onde ele fica e conhece a lista, para apagar um save sem deixar restos.

## Consequências

**A favor**

- Uma queda em qualquer momento da gravação deixa uma versão íntegra.
- O arquivo pode ser lido e entendido por uma pessoa.
- Um módulo novo não muda o formato dos outros.

**O preço**

- Não há garantia de que vários arquivos do mesmo save mudem juntos.
- A soma detecta danos, mas não impede que o jogador edite o próprio progresso.
- Os `id` de missões, campos e exercícios dão nome a arquivos e não podem mudar.
- Os capítulos da História são salvos pela posição, então não podem ser reordenados.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| SQLite | Mais uma dependência, para poucos quilobytes por save |
| Um arquivo binário único | Um dano perderia tudo, e o formato dependeria da plataforma |

## No código

- `src/core/files.c`: gravação, soma e recuperação
- `src/core/saves.c`: as pastas e a lista de arquivos
- `tests/save_faults.py` e `tests/crash_recovery.py`: falhas injetadas e processos mortos
