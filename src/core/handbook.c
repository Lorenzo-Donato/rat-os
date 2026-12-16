#include "core/handbook.h"

#include <stddef.h>
#include <string.h>

#include "term/utf8.h"

static const HandbookPage pages[] = {
    {"travou", {"Travou? Comece aqui", "Stuck? Start here"},
     {"# O plano\n"
      "1. Leia a primeira linha do erro, só ela. As outras costumam ser consequência.\n"
      "2. Vá até a linha que ela indica, e olhe também a linha de cima: um ponto e vírgula esquecido aparece na linha seguinte.\n"
      "3. Saída errada? O retorno mostra uma entrada em que o programa falhou. Faça a conta à mão com ela.\n"
      "4. Rode e ande passo a passo na memória (F7, depois PgDn). Ache o primeiro passo em que o valor não é o que você esperava. O problema está ali.\n"
      "5. Simplifique: comente uma parte com Ctrl+K e rode de novo.\n"
      "\n"
      "# Ajuda do jogo\n"
      "- Depois de duas falhas seguidas, a missão faz uma pergunta; depois de três, dá uma dica.\n"
      "- F6 mostra o RatBrain: ele sugere qual missão refazer.\n"
      "- Ctrl+R devolve o código inicial da missão. Ctrl+Z desfaz até isso.\n"
      "- Missões não trancam: pule uma e volte depois.\n"
      "\n"
      "# Ajuda de sempre\n"
      "Explique o código em voz alta, linha por linha, para alguém. Um rato serve. Um descanso de dez minutos também conserta muita coisa.",
      "# The plan\n"
      "1. Read the first line of the error, only that one. The others usually follow from it.\n"
      "2. Go to the line it points to, and look at the line above too: a missing semicolon shows up on the next line.\n"
      "3. Wrong output? The feedback shows an input where the program failed. Work it out by hand.\n"
      "4. Run and step through the memory (F7, then PgDn). Find the first step where a value is not what you expected. The problem is there.\n"
      "5. Simplify: comment a part out with Ctrl+K and run again.\n"
      "\n"
      "# Help from the game\n"
      "- After two failures in a row, the mission asks a question; after three, it gives a hint.\n"
      "- F6 shows RatBrain: it suggests which mission to redo.\n"
      "- Ctrl+R brings back the mission's first code. Ctrl+Z undoes even that.\n"
      "- Missions are never locked: skip one and come back later.\n"
      "\n"
      "# The usual help\n"
      "Explain the code out loud, line by line, to somebody. A rat will do. A ten-minute break also fixes a lot."},
     false},
    {"teclas", {"Teclas rápidas", "Quick keys"},
     {"# Em qualquer tela\n"
      "  F9            este manual\n"
      "  ESC           volta\n"
      "  F11           tela cheia (ou Alt+Enter)\n"
      "  Ctrl+Q        encerra o tutorial\n"
      "# Teclado de notebook\n"
      "Se as teclas F mudam o brilho ou o volume, use Ctrl e o número: Ctrl+5 é F5, Ctrl+9 é F9. As configurações trocam o que o jogo mostra na tela: ^5 quer dizer Ctrl+5.\n"
      "  Ctrl+1..9     F1..F9\n"
      "  Ctrl+Enter    F5, rodar ou compilar\n"
      "  Alt+← Alt+→   PgUp e PgDn\n"
      "Outra saída: Fn+F5, ou Fn+ESC para travar as teclas F em muitos modelos.\n"
      "# RatStudio\n"
      "  F5            roda a missão\n"
      "  F6            trilha e RatBrain\n"
      "  F7            memória; PgUp e PgDn andam nos passos\n"
      "  F8            próxima etapa da trilha\n"
      "  Ctrl+S        salva (o jogo também salva sozinho)\n"
      "  Ctrl+R        volta ao código inicial\n"
      "# Arena\n"
      "  F1..F4        operações, código, diagnóstico, API\n"
      "  F5            compila\n"
      "  F7            compila se preciso e anda um turno\n"
      "  F8            próxima etapa da trilha\n"
      "  E             ensaio: as setas dirigem o rato\n"
      "  Espaço        roda um turno\n"
      "  Tab           segue outro rato\n"
      "  C             a trilha inteira\n"
      "  M             troca entre manual, semi e automático\n"
      "  + -           velocidade\n"
      "  R             reinicia a partida",
      "# On any screen\n"
      "  F9            this handbook\n"
      "  ESC           back\n"
      "  F11           fullscreen (or Alt+Enter)\n"
      "  Ctrl+Q        ends the tutorial\n"
      "# Laptop keyboards\n"
      "If the F keys change brightness or volume, use Ctrl and the number: Ctrl+5 is F5, Ctrl+9 is F9. The settings change what the game shows on screen: ^5 means Ctrl+5.\n"
      "  Ctrl+1..9     F1..F9\n"
      "  Ctrl+Enter    F5, run or build\n"
      "  Alt+← Alt+→   PgUp and PgDn\n"
      "Another way: Fn+F5, or Fn+ESC to lock the F keys on many models.\n"
      "# RatStudio\n"
      "  F5            runs the mission\n"
      "  F6            campaign and RatBrain\n"
      "  F7            memory; PgUp and PgDn walk the steps\n"
      "  F8            next stage of the trail\n"
      "  Ctrl+S        saves (the game also saves by itself)\n"
      "  Ctrl+R        back to the first code\n"
      "# Arena\n"
      "  F1..F4        operations, code, diagnostics, API\n"
      "  F5            builds\n"
      "  F7            builds if needed and plays a turn\n"
      "  F8            next stage of the trail\n"
      "  E             rehearsal: the arrows drive the rat\n"
      "  Space         plays a turn\n"
      "  Tab           follows another rat\n"
      "  C             the whole trail\n"
      "  M             switches manual, semi and automatic\n"
      "  + -           speed\n"
      "  R             restarts the match"},
     false},
    {"editor", {"O editor de código", "The code editor"},
     {"O mesmo na RatStudio e na Arena.\n"
      "# Escrever\n"
      "  Tab             aceita a sugestão; sem lista, recua\n"
      "  ↑ ↓             escolhem na lista\n"
      "  Ctrl+Espaço     abre as sugestões\n"
      "  ESC             fecha a lista\n"
      "Escreva for, if, while, printf ou main e aperte Tab: o bloco inteiro aparece. Parênteses, chaves e aspas se fecham sozinhos.\n"
      "# Linhas\n"
      "  Alt+↑ Alt+↓     empurra a linha ou a seleção\n"
      "  Ctrl+D          duplica\n"
      "  Ctrl+Shift+K    apaga\n"
      "  Ctrl+K          comenta ou descomenta (ou Ctrl+/)\n"
      "  Tab Shift+Tab   recua ou volta as linhas marcadas\n"
      "  Alt+Shift+F     arruma a indentação do arquivo\n"
      "# Selecionar e mover\n"
      "  Shift+setas     seleciona\n"
      "  Ctrl+A          seleciona tudo\n"
      "  Ctrl+C X V      copia, recorta, cola (sem seleção, a linha)\n"
      "  Ctrl+← Ctrl+→   anda por palavras\n"
      "  Ctrl+Backspace  apaga a palavra\n"
      "# Desfazer\n"
      "  Ctrl+Z          desfaz\n"
      "  Ctrl+Y          refaz\n"
      "Um ✗ ao lado do número marca a linha com erro. A mensagem fica embaixo.",
      "The same in RatStudio and in the Arena.\n"
      "# Writing\n"
      "  Tab             accepts the suggestion, or indents\n"
      "  ↑ ↓             choose in the list\n"
      "  Ctrl+Space      opens the suggestions\n"
      "  ESC             closes the list\n"
      "Write for, if, while, printf or main and press Tab: the whole block appears. Parentheses, braces and quotes close by themselves.\n"
      "# Lines\n"
      "  Alt+↑ Alt+↓     pushes the line or the selection\n"
      "  Ctrl+D          duplicates\n"
      "  Ctrl+Shift+K    deletes\n"
      "  Ctrl+K          comments or uncomments (or Ctrl+/)\n"
      "  Tab Shift+Tab   indents or unindents the marked lines\n"
      "  Alt+Shift+F     tidies the file's indentation\n"
      "# Selecting and moving\n"
      "  Shift+arrows    selects\n"
      "  Ctrl+A          selects everything\n"
      "  Ctrl+C X V      copies, cuts, pastes (or the line)\n"
      "  Ctrl+← Ctrl+→   moves by words\n"
      "  Ctrl+Backspace  deletes the word\n"
      "# Undoing\n"
      "  Ctrl+Z          undoes\n"
      "  Ctrl+Y          redoes\n"
      "An ✗ beside the number marks a line with an error. The message is at the bottom."},
     false},
    {"terminal", {"Comandos do terminal", "Terminal commands"},
     {"# Lugares\n"
      "  estudio       a RatStudio e suas missões\n"
      "  arena         a Arena dos ratos\n"
      "  manual        este manual\n"
      "  menu          tela inicial: saves e configurações\n"
      "  tutorial      recomeça o tutorial\n"
      "  sair          fecha o jogo (tudo fica salvo)\n"
      "# Arquivos, no projeto da Arena\n"
      "  cd arena      entra no projeto; cd .. volta\n"
      "  ls            lista a pasta\n"
      "  tree          mostra tudo, em árvore\n"
      "  cat bot.c     mostra um arquivo\n"
      "  mkdir lib     cria uma pasta\n"
      "  touch a.c     cria um arquivo vazio\n"
      "  mv a.c b.c    move ou muda o nome\n"
      "  rm a.c        apaga; rm -r apaga uma pasta\n"
      "  build         compila o projeto\n"
      "# Outros\n"
      "  limpar  idioma  crt  boot  sobre",
      "# Places\n"
      "  studio        RatStudio and its missions\n"
      "  arena         the rats' Arena\n"
      "  handbook      this handbook\n"
      "  menu          title screen: saves and settings\n"
      "  tutorial      starts the tutorial again\n"
      "  exit          closes the game (everything is saved)\n"
      "# Files, in the Arena's project\n"
      "  cd arena      enters the project; cd .. goes back\n"
      "  ls            lists the folder\n"
      "  tree          shows everything, as a tree\n"
      "  cat bot.c     shows a file\n"
      "  mkdir lib     makes a folder\n"
      "  touch a.c     makes an empty file\n"
      "  mv a.c b.c    moves or renames\n"
      "  rm a.c        deletes; rm -r deletes a folder\n"
      "  build         builds the project\n"
      "# Others\n"
      "  clear  lang  crt  boot  about"},
     false},
    {"variaveis", {"C: variáveis e printf", "C: variables and printf"},
     {"Uma variável é um lugar na memória com nome. int guarda um número inteiro.\n"
      "  int ratos = 4;\n"
      "  int duplas = ratos / 2;\n"
      "  ratos = ratos + 1;\n"
      "  ratos += 1;\n"
      "Contas: + - * / %. A divisão de inteiros joga fora o resto: 7 / 2 dá 3. O % devolve o resto: 7 % 2 dá 1.\n"
      "# Mostrar\n"
      "  printf(\"Sao %d ratos em %d duplas.\\n\", ratos, duplas);\n"
      "Cada %d é trocado por um valor, na ordem. \\n quebra a linha.\n"
      "# Ler, nas missões\n"
      "  int valor = ler();\n"
      "  printf(\"%d\\n\", valor);\n"
      "ler() entrega o próximo número da missão. Chame uma vez para cada valor, e guarde: ele não volta.",
      "A variable is a place in memory with a name. int holds a whole number.\n"
      "  int ratos = 4;\n"
      "  int duplas = ratos / 2;\n"
      "  ratos = ratos + 1;\n"
      "  ratos += 1;\n"
      "Arithmetic: + - * / %. Integer division drops the remainder: 7 / 2 is 3. % gives the remainder: 7 % 2 is 1.\n"
      "# Showing\n"
      "  printf(\"%d rats in %d pairs.\\n\", ratos, duplas);\n"
      "Each %d is replaced by a value, in order. \\n breaks the line.\n"
      "# Reading, in missions\n"
      "  int valor = ler();\n"
      "  printf(\"%d\\n\", valor);\n"
      "ler() hands over the mission's next number. Call it once for each value, and keep it: it does not come back."},
     true},
    {"condicoes", {"C: condições", "C: conditions"},
     {"  int t = ler();\n"
      "  if (t > 70) {\n"
      "      printf(\"quente\\n\");\n"
      "  } else if (t < 10) {\n"
      "      printf(\"frio\\n\");\n"
      "  } else {\n"
      "      printf(\"ok\\n\");\n"
      "  }\n"
      "Só um dos caminhos roda: o primeiro que for verdade.\n"
      "# Comparar\n"
      "  int igual = t == 10;\n"
      "  int outro = t != 10;\n"
      "  int entre = t >= 10 && t <= 70;\n"
      "  int fora = t < 10 || t > 70;\n"
      "  printf(\"%d %d %d %d\\n\", igual, outro, entre, fora);\n"
      "Uma comparação vale 1 se for verdade, e 0 se não for.\n"
      "  int limite = t > 70 ? 70 : t;\n"
      "  printf(\"%d\\n\", limite);\n"
      "c ? a : b escolhe: a se c for verdade, b se não for.\n"
      "# Cuidado\n"
      "- Um = guarda; dois == comparam.\n"
      "- > não inclui o próprio número; >= inclui.\n"
      "- Teste sempre o valor exato do limite.",
      "  int t = ler();\n"
      "  if (t > 70) {\n"
      "      printf(\"hot\\n\");\n"
      "  } else if (t < 10) {\n"
      "      printf(\"cold\\n\");\n"
      "  } else {\n"
      "      printf(\"ok\\n\");\n"
      "  }\n"
      "Only one path runs: the first that is true.\n"
      "# Comparing\n"
      "  int igual = t == 10;\n"
      "  int outro = t != 10;\n"
      "  int entre = t >= 10 && t <= 70;\n"
      "  int fora = t < 10 || t > 70;\n"
      "  printf(\"%d %d %d %d\\n\", igual, outro, entre, fora);\n"
      "A comparison is worth 1 if true, and 0 if not.\n"
      "  int limite = t > 70 ? 70 : t;\n"
      "  printf(\"%d\\n\", limite);\n"
      "c ? a : b chooses: a if c is true, b if it is not.\n"
      "# Careful\n"
      "- One = stores; two == compare.\n"
      "- > does not include the number itself; >= does.\n"
      "- Always test the exact value of the limit."},
     true},
    {"lacos", {"C: repetição", "C: loops"},
     {"# for: quando você sabe quantas vezes\n"
      "  int soma = 0;\n"
      "  for (int i = 0; i < 5; i++) {\n"
      "      soma += ler();\n"
      "  }\n"
      "  printf(\"%d\\n\", soma);\n"
      "i vai de 0 a 4: são 5 voltas. Com i <= 5 seriam 6.\n"
      "# while: até algo acontecer\n"
      "  int x = ler();\n"
      "  while (x != -1) {\n"
      "      printf(\"%d\\n\", x);\n"
      "      x = ler();\n"
      "  }\n"
      "# Receitas\n"
      "- Somar: comece em 0 e some a cada volta.\n"
      "- Contar: comece em 0 e faça n++ dentro de um if.\n"
      "- Achar o maior: comece pelo primeiro valor, não por 0.\n"
      "# Laço sem fim?\n"
      "Alguma coisa da condição precisa mudar dentro do laço. A RatVM para o programa quando ele passa do limite de passos.\n"
      "# Outras saídas\n"
      "  do {\n"
      "      x = ler();\n"
      "      if (x < 0) { break; }\n"
      "      if (x == 0) { continue; }\n"
      "      printf(\"%d\\n\", x);\n"
      "  } while (x < 100);\n"
      "do roda uma vez antes de perguntar. break sai do laço; continue vai direto para a próxima volta.",
      "# for: when you know how many times\n"
      "  int soma = 0;\n"
      "  for (int i = 0; i < 5; i++) {\n"
      "      soma += ler();\n"
      "  }\n"
      "  printf(\"%d\\n\", soma);\n"
      "i goes from 0 to 4: that is 5 turns. With i <= 5 it would be 6.\n"
      "# while: until something happens\n"
      "  int x = ler();\n"
      "  while (x != -1) {\n"
      "      printf(\"%d\\n\", x);\n"
      "      x = ler();\n"
      "  }\n"
      "# Recipes\n"
      "- Sum: start at 0 and add on every turn.\n"
      "- Count: start at 0 and do n++ inside an if.\n"
      "- Find the largest: start with the first value, not with 0.\n"
      "# Endless loop?\n"
      "Something in the condition must change inside the loop. The RatVM stops a program that goes over the step limit.\n"
      "# Other ways out\n"
      "  do {\n"
      "      x = ler();\n"
      "      if (x < 0) { break; }\n"
      "      if (x == 0) { continue; }\n"
      "      printf(\"%d\\n\", x);\n"
      "  } while (x < 100);\n"
      "do runs once before asking. break leaves the loop; continue goes straight to the next turn."},
     true},
    {"funcoes", {"C: funções e arquivos", "C: functions and files"},
     {"Uma função recebe valores, faz uma coisa e devolve um resultado.\n"
      "  #include <stdio.h>\n"
      "  \n"
      "  int maior(int a, int b) {\n"
      "      if (a > b) {\n"
      "          return a;\n"
      "      }\n"
      "      return b;\n"
      "  }\n"
      "  \n"
      "  int main(void) {\n"
      "      printf(\"%d\\n\", maior(3, 9));\n"
      "      return 0;\n"
      "  }\n"
      "- int antes do nome: o que ela devolve. void: nada.\n"
      "- return encerra a função na hora.\n"
      "- Os parâmetros são cópias: mudá-los não muda quem chamou. Para isso existem ponteiros.\n"
      "- As variáveis dela somem quando ela termina.\n"
      "# Vários arquivos\n"
      "O .h declara as funções; o .c as escreve. Quem usa faz #include \"nome.h\". \"não foi declarada\" quer dizer que faltou o include, o protótipo ou uma letra do nome.",
      "A function takes values, does one thing and returns a result.\n"
      "  #include <stdio.h>\n"
      "  \n"
      "  int maior(int a, int b) {\n"
      "      if (a > b) {\n"
      "          return a;\n"
      "      }\n"
      "      return b;\n"
      "  }\n"
      "  \n"
      "  int main(void) {\n"
      "      printf(\"%d\\n\", maior(3, 9));\n"
      "      return 0;\n"
      "  }\n"
      "- int before the name: what it returns. void: nothing.\n"
      "- return ends the function at once.\n"
      "- Parameters are copies: changing them does not change the caller's. Pointers exist for that.\n"
      "- Its variables vanish when it ends.\n"
      "# Several files\n"
      "The .h declares the functions; the .c writes them. Whoever uses them does #include \"name.h\". An error about something not declared means a missing include, prototype or letter in the name."},
     true},
    {"vetores", {"C: vetores", "C: arrays"},
     {"Um vetor é uma fila de valores vizinhos na memória.\n"
      "  int v[5] = {3, 1, 4, 1, 5};\n"
      "  v[0] = 9;\n"
      "  for (int i = 0; i < 5; i++) {\n"
      "      printf(\"%d \", v[i]);\n"
      "  }\n"
      "  printf(\"\\n\");\n"
      "Os índices vão de 0 a 4. v[5] não existe: é a memória do vizinho.\n"
      "# Trocar dois de lugar\n"
      "  int guarda = v[0];\n"
      "  v[0] = v[1];\n"
      "  v[1] = guarda;\n"
      "# Cuidado\n"
      "- O tamanho é um número fixo. Quantos estão em uso, você guarda numa variável n.\n"
      "- O último dos n está em v[n - 1].\n"
      "- Sem inicializar, as posições têm lixo.\n"
      "- Use F7: barras mostram o vetor mudando.",
      "An array is a row of neighbouring values in memory.\n"
      "  int v[5] = {3, 1, 4, 1, 5};\n"
      "  v[0] = 9;\n"
      "  for (int i = 0; i < 5; i++) {\n"
      "      printf(\"%d \", v[i]);\n"
      "  }\n"
      "  printf(\"\\n\");\n"
      "Indices go from 0 to 4. v[5] does not exist: it is the neighbor's memory.\n"
      "# Swapping two\n"
      "  int guarda = v[0];\n"
      "  v[0] = v[1];\n"
      "  v[1] = guarda;\n"
      "# Careful\n"
      "- The size is a fixed number. How many are in use, you keep in a variable n.\n"
      "- The last of the n is at v[n - 1].\n"
      "- Without initializing, the positions hold garbage.\n"
      "- Use F7: bars show the array changing."},
     true},
    {"ponteiros", {"C: ponteiros", "C: pointers"},
     {"Um ponteiro guarda um endereço: onde algo mora.\n"
      "  int x = 7;\n"
      "  int *p = &x;\n"
      "  printf(\"%d\\n\", *p);\n"
      "  *p = 8;\n"
      "  printf(\"%d\\n\", x);\n"
      "- &x é o endereço de x.\n"
      "- *p é o que mora no endereço guardado em p. O segundo printf mostra 8.\n"
      "# Para que serve\n"
      "Para uma função mudar uma variável de quem chamou: ela recebe int *a, e a chamada passa &x.\n"
      "# Vetores\n"
      "  int v[3] = {1, 2, 3};\n"
      "  int *q = v;\n"
      "  q++;\n"
      "  printf(\"%d %d\\n\", *q, q[1]);\n"
      "v[i] e *(v + i) são a mesma coisa.\n"
      "# Cuidado\n"
      "- NULL não é endereço de nada: teste antes de usar.\n"
      "- Nunca devolva o endereço de uma variável local: ela morre com a função.\n"
      "- F7 mostra para onde cada ponteiro aponta.",
      "A pointer holds an address: where something lives.\n"
      "  int x = 7;\n"
      "  int *p = &x;\n"
      "  printf(\"%d\\n\", *p);\n"
      "  *p = 8;\n"
      "  printf(\"%d\\n\", x);\n"
      "- &x is the address of x.\n"
      "- *p is what lives at the address kept in p. The second printf shows 8.\n"
      "# What for\n"
      "For a function to change the caller's variable: it takes int *a, and the call passes &x.\n"
      "# Arrays\n"
      "  int v[3] = {1, 2, 3};\n"
      "  int *q = v;\n"
      "  q++;\n"
      "  printf(\"%d %d\\n\", *q, q[1]);\n"
      "v[i] and *(v + i) are the same thing.\n"
      "# Careful\n"
      "- NULL is nobody's address: check before using.\n"
      "- Never return the address of a local variable: it dies with the function.\n"
      "- F7 shows where each pointer leads."},
     true},
    {"heap", {"C: malloc e free", "C: malloc and free"},
     {"O heap é memória que você pede quando precisa, e devolve quando acaba.\n"
      "  int n = ler();\n"
      "  int *v = malloc(n * sizeof(int));\n"
      "  for (int i = 0; i < n; i++) {\n"
      "      v[i] = i * 10;\n"
      "  }\n"
      "  printf(\"%d\\n\", v[0]);\n"
      "  free(v);\n"
      "  v = NULL;\n"
      "- malloc conta bytes: multiplique por sizeof(int).\n"
      "- O bloco continua vivo depois que a função termina.\n"
      "- calloc(n, sizeof(int)) já vem com zeros.\n"
      "# As quatro regras\n"
      "1. Para cada malloc, um free.\n"
      "2. Depois do free, não use mais o bloco.\n"
      "3. Não faça free duas vezes.\n"
      "4. Escreva em cada posição antes de ler.",
      "The heap is memory you ask for when you need it, and give back when done.\n"
      "  int n = ler();\n"
      "  int *v = malloc(n * sizeof(int));\n"
      "  for (int i = 0; i < n; i++) {\n"
      "      v[i] = i * 10;\n"
      "  }\n"
      "  printf(\"%d\\n\", v[0]);\n"
      "  free(v);\n"
      "  v = NULL;\n"
      "- malloc counts bytes: multiply by sizeof(int).\n"
      "- The block stays alive after the function ends.\n"
      "- calloc(n, sizeof(int)) comes filled with zeros.\n"
      "# The four rules\n"
      "1. For each malloc, one free.\n"
      "2. After free, do not use the block.\n"
      "3. Do not free twice.\n"
      "4. Write each position before reading it."},
     true},
    {"erros", {"O que o erro quer dizer", "What the error means"},
     {"missao.c:5:13 quer dizer linha 5, coluna 13.\n"
      "# O nome do problema, nas missões\n"
      "- SINTAXE: não compila. LÓGICA: o valor é outro. FORMATAÇÃO: o valor está certo, o texto não.\n"
      "- MEMÓRIA, LAÇO SEM FIM e PAROU NO MEIO: o programa foi interrompido.\n"
      "- OBJETIVO DA MISSÃO: a saída está certa, mas falta a técnica que ela treina.\n"
      "# Não compila\n"
      "- esperado ';' antes de ...: falta um ponto e vírgula, em geral no fim da linha de cima.\n"
      "- bloco sem fechamento: falta uma }. Alt+Shift+F arruma a indentação e mostra onde.\n"
      "- não foi declarado neste escopo: nome com outra letra, ou variável criada dentro de outro bloco.\n"
      "- a função não foi declarada: falta o #include ou o protótipo.\n"
      "- printf tem 2 especificadores e 1 argumento: cada %d precisa de um valor depois do texto.\n"
      "- expressão sem efeito: você escreveu == onde queria =.\n"
      "# Parou no meio\n"
      "- o programa passou de N passos sem terminar: laço infinito.\n"
      "- divisão por zero: teste o divisor antes.\n"
      "- ler(): não há mais leituras: você leu mais do que a missão tinha.\n"
      "- acesso fora do limite: índice menor que 0, ou maior que n - 1.\n"
      "# Avisos\n"
      "O programa roda, mas desconfie: variável nunca lida ou lida antes de ter valor quase sempre é engano.",
      "missao.c:5:13 means line 5, column 13.\n"
      "# The name of the problem, in missions\n"
      "- SYNTAX: it does not compile. LOGIC: the value is another. FORMATTING: right value, wrong text.\n"
      "- MEMORY, ENDLESS LOOP and STOPPED MIDWAY: the program was interrupted.\n"
      "- MISSION GOAL: the output is right, but the technique it trains is missing.\n"
      "# It does not compile\n"
      "- expected ';' before ...: a semicolon is missing, usually at the end of the line above.\n"
      "- block never closed: a } is missing. Alt+Shift+F tidies the indentation and shows where.\n"
      "- was not declared in this scope: a name with another letter, or a variable made inside another block.\n"
      "- function was not declared: the #include or the prototype is missing.\n"
      "- printf has 2 specifiers and 1 argument: each %d needs a value after the text.\n"
      "- expression without effect: you wrote == where you wanted =.\n"
      "# It stopped midway\n"
      "- the program went over N steps without ending: an endless loop.\n"
      "- division by zero: check the divisor first.\n"
      "- ler(): there are no more readings: you read more than the mission had.\n"
      "- out of bounds: an index below 0, or above n - 1.\n"
      "# Warnings\n"
      "The program runs, but be suspicious: a variable never read, or read before it has a value, is almost always a mistake."},
     false},
    {"arena", {"A Arena em um minuto", "The Arena in a minute"},
     {"Seu programa, bot.c, roda uma vez por turno para cada rato. Cada rato faz uma ação por turno.\n"
      "# Ver\n"
      "  look(x, y)      FLOOR, WALL, CRUMBS, NEST, UNKNOWN\n"
      "  unit_at(x, y)   NOBODY, ALLY, ENEMY\n"
      "  my_x() my_y() my_hp() my_cargo() nest_x() nest_y()\n"
      "# Agir\n"
      "  move(dir) gather(dir) drop(dir) attack(dir)\n"
      "  direções: NORTH EAST SOUTH WEST\n"
      "# Lembrar entre turnos\n"
      "  remember(i, valor) recall(i)     i de 0 a 7\n"
      "# Como jogar um campo\n"
      "1. Leia o objetivo e ensaie com E: cada seta mostra a chamada em C.\n"
      "2. Abra o programa com F2 e complete o TODO.\n"
      "3. F7 anda um turno. As linhas com barra rodaram; a seta marca a que agiu. ×5 ao lado de um laço: ele deu 5 voltas.\n"
      "4. Venceu? F8 segue a trilha.\n"
      "# Cores, no mapa e no código\n"
      "move é claro, gather e drop são âmbar, attack é vermelho. Célula em fundo vermelho: ação recusada. A seta no mapa mostra de onde o rato saiu.\n"
      "# Não funcionou?\n"
      "- F3 mostra o que cada rato pediu, quanto valiam as variáveis nessa hora e por que foi recusado.\n"
      "- V, no F1, mostra só o que o código enxerga.\n"
      "- A partida se repete igual: mude uma coisa por vez, F5, R, e compare.\n"
      "- F4 tem a documentação completa.",
      "Your program, bot.c, runs once per turn for each rat. Each rat does one action per turn.\n"
      "# Seeing\n"
      "  look(x, y)      FLOOR, WALL, CRUMBS, NEST, UNKNOWN\n"
      "  unit_at(x, y)   NOBODY, ALLY, ENEMY\n"
      "  my_x() my_y() my_hp() my_cargo() nest_x() nest_y()\n"
      "# Acting\n"
      "  move(dir) gather(dir) drop(dir) attack(dir)\n"
      "  directions: NORTH EAST SOUTH WEST\n"
      "# Remembering between turns\n"
      "  remember(i, value) recall(i)     i from 0 to 7\n"
      "# How to play a field\n"
      "1. Read the goal and rehearse with E: each arrow shows its C call.\n"
      "2. Open the program with F2 and finish the TODO.\n"
      "3. F7 plays a turn. Lines with a bar ran; the arrow marks the one that acted. ×5 beside a loop: it went around 5 times.\n"
      "4. Won? F8 follows the trail.\n"
      "# Colors, on the map and in the code\n"
      "move is bright, gather and drop are amber, attack is red. A cell on red: a refused action. The arrow on the map shows where the rat came from.\n"
      "# It did not work?\n"
      "- F3 shows what each rat asked for, what its variables held then and why it was refused.\n"
      "- V, in F1, shows only what the code can see.\n"
      "- The match repeats exactly: change one thing at a time, F5, R, and compare.\n"
      "- F4 has the full documentation."},
     false},
    {"progresso", {"Fazenda, RatBrain e saves", "Farm, RatBrain and saves"},
     {"# Fazenda\n"
      "Cada missão concluída vira uma parcela que produz sozinha, mesmo com o jogo fechado, por até uma semana. Um programa com menos passos rende mais: de 1 a 3 por minuto. Cada parcela também paga 3 rodadas por dia.\n"
      "# RatBrain\n"
      "Em F6. Acompanha o domínio de cada assunto e seu erro mais comum, e sugere o próximo passo. Refazer de outro jeito uma missão que deu trabalho aumenta o domínio; rodar o mesmo programa de novo, não. Ele sugere, nunca tranca.\n"
      "# Saves\n"
      "São 6, na tela inicial (digite menu na mesa, ou ESC). O jogo salva sozinho: ao parar de escrever, ao rodar, ao trocar de tela e ao sair. Cada save tem suas missões, sua fazenda e seu projeto da Arena. Apagar um save é para sempre.",
      "# Farm\n"
      "Each finished mission becomes a plot that produces by itself, even with the game closed, for up to a week. A program with fewer steps yields more: 1 to 3 a minute. Each plot also pays 3 runs a day.\n"
      "# RatBrain\n"
      "In F6. It follows how well you know each subject and your most common mistake, and suggests the next step. Redoing a hard mission in another way raises the mastery; running the same program again does not. It suggests, it never locks.\n"
      "# Saves\n"
      "There are 6, on the title screen (type menu at the desk, or ESC). The game saves by itself: when you stop typing, when you run, when you change screens and when you leave. Each save has its missions, its farm and its Arena project. Deleting a save is forever."},
     false},
};

int handbook_count(void)
{
    return (int)(sizeof pages / sizeof pages[0]);
}

const HandbookPage *handbook_page(int i)
{
    return &pages[i];
}

int handbook_index(const char *id)
{
    for (int i = 0; i < handbook_count(); i++) {
        if (strcmp(pages[i].id, id) == 0) {
            return i;
        }
    }
    return 0;
}

/* --- search ------------------------------------------------------------------------ */

/* The letter without case or accent: "Ç" and "c" are the same. */
static uint32_t plain_letter(uint32_t cp)
{
    static const char latin1[] = "aaaaaaaceeeeiiiidnooooo*ouuuuyts"; /* from U+00C0 and U+00E0 */
    if (cp >= 0xC0 && cp <= 0xFF) {
        return (uint32_t)latin1[(cp - 0xC0) % 32];
    }
    return cp >= 'A' && cp <= 'Z' ? cp + 32 : cp;
}

static bool starts_with(const char *text, const char *query)
{
    uint32_t a;
    uint32_t b;
    size_t used;
    while ((used = utf8_decode(query, &b)) > 0) {
        size_t step = utf8_decode(text, &a);
        if (step == 0 || plain_letter(a) != plain_letter(b)) {
            return false;
        }
        query += used;
        text += step;
    }
    return true;
}

static bool mentions(const char *text, const char *query)
{
    uint32_t cp;
    for (size_t used; (used = utf8_decode(text, &cp)) > 0; text += used) {
        if (starts_with(text, query)) {
            return true;
        }
    }
    return query[0] == 0;
}

int handbook_find(const char *query, Lang lang, int *out)
{
    int n = 0;
    for (int pass = 0; pass < 2; pass++) { /* titles, then bodies */
        for (int i = 0; i < handbook_count(); i++) {
            bool in_title = mentions(pages[i].title[lang], query);
            if (pass == 0 ? in_title : !in_title && mentions(pages[i].body[lang], query)) {
                out[n++] = i;
            }
        }
    }
    return n;
}
