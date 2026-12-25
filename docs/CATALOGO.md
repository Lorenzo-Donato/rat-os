# Catálogo: de onde vêm os problemas

São 50 problemas: 20 fáceis, 20 médios e 10 difíceis. Este arquivo diz de onde vem a ideia de cada um dos 30 que entraram em dezembro de 2026 e o que se pode ou não trazer de outros lugares.

## O que pode entrar

Uma ideia ou um algoritmo clássico não tem dono: o crivo de Eratóstenes, a roda de Josefo e as rainhas no tabuleiro são de todos. O **texto** de um enunciado, a história, os exemplos e os casos de teste têm. Por isso, todo problema do Catálogo é escrito aqui, com enunciado, exemplos, casos e juiz próprios.

| Fonte | O que dizem os termos (lidos em 24/12/2026) | O que fazemos |
| --- | --- | --- |
| [LeetCode](https://leetcode.com/terms) | Conteúdo com direitos reservados, sem licença de reuso | Só indicamos o parecido |
| [HackerRank](https://www.hackerrank.com/about-us/terms-of-service) | Proíbe copiar, distribuir e criar obras derivadas do serviço | Só indicamos o parecido |
| [beecrowd](https://beecrowd.com/terms-and-conditions/) | Proíbe reproduzir ou derivar; há uma exceção para fins de ensino, voltada a quem cria conteúdo | Só indicamos o parecido |
| [NeetCode](https://github.com/neetcode-gh/leetcode) | Não achamos os termos do site; a lista aponta para problemas do LeetCode | Usamos para escolher os assuntos |
| [CSES](https://cses.fi/problemset/) | [CC BY-NC-SA 4.0](https://cses.fi/problemset/text/2433): pede crédito, proíbe uso comercial e exige a mesma licença | Só indicamos o parecido |
| [Rosetta Code](https://rosettacode.org/wiki/Rosetta_Code:Copyrights) | GFDL 1.2, que não combina com a maioria das licenças de software | Não usamos |
| [Exercism](https://github.com/exercism/problem-specifications/blob/main/LICENSE) | MIT: pode usar, com o aviso de licença | Boa fonte para o futuro; nada foi copiado ainda |

## De onde vem cada ideia

A última coluna traz um problema parecido para continuar treinando fora do jogo. As regras, os limites e o formato são outros.

| Problema | Ideia clássica | Parecido em |
| --- | --- | --- |
| Crivo dos Primos | Eratóstenes, século III a.C. | LeetCode 204 |
| A Descida do Granizo | Conjectura de Collatz, 1937 | CSES Weird Algorithm |
| Sacos de Ração | Decompor um valor, do maior para o menor | beecrowd 1018 |
| Número Espelho | Número palíndromo | LeetCode 9 |
| Mesmas Letras | Anagramas por contagem | LeetCode 242 |
| Voto da Maioria | Boyer e Moore, 1981 | LeetCode 169 |
| Sem Repetição | Compactar uma lista ordenada | LeetCode 26 |
| O Crachá que Falta | Soma de 0 a n | LeetCode 268, CSES Missing Number |
| Ruído na Linha | Distância de Hamming, 1950 | LeetCode 461 |
| Placa Romana | Numerais romanos | LeetCode 13 |
| Luvas em Pares | Contagem por valor | HackerRank Sales by Match |
| Cifra de César | Século I a.C. | HackerRank Caesar Cipher |
| A Roda de Josefo | Flávio Josefo, século I | beecrowd 1030, CSES Josephus Problem II |
| O Trecho em Comum | Maior subsequência comum | LeetCode 1143 |
| Poças no Porão | Regiões ligadas de uma grade | LeetCode 200, CSES Counting Rooms |
| A Fita Girada | Busca binária em lista girada | LeetCode 33 |
| Quando Esquenta? | Próximo maior, com pilha | LeetCode 739 |
| Ronda em Espiral | Percurso de matriz | LeetCode 54 |
| Turnos que se Juntam | União de intervalos | LeetCode 56 |
| Trios que se Anulam | Dois ponteiros sobre lista ordenada | LeetCode 15 |
| Sinal sem Eco | Janela deslizante | LeetCode 3 |
| Potência Gigante | Exponenciação rápida, Pingala, antes de 200 a.C. | LeetCode 50, CSES Exponentiation |
| A Próxima Senha | Narayana Pandita, século XIV | LeetCode 31 |
| Duas Cargas Iguais | Problema da partição | LeetCode 416 |
| Rainhas em Paz | Max Bezzel, 1848 | LeetCode 52, CSES Chessboard and Queens |
| O Maior Cartaz | Maior retângulo em um histograma | LeetCode 84 |
| O Meio de Duas Filas | Mediana de duas listas ordenadas | LeetCode 4 |
| Quanta Bagunça? | Contar inversões | HackerRank Merge Sort: Counting Inversions |
| Pico da Janela | Máximo de cada janela, com fila | LeetCode 239 |
| A Ordem das Matrizes | Multiplicação de cadeia de matrizes | LeetCode 312, de mesma técnica |

## Como somar um problema

1. Escolha a ideia, não o enunciado. Escreva a história, o exemplo e os casos sem olhar para o texto de outro site.
2. Acrescente-o em `src/core/catalog_easy_more.c`, `catalog_medium_more.c` ou `catalog_hard_more.c`, e o total em `catalog.h` e `catalog_parts.h`. A entrada cabe em 24 números. O `id` dá nome ao save e nunca muda.
3. Em `tests/catalog/`, escreva uma solução certa por outro caminho que não o do juiz, dentro do par, e uma errada do jeito que mais tenta. `tests/test_catalog.c` confere as duas, o exemplo mostrado e se o código inicial ainda não é resposta.
4. Em `src/guide/topics.c`, diga que assunto do manual o problema revela.
5. As conquistas são recalculadas a cada leitura do save: um limite nunca sobe, ou alguém perde o que já tinha.
