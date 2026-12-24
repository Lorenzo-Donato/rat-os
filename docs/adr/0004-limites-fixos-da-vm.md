# 0004. Limites fixos e erros explicados na RatVM

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** execução

## Contexto

Um programa de iniciante pode pedir memória sem parar ou recursar sem fim. O jogo não pode travar nem crescer junto, e a visão de memória precisa caber na tela.

## Decisão

A RatVM usa vetores de tamanho fixo, com limites declarados em `src/vm/vm.h` (variáveis, células de pilha, blocos do heap, chamadas, arquivos). Passar de um limite é um erro com arquivo, linha e coluna, no formato do GCC, e não uma falha do jogo.

Cada limite aparece em [C17.md](../C17.md), e `tools/doccheck.py` falha se o documento e o código divergirem.

## Consequências

**A favor**

- O consumo de memória da VM é conhecido antes de rodar.
- Erros de recurso têm a mesma forma dos erros de compilação e viram material de ensino.
- A documentação dos limites não envelhece sem que o CTest acuse.

**O preço**

- Programas maiores são recusados mesmo quando são C válido.
- Aumentar um limite muda também o tamanho dos retratos da memória.
- Um erro de compilação interrompe a análise por `longjmp`, e o estado precisa ser zerado em cada compilação.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Memória que cresce conforme o pedido | Adia o erro, e o custo deixa de ser previsível |
| Limitar só o tempo | Não impede que o programa esgote a memória, e o tempo varia de um computador para outro |

## No código

- `src/vm/vm.h`: as constantes `VM_*`
- `src/vm/memory*.c`: pilha, heap, falhas e retratos
