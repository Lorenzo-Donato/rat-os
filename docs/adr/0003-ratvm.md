# 0003. O código do jogador roda em uma máquina virtual própria

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** execução

## Contexto

O jogador escreve C com erros de propósito e sem querer: laços infinitos, ponteiros inválidos, `free` repetido. O jogo precisa explicar cada erro, mostrar a memória passo a passo e continuar aberto. Quem joga pode não ter um compilador instalado.

## Decisão

O jogo traz a RatVM, um interpretador de um subconjunto documentado de C17. Ela compila vários arquivos, executa com limite de passos e guarda cada variável, vetor e bloco do heap como um objeto de limites conhecidos.

**Regra:** o jogo nunca entrega o código do jogador a um compilador ou a um processo do computador. O hospedeiro (missão, Arena) oferece funções à VM por uma tabela, e o programa nunca enxerga a memória do hospedeiro.

## Consequências

**A favor**

- Um acesso inválido para o programa na linha que o causou e diz o que foi atingido.
- Sem acesso a arquivos nem à rede, um programa recebido de outra pessoa pode ser aberto sem expor o computador.
- A mesma entrada dá sempre o mesmo resultado, inclusive com threads: cada uma roda por inteiro quando alguém a espera, e corridas de dados são detectadas à parte.
- O número de passos vira uma medida de custo igual em qualquer computador.

**O preço**

- O subconjunto tem lacunas, como `long long`, e elas precisam estar em [C17.md](../C17.md).
- A VM define casos que o C deixa em aberto, então um programa aceito aqui pode falhar no GCC. A comparação diferencial cobre só o que é definido.
- O estado da VM é global: só um programa fica ativo por vez, e os dois últimos compilados podem ser reativados.
- É código próprio para manter, com o seu léxico, a sua análise e as suas mensagens.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Chamar GCC ou Clang no computador | Exigiria instalação e rodaria código arbitrário com as permissões do jogador |
| Embutir TinyCC ou outro compilador | Geraria código nativo, sem os limites e o rastro da memória |
| Compilar para WebAssembly | Isola bem, mas pede um compilador inteiro no pacote e perde os nomes e objetos que o jogo desenha |

## No código

- `src/vm/vm.h`: o contrato, no comentário do início
- `src/vm/threads.h`: o modelo de threads
- `tests/differential.sh` e `tests/vm_generated.c`: a comparação com compiladores reais
