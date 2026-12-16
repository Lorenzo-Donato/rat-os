# RatOS: roadmap

O documento vivo, com diagrama e discussão, fica no projeto. Este arquivo é o resumo que acompanha o código.

## Decisão de arquitetura

O código C do jogador roda na **RatVM**, um interpretador próprio de um subconjunto crescente de C17. Ela deixa toda a memória visível, executa passo a passo e detecta acesso fora dos limites, use-after-free e vazamentos com precisão. Um compilador real (gcc/clang em sandbox) entra na F6 e, desde a F2, na CI: cada missão roda na RatVM e no gcc com `-fsanitize=address,undefined`, e as saídas precisam bater.

Modelo de máquina da RatVM: `char` 8 bits, `int` 32 bits, ponteiros 32 bits, little-endian.

## Fases

| Fase | Entrega | Pronto quando |
| --- | --- | --- |
| **F0 Fundação** | CMake + raylib, grade de caracteres, fonte bitmap, paleta, CRT opcional, boot, CI Linux/Windows | compila nas duas plataformas, 60 fps, CRT liga e desliga com F2 |
| F1 Shell do RatOS | terminal com comandos, janelas, editor de código, diálogos com ratos, save, configurações persistentes | dá para abrir, editar e salvar um `.c` no jogo e conversar com um rato |
| F2 RatVM v0 | lexer, parser e interpretador do C do Ato 1, erros no estilo gcc em PT/EN, execução passo a passo | a primeira missão roda na RatVM e os testes diferenciais batem com o gcc |
| F3 Fatia jogável (Atos 1–3) | 8 a 10 missões, validação, feedback explicativo, Torre da pilha, áudio | alguém sem experiência termina o Ato 1 sozinho num playtest |
| F4 Memória (Atos 4–6) | arrays, ponteiros, heap, Memory Playground | cada erro de memória vira instabilidade visual com a explicação correta |
| F5 Estruturas (Atos 7–8) | struct, listas, árvores, hash, arquivos, Fault Hunter | a RatVM desenha qualquer estrutura ligada do jogador |
| F6 Kernel (Ato 9) | bits, union, ponteiros de função, mini-escalonador, Kernel Dreams | o jogador escreve um escalonador que mantém a colônia viva |
| F7 Lançamento 1.0 | Creative Mode, acessibilidade completa, revisão PT/EN, instaladores | versão 1.0 publicada |

## F0: checklist

- [x] CMake + raylib 6.2 via FetchContent, C17, avisos como erro na CI
- [x] Grade de 100 × 30 células, UTF-8, caixas, janelas, arte em meio-bloco
- [x] Fonte bitmap Terminus 8 × 16 embutida como C (Latim, caixas, blocos)
- [x] Paleta oficial + alto contraste
- [x] CRT opcional: persistência, brilho, scanlines, curvatura, vinheta, tremor
- [x] Boot animado com falha do setor 7 e logo
- [x] Mesa do operador: shell provisório, memória do setor 7, R-07 no corredor
- [x] Sons sintetizados
- [x] PT/EN, movimento reduzido, alto contraste, tela cheia
- [x] Testes unitários sem janela + smoke test com capturas na CI
- [ ] Confirmar 60 fps no Windows e no Linux de verdade (fora da CI)

## Próximo: F1

1. Configurações salvas em arquivo (idioma, CRT, contraste, movimento, escala).
2. Gerenciador de janelas em texto (foco, sobreposição, redimensionar pelo teclado).
3. Editor de código: buffer de linhas, cursor, seleção, desfazer, recuo automático, destaque de sintaxe C.
4. Sistema de diálogo com retratos ASCII, ritmo de digitação por personagem e escolhas.
5. Shell com sistema de arquivos virtual (`ls`, `cd`, `cat`, `edit`) onde ficam os `.c` do jogador.
