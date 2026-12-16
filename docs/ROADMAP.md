# RatOS: roadmap

Resumo que acompanha o código. A versão completa, com o diagrama, fica no projeto.

## Visão

RatOS é um jogo educacional de programação, automação e ciência da computação, no universo de *The Rats in the (seg)Fault*. Ratos digitais sobrevivem dentro de uma máquina decadente. O jogador aprende C, escreve código na RatStudio, executa na RatVM e constrói farms que funcionam de verdade.

Ciclo do jogo: **Aprender → Praticar → Construir → Implantar → Manter → Otimizar.**

Objetivo final: levar o jogador do primeiro programa até um sistema operacional próprio, com kernel educacional que pode rodar numa toolchain real e no QEMU.

## Decisões de arquitetura

- **C17 + raylib 6.2**, CMake, grade de caracteres. A simulação fica separada da renderização.
- **RatVM**: interpretador próprio de um subconjunto crescente de C17, com memória visível, limites de recursos e diagnósticos no estilo gcc. Documenta o modelo de máquina (char 8 bits, int 32 bits, ponteiros 32 bits, little-endian).
- **Testes diferenciais**: as missões rodam na RatVM e no gcc com `-fsanitize=address,undefined`, e as saídas precisam bater.
- **Validação semântica**: aceita estratégias equivalentes, usa casos alternativos, testes procedurais e adversariais, invariantes estruturais e verificações de memória. Exige uma técnica específica só quando ela é objetivo pedagógico explícito.
- **RatBrain**: registra domínio conceitual, pré-requisitos e erros recorrentes, e adapta a revisão.
- **Farm Engine**: instalações persistentes e interdependentes, automatizadas por código. A qualidade do código afeta a produção.
- **Economia computacional**: bytes, memória, ciclos, energia e processos.
- **Acessibilidade**: PT-BR e EN, teclado ABNT2, navegação por teclado, efeitos CRT configuráveis.

## Fases

| Fase | Entrega | Pronto quando |
| --- | --- | --- |
| F0 Fundação (concluída, PR 1) | grade, fonte, paleta, CRT opcional, boot, CI | compila em Linux e Windows; CRT liga e desliga |
| **F1 Fatia vertical** | configurações salvas, RatStudio mínima (editor, arquivos, compilar, executar), RatVM v0, uma missão do Ato 1 com farm persistente | o jogador escreve, roda, vê a memória e implanta uma farm que sobrevive a reinício |
| F2 RatVM e validação | validação semântica, diagnósticos no estilo gcc, testes diferenciais na CI | a missão aceita duas soluções diferentes e recusa uma errada com contraexemplo |
| F3 Primeira campanha (Atos 1–3) | fundamentos, automação, funções e modularização; RatBrain | alguém sem experiência termina o Ato 3 num playtest |
| F4 Memória (Atos 4–6) | arrays, ponteiros, heap; Memory & Algorithm Vision | cada erro de memória aparece como evento visual e explicado |
| F5 Estruturas e algoritmos (Atos 7–8) | listas, pilhas, filas, heaps, árvores, hash, grafos; busca, ordenação, recursão, complexidade | a RatVM desenha qualquer estrutura que o jogador montar |
| F6 Sistemas (Atos 9–10) | arquitetura, administração, bootloader, kernel, QEMU | o jogador inicializa um kernel educacional no QEMU |
| F7 Sandbox e 1.0 | criação livre de farms, bibliotecas e serviços; acessibilidade completa; revisão PT/EN | versão 1.0 publicada |

## Elenco

O universo é o mesmo de *The Rats in the (seg)Fault*. R-07 e Keith podem aparecer. Os personagens anteriores (Bolt, Kira, Echo, Dra. Mira, Dr. Voss) podem ser reaproveitados ou adaptados para a realidade de dentro do computador.

## F1: checklist

- [x] Configurações salvas em arquivo (idioma, CRT, contraste, movimento, som)
- [ ] RatStudio mínima: buffer de linhas, cursor, desfazer, salvar `.c`
- [ ] RatVM v0: lexer, parser e interpretador do subconjunto do Ato 1
- [ ] Missão do Ato 1 ponta a ponta com farm persistente
- [ ] Playtest com alguém de fora
