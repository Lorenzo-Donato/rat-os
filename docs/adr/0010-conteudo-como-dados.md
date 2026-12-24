# 0010. Conteúdo em tabelas de C, com as duas línguas lado a lado

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** conteúdo

## Contexto

O jogo tem centenas de atividades, cada uma com enunciado, dica, código inicial, referência e explicação, em português e inglês. Uma tradução que falta ou um exemplo que não compila precisa aparecer antes de chegar ao jogador.

## Decisão

O conteúdo fica em tabelas `static const`, em arquivos divididos por assunto, compiladas junto com o jogo. Os textos da interface vêm de uma macro (`X(id, pt, en)`), e os das atividades, de campos com uma posição por língua.

Contagens e listas citadas na documentação são conferidas contra essas tabelas.

## Consequências

**A favor**

- Uma tradução ausente fica visível na revisão, e nas tabelas da interface não compila.
- Referências e verificadores são funções C ao lado do enunciado.
- O pacote não tem arquivos de dados para perder ou corromper.
- Os testes percorrem as tabelas e compilam os exemplos.

**O preço**

- Corrigir um texto exige compilar o jogo.
- Quem só escreve ou traduz precisa lidar com strings em C.
- `core/` concentra a maior parte do volume do código, e boa parte dele é texto.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| JSON ou outro formato, lido ao abrir | Pede um leitor, erros só apareceriam em execução, e as referências teriam de viver em outro lugar |
| gettext | Separa as línguas em arquivos, e a falta de uma tradução deixa de aparecer ao lado do original |

## No código

- `src/core/i18n.h` e `src/core/strings/`
- `src/core/campaign_*.c`, `src/memories/*.c` e `src/arena/field_*.c`
- `tools/doccheck.py`: as contagens
