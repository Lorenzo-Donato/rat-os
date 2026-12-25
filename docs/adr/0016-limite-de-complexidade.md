# 0016. Funções novas têm até 15 caminhos

- **Status:** Aceito
- **Registrado em:** 24/12/2026
- **Área:** qualidade

## Contexto

Uma função com muitos caminhos é difícil de ler, de testar e de mudar sem quebrar outra coisa. Em 24/12/2026, 143 das cerca de 4.500 funções do projeto passavam de 15 caminhos. A maior tinha 78.

Reescrever todas de uma vez seria um risco para o jogo e para os saves. Sem um limite conferido, porém, a lista só cresceria.

## Decisão

- **Uma função nova tem no máximo 15 caminhos.** A conta é a complexidade ciclomática: um, mais cada `if`, `for`, `while`, `?:`, `&&` e `||`.
- **Um `switch` vale um**, com qualquer número de casos: uma lista de casos se lê como uma tabela.
- **O que já passava do limite fica em `tools/complexity.txt`**, com o número de cada função. Esse número pode diminuir, nunca crescer, e a função sai da lista quando fica simples.
- `python3 tools/archcheck.py --update` atualiza a lista depois de uma simplificação. Ele se recusa a acrescentar uma função ou a aumentar um número.

A primeira rodada simplificou 19 funções, entre elas a de 78 caminhos. A lista começa com 124.

## Consequências

**A favor**

- O código melhora aos poucos, sem uma reescrita geral.
- Quem escreve descobre o problema no próprio PR.

**O preço**

- Quem acrescenta um caso a uma função da lista precisa simplificá-la antes.
- O número é um indício. Uma função pode cumprir o limite e continuar confusa, e dividir só para passar no teste não ajuda ninguém.
- Dois PRs abertos ao mesmo tempo podem se encontrar na lista; quem entra por último ajusta.

## Alternativas

| Alternativa | Por que não |
| --- | --- |
| Limite de 10, o valor clássico | Mais que dobraria a lista inicial, com muitas funções que já são fáceis de ler |
| Contar cada `case` | Puniria tabelas simples, como a execução das instruções da RatVM |
| Uma ferramenta pronta, como o lizard | Seria mais uma dependência, e a CI também roda sem rede |
| Só avisar, sem falhar | Um aviso que não barra nada deixa de ser lido |

## No código

- `tools/archcheck.py` e `tools/complexity.txt`
- `tests/test_archcheck.py`: a contagem e a lista que só diminui
