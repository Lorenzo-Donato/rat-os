# Decisões de arquitetura (ADRs)

Um ADR (*Architecture Decision Record*) registra uma decisão que é cara de mudar: o contexto, a escolha, o que ela traz e o que ela custa. Quem chega depois entende por que o código é assim e o que precisa rever antes de mudar.

| ADR | Decisão | Área | Status |
| --- | --- | --- | --- |
| [0001](0001-c17-nucleo-sem-janela.md) | C17, raylib e um núcleo sem janela | plataforma | Aceito |
| [0002](0002-grade-de-caracteres.md) | A tela é uma grade de caracteres | apresentação | Aceito |
| [0003](0003-ratvm.md) | O código do jogador roda em uma máquina virtual própria | execução | Aceito |
| [0004](0004-limites-fixos-da-vm.md) | Limites fixos e erros explicados na RatVM | execução | Aceito |
| [0005](0005-avaliacao-pelo-comportamento.md) | Uma missão julga o comportamento, não o texto | ensino | Aceito |
| [0006](0006-simulacao-por-intencoes.md) | A Arena resolve intenções, de forma determinística | simulação | Aceito |
| [0007](0007-partidas-como-decisoes.md) | Uma partida é guardada como as decisões que a formaram | simulação | Aceito |
| [0008](0008-saves-em-texto.md) | Saves em arquivos de texto verificados, com cópia anterior | persistência | Aceito |
| [0009](0009-nada-trancado.md) | O jogo sugere uma ordem e não tranca nada | ensino | Aceito |
| [0010](0010-conteudo-como-dados.md) | Conteúdo em tabelas de C, com as duas línguas lado a lado | conteúdo | Aceito |
| [0011](0011-laboratorio-nativo.md) | Alocadores reais são medidos em outro programa | execução | Aceito |
| [0012](0012-ratkernel-fora-do-jogo.md) | O jogo monta a pasta do RatKernel, e o jogador compila | kernel | Aceito |
| [0013](0013-audio-procedural.md) | O som é sintetizado, e a música roda na thread de áudio | áudio | Aceito |
| [0014](0014-camadas-de-teste.md) | Testes em camadas, da VM ao pacote | qualidade | Aceito |
| [0015](0015-dependencias-entre-modulos.md) | Dependências entre os módulos | estrutura | Aceito |
| [0016](0016-limite-de-complexidade.md) | Funções novas têm até 15 caminhos | qualidade | Aceito |
| [0017](0017-ajuda-pedida-e-com-evidencia.md) | A ajuda é pedida, em cinco níveis, e só afirma o que aconteceu | ensino | Aceito |

## Como ler estes registros

Os ADRs 0001 a 0015 foram escritos em 24/12/2026, depois das decisões, a partir do código, dos testes e dos documentos do projeto. A decisão e as consequências descrevem o que o código faz. As alternativas são uma análise feita ao escrever o registro, e não a ata de uma discussão da época.

## Quando escrever um novo

Escreva um ADR quando a mudança:

- cria ou quebra uma regra que outros arquivos precisam seguir;
- muda um formato salvo, uma fronteira de segurança ou uma dependência externa;
- seria difícil de desfazer depois de publicada.

Copie o [modelo](modelo.md), use o próximo número e acrescente a linha na tabela acima, no mesmo PR da mudança. Um ADR aceito não é reescrito quando a decisão muda: o novo diz qual substitui, e o antigo passa a **Substituído por**, com o link. Corrigir um fato ou atualizar uma medida é permitido.
