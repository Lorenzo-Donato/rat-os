# 0014. Testes em camadas, da VM ao pacote

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** qualidade

## Contexto

Um erro na RatVM ensina C errado. Um erro na gravação perde progresso. Um erro no empacotamento só aparece no computador do jogador. Nenhum tipo de teste cobre os três.

## Decisão

Cada risco tem a sua camada, e todas rodam na CI a cada PR:

| Risco | Camada |
| --- | --- |
| Regras e conteúdo | suíte unitária, sem janela |
| Fidelidade ao C | comparação com GCC e Clang, em programas fixos e gerados |
| Telas e fluxo | roteiros que apertam teclas e leem a grade |
| Memória do próprio jogo | ASan e UBSan na suíte e nos roteiros |
| Saves | falhas de disco injetadas, processos mortos e outras arquiteturas |
| Kernel | inicialização no QEMU, com a tela conferida |
| Distribuição | smoke test de cada pacote, com instalação e desinstalação |
| Documentação | links, contagens e referência da RatVM contra o código |

## Consequências

**A favor**

- Uma publicação usa os mesmos passos que todo PR já percorreu.
- Os roteiros testam o jogo de verdade, sem imitações.
- A documentação falha no CTest quando fica para trás.

**O preço**

- A CI demora e depende de Xvfb, QEMU e OpenGL por software.
- Mudar um texto da tela pode quebrar um roteiro.
- Nada disso substitui playtests: ritmo, clareza e diversão continuam sem evidência.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Só testes unitários | Não pegariam erros de tela, de pacote nem de fidelidade ao C |
| Comparar capturas de tela | Quebram com qualquer ajuste visual; a grade em texto diz o que mudou |

## No código

- [VALIDACAO.md](../VALIDACAO.md): o que cada camada cobre
- `tests/`, `tools/doccheck.py` e `.github/workflows/`
