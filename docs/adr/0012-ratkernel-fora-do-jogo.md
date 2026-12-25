# 0012. O jogo monta a pasta do RatKernel, e o jogador compila

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** kernel

## Contexto

A trilha termina com um kernel que usa as funções escritas pelo jogador. Para rodar no QEMU, ele precisa de um compilador de verdade, o que esbarra na regra do [ADR 0003](0003-ratvm.md).

## Decisão

As funções são julgadas na RatVM como qualquer missão. O comando `kernel` escreve uma pasta com elas e com o resto do kernel, que vai embutido no executável, e copia o comando que compila e inicia. Compilar é um passo do jogador, no terminal do computador.

- O kernel é de 32 bits e inicia por Multiboot, direto pelo QEMU. Com as peças `pedido` e `carrega`, a máquina inicia por uma imagem de disco, `ratkernel.img`, com setor de boot e carregador próprios. O carregador entrega ao kernel os mesmos dados do Multiboot, então o kernel é um só.
- Cada peça que falta tem uma versão mínima `weak` em `kernel/spare.c`, então o kernel já liga com as duas primeiras.
- As missões do ato recusam o que precisa de um sistema embaixo (`NEED_FREESTANDING`).
- Um arquivo que o jogador mudou na pasta é dele, e o jogo não o sobrescreve.

## Consequências

**A favor**

- O jogo continua sem executar código do jogador fora da RatVM.
- Cada missão muda algo que se vê no kernel.
- `kernel/` não conhece o jogo e pode ser lido e compilado sozinho.

**O preço**

- O jogador precisa instalar clang, lld e QEMU.
- Uma função aceita na RatVM ainda pode receber um aviso do compilador real.
- O contrato entre as peças e o kernel fica em cabeçalhos que não podem mudar sem uma missão junto.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| O jogo chamar o compilador e o QEMU | Continua em aberto no [roadmap](../ROADMAP.md#f6-ratkernel-checklist); seria mais simples para o jogador, mas muda a regra da fronteira |
| Emular um processador dentro do jogo | Perde o que a etapa quer mostrar: o código rodando fora dele |
| Exigir todas as peças antes de ligar | O resultado só apareceria no fim do ato |

## No código

- `src/kernel/`: a montagem da pasta
- `kernel/`: os fontes, e `cmake/embed.cmake`, que os embute
- `tests/kernel_boot.py`: inicia no QEMU e lê a tela
