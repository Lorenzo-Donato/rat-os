# Primeiros passos e validação

## Para quem está começando

No RatStudio, abra Ctrl+E antes de rodar. Preveja o resultado, pressione F5 e compare com a saída. F7 mostra a memória e PgUp/PgDn percorrem a execução. Em caso de redeclaração, ▸ indica a primeira declaração e ✗ a repetição. Para mudar um valor existente, use `x = 2;` sem repetir o tipo.

Na Arena, observe uma ação por vez com F7. Em F1, D alterna entre o objetivo, a dica e as funções da API usadas no exercício (nas dificuldades avançada e purista, sem a dica da missão). Shift+R repete a partida com seu código. R substitui o projeto inteiro da missão, inclusive arquivos auxiliares. Para recuperar a versão anterior, saia para o terminal e use `log` e `restore N` no mesmo campo. O histórico é limitado a 20 versões e depende da gravação do perfil para sobreviver à saída. No ensaio, R reinicia só a simulação.

| Oficina | O que observar | Experimento |
| --- | --- | --- |
| Retome a torre | A queda libera a casa. Terminar a obra ainda deixa dano. | Reforce antes do reparo e veja a recusa em F3. Repare até 100% e tente novamente. |
| Vigia com mochila | O sinal de `trap_at` distingue uma ameaça de uma armadilha própria. | Tente colocar cola numa casa ocupada. Desarme, passe pela mochila e proteja a casa seguinte. |
| Um fôlego a mais | Entregar no ninho recupera 10 de fôlego e não exige carga cheia. | Use F7 e compare entregar 1 + 3 com esperar a carga encher. Um turno de descanso devolve 4, mas não entrega nada. |
| Última remessa | Os 3 bytes na carga ainda não estão no estoque. | Recrute cedo para observar a recusa. Depois compare esperar `round_left() == 1` com testar `stored() >= 6`. |

## First steps

In RatStudio, open Ctrl+E, predict the output and press F5. Use F7 and PgUp/PgDn to inspect memory. On redeclaration, ▸ marks the first declaration and ✗ marks the duplicate. Use `x = 2;` to update an existing variable.

In Arena, press F7 for one turn. In F1, D toggles a hint. Shift+R retries with your code. R replaces the entire mission project, including extra files. Use `log` and `restore N` in the same field's terminal to recover the previous version. History holds up to 20 versions and needs a saved profile to survive exit. During rehearsal, R only restarts the simulation.

| Drill | Observe | Try |
| --- | --- | --- |
| Retake the tower | A destroyed tower frees its tile. A finished tower may still be damaged. | Reinforce early, check F3, repair to 100% and retry. |
| Guard with a bag | The sign of `trap_at` distinguishes threats from friendly traps. | Try placing glue on an occupied tile. Disarm, cross the bag and guard the next tile. |
| Last shipment | Carried bytes are unavailable until delivery. | Recruit early to see the refusal. Compare `round_left() == 1` with `stored() >= 6`. |

## Playtest acompanhado

Peça consentimento antes de observar. Explique que a pessoa pode parar e que o objetivo é avaliar o jogo. Use um perfil descartável. Não registre nome, voz, vídeo ou código pessoal. Separe quem nunca programou, quem já usou outra linguagem e quem conhece C. Registre a configuração de teclado, escala, contraste e CRT.

1. Convide a pessoa a concluir a primeira missão sem orientar as teclas. Cronometre até a primeira execução e até a primeira vitória. Anote a primeira dúvida com as palavras dela.
2. Em A curva, peça que explique por que o rato para. Observe se encontra a dica e consegue prever o turno seguinte. Anote separadamente cada intervenção do observador.
3. Peça para repetir mantendo o código, restaurar o original e recuperar a edição. Registre confusões entre R e Shift+R.
4. Em Bochecha cheia, peça que explique a diferença entre colher e entregar. Depois proponha um exemplo novo, com o ninho do outro lado. Observe se transfere a ideia sem copiar a solução.
5. Para quem avançar, peça para prever a diferença entre `*v + 1` e `v[1]` e explicar por que uma torre pronta ainda pode recusar reforço.

| Sessão anônima | Experiência | Configuração | Tarefa | Tempo | Erros | Ajudas abertas | Intervenções | Explicou sem ajuda? | Observação |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |

## Subconjunto C17 da RatVM

| Área | Disponível | Limites |
| --- | --- | --- |
| Tipos | `int`, `signed`, `signed int`, `unsigned`, `unsigned int`, `char`, `enum`, `struct`, `union`, `typedef`, `_Static_assert`, `_Alignof` | `short` usa 2 bytes, `long` e `float` usam 4 e `double` usa 8. Inicialize um campo por union. |
| Números | Decimal, hexadecimal, octal, sufixos U e u, formatos %u, %o, %i, %X, `<<=` e `>>=` | `short` tem 16 bits e `long`, 32. Use U em decimais acima de 2147483647. |
| Memória | Vetores e matrizes, ponteiros, `malloc`, `calloc`, `free` | Dois níveis de ponteiro. Ponteiros para função locais e parâmetros de callback. Struct e union podem ser copiadas como argumentos. |
| Controle | `if`, `switch`, laços, `break`, `continue`, `return`, recursão | Sem `goto`. Struct e union passam como argumento por valor, mas não voltam por valor. |
| Decisões | _Bool e bool com stdbool.h | Zero vira falso. Um valor diferente de zero vira verdadeiro, mesmo se for 256. |
| Projeto | Protótipos, arquivos .c e .h, macros com até seis parâmetros, inclusão condicional | Macros variádicas com `__VA_ARGS__`, `#` e `##`. A biblioteca é um subconjunto. |

Os limites quantitativos estão em `src/vm/vm.h`. Os programas de `tests/c` comparam resultados. Os casos gerados de `tests/test_main.c` verificam operações inteiras com sinal, precedência e dois modos de indexar um vetor. A referência completa, com o modelo de memória, todos os limites e a API do hospedeiro, está em [C17.md](C17.md); o que roda sozinho a cada mudança está em [VALIDACAO.md](VALIDACAO.md).

### Experimento de 32 bits

```c
#include <stdio.h>
int main(void) {
    unsigned v[3] = {0u, 1u, 0xffffffffu};
    printf("%u\n", v[2]);
    v[2] += 1u;
    printf("%u\n", v[2]);
    return 0;
}
```

Avance até a primeira impressão e compare a terceira barra com as outras duas. Ela representa 4294967295. Somar 1 a esse valor faz o contador voltar a 0. Se comparar um int negativo com unsigned, o int se converte em unsigned. Assim, `-1 < 1u` vale 0. Nos deslocamentos, o tipo à esquerda determina o resultado. `010` é octal e vale 8.

### Comparações reproduzíveis

Na pasta do projeto com os testes habilitados, execute em PowerShell após compilar Release.

```powershell
build/Release/vm_generated.exe 1000000 125500
python -B tests/generated_diff.py build/Release/vm_generated.exe gcc --count 1024 --seed 311
```

Cada semente gera uma função auxiliar e um programa com 2 a 11 operações sobre uma variável, um vetor, um ponteiro, memória de malloc ou um campo de union em um laço com decisões. O gerador varia dez operadores, atribuição composta e chamadas. Compara saída, retorno e blocos não liberados. Para repetir só uma divergência, use quantidade 1 e a semente informada. O segundo comando também compila os mesmos programas em uma unidade de tradução temporária. Troque gcc por clang se disponível. O CTest cobre 1024 sementes fixas e a integração contínua varia o início da série. São programas válidos com limites conhecidos. Erros de sintaxe, uso inválido de memória e limites da VM ficam na suíte unitária.
