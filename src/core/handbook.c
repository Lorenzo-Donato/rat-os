#include "core/handbook.h"

#include <stddef.h>
#include <string.h>

#include "term/utf8.h"

/* This exact example also runs against a damaged tower in test_battle. */
#define REPAIR_EXAMPLE \
    "  void on_turn_started(void) {\n" \
    "      if (my_kind() != ENGINEER) return;\n" \
    "      int x = my_x() + 1, y = my_y();\n" \
    "      int k = building_at(x, y);\n" \
    "      if (k == -TOWER) attack(EAST);\n" \
    "      else if (k == TOWER && !work_left(x, y)) {\n" \
    "          int p = integrity(x, y);\n" \
    "          if (p < 100) repair(EAST);\n" \
    "          else if (p == 100) reinforce(EAST);\n" \
    "      } else if (k == TOWER || look(x, y) == FLOOR)\n" \
    "          build(EAST, TOWER);\n" \
    "  }\n"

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
      "- Ctrl+E, na RatStudio, explica: a ideia antes de rodar, a conta da entrada que falhou, e por que a solução funciona.\n"
      "- A ajuda cresce com as falhas seguidas: uma pergunta, depois o que está acontecendo, depois uma dica de código.\n"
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
      "- Ctrl+E, in RatStudio, explains: the idea before a run, the input that failed worked out, and why the solution works.\n"
      "- Help grows with the failures in a row: a question, then what is happening, then a hint with code.\n"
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
      "  Ctrl+Q        no tutorial, volta à tela inicial\n"
      "  Ctrl+H        no tutorial, esconde ou mostra R-07\n"
      "# Teclado de notebook\n"
      "Se as teclas F mudam o brilho ou o volume, use Ctrl e o número: Ctrl+5 é F5, Ctrl+9 é F9. As configurações trocam o que o jogo mostra na tela: ^5 quer dizer Ctrl+5.\n"
      "  Ctrl+1..9     F1..F9\n"
      "  Ctrl+Enter    F5, rodar ou compilar\n"
      "  Alt+← Alt+→   PgUp e PgDn\n"
      "  Roda          rola textos e listas\n"
      "  Ctrl+End      fim da saída do terminal\n"
      "Outra saída: Fn+F5, ou Fn+ESC para travar as teclas F em muitos modelos.\n"
      "# RatStudio\n"
      "  F5            roda a missão\n"
      "  F6            trilha e RatBrain\n"
      "  F7            memória; PgUp e PgDn andam nos passos\n"
      "  Ctrl+E        explica a ideia, o erro ou a solução\n"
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
      "  Ctrl+Q        in the tutorial, back to the title\n"
      "  Ctrl+H        in the tutorial, hides or shows R-07\n"
      "# Laptop keyboards\n"
      "If the F keys change brightness or volume, use Ctrl and the number: Ctrl+5 is F5, Ctrl+9 is F9. The settings change what the game shows on screen: ^5 means Ctrl+5.\n"
      "  Ctrl+1..9     F1..F9\n"
      "  Ctrl+Enter    F5, run or build\n"
      "  Alt+← Alt+→   PgUp and PgDn\n"
      "  Wheel         scroll text and lists\n"
      "  Ctrl+End      latest terminal output\n"
      "Another way: Fn+F5, or Fn+ESC to lock the F keys on many models.\n"
      "# RatStudio\n"
      "  F5            runs the mission\n"
      "  F6            campaign and RatBrain\n"
      "  F7            memory; PgUp and PgDn walk the steps\n"
      "  Ctrl+E        explains the idea, the mistake or the solution\n"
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
      "  Alt+Shift+F     arruma a indentação e os comentários\n"
      "  F10 ou Ctrl+0   foco: o editor ocupa a tela inteira\n"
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
      "  Alt+Shift+F     tidies indentation and comments\n"
      "  F10 or Ctrl+0   focus: the editor takes the screen\n"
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
     {"# Ler a saída de ajuda\n"
      "PgUp/PgDn, Alt+←/→ ou a roda percorrem 512 linhas. Ctrl+End volta ao fim. ↑/↓ recuperam comandos. Tab completa. limpar apaga a saída.\n"
      "# Lugares\n"
      "  estudio       a RatStudio e suas missões\n"
      "  arena         a Arena dos ratos\n"
      "  manual        este manual\n"
      "  menu          tela inicial: saves e configurações\n"
      "  tutorial      o treino com R-07; o jogo fica salvo\n"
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
      "# Reading help output\n"
      "PgUp/PgDn, Alt+←/→ or the wheel browse 512 lines. Ctrl+End returns to the latest. ↑/↓ recall commands. Tab completes. clear erases output.\n"
      "# Places\n"
      "  studio        RatStudio and its missions\n"
      "  arena         the rats' Arena\n"
      "  handbook      this handbook\n"
      "  menu          title screen: saves and settings\n"
      "  tutorial      the practice with R-07; the game is saved\n"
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
    {"acumuladores", {"C: acumuladores e invariantes", "C: accumulators and invariants"},
     {"Um acumulador é uma variável que guarda o resultado até agora. Quase todo laço tem um.\n"
      "# Com que valor começar\n"
      "Com a resposta para nada lido ainda:\n"
      "- Somar ou contar: 0. A soma de nada é 0.\n"
      "- Multiplicar: 1. Com 0, tudo daria 0.\n"
      "- Maior ou menor: o primeiro valor lido. Com 0, uma lista só de negativos daria 0, que ninguém leu.\n"
      "# Onde criar\n"
      "Antes do laço. Criado dentro, ele recomeça a cada volta, e só o último valor sobra.\n"
      "  int n = ler();\n"
      "  int soma = 0;\n"
      "  for (int i = 0; i < n; i++) {\n"
      "      soma += ler();\n"
      "  }\n"
      "# Invariante: a frase que é sempre verdade\n"
      "Neste laço: antes de cada volta, soma é o total dos i valores já lidos. Para confiar num laço, confira três coisas:\n"
      "1. Vale no começo? i é 0, nada foi lido, soma é 0. Sim.\n"
      "2. Cada volta mantém? Lê um valor, soma, e i cresce 1. Sim.\n"
      "3. No fim, diz o que você quer? i é n: soma é o total de todos. Sim.\n"
      "Deu errado? Uma das três é falsa. Ande na memória (F7, PgDn) e ache a primeira volta em que a frase deixa de valer.\n"
      "# A mesma ideia em outros laços\n"
      "- Maior: antes de cada volta, maior é o maior dos já lidos.\n"
      "- Filtrar: as casas de 0 a q - 1 têm os escolhidos até agora.\n"
      "- Ordenar: depois de k passadas, os k maiores estão no fim.",
      "An accumulator is a variable that holds the result so far. Almost every loop has one.\n"
      "# What to start with\n"
      "The answer for nothing read yet:\n"
      "- Adding or counting: 0. The sum of nothing is 0.\n"
      "- Multiplying: 1. With 0, everything would be 0.\n"
      "- Largest or smallest: the first value read. With 0, a list of negatives would give 0, which nobody read.\n"
      "# Where to create it\n"
      "Before the loop. Created inside, it starts over on every turn, and only the last value is left.\n"
      "  int n = ler();\n"
      "  int soma = 0;\n"
      "  for (int i = 0; i < n; i++) {\n"
      "      soma += ler();\n"
      "  }\n"
      "# Invariant: the sentence that is always true\n"
      "In this loop: before each turn, soma is the total of the i values read so far. To trust a loop, check three things:\n"
      "1. Does it hold at the start? i is 0, nothing was read, soma is 0. Yes.\n"
      "2. Does each turn keep it? It reads a value, adds it, and i grows by 1. Yes.\n"
      "3. At the end, does it say what you want? i is n: soma is the total of all. Yes.\n"
      "Wrong answer? One of the three is false. Walk through the memory (F7, PgDn) and find the first turn where the sentence stops being true.\n"
      "# The same idea in other loops\n"
      "- Largest: before each turn, maior is the largest read so far.\n"
      "- Filtering: cells 0 to q - 1 hold the ones chosen so far.\n"
      "- Sorting: after k passes, the k largest are at the end."},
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
     {"O heap é memória que você pede e depois devolve. Neste exercício, use de 1 a 100 inteiros. Verifique o tamanho e o ponteiro antes de acessar v[0].\n"
      "  int n = ler();\n"
      "  if (n < 1 || n > 100) { return 0; }\n"
      "  int *v = malloc(n * sizeof(int));\n"
      "  if (v == NULL) { return 0; }\n"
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
      "The heap is memory you request and later release. In this exercise use 1 to 100 integers. Check the size and the pointer before reading v[0].\n"
      "  int n = ler();\n"
      "  if (n < 1 || n > 100) { return 0; }\n"
      "  int *v = malloc(n * sizeof(int));\n"
      "  if (v == NULL) { return 0; }\n"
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
    {"textos", {"C: char e textos", "C: char and text"},
     {"Um char guarda um byte: um número pequeno que costuma ser uma letra.\n"
      "  char letra = 'r';\n"
      "  printf(\"%c %d\\n\", letra, letra);   // r 114\n"
      "Um texto é um vetor de char que termina em \\0, um byte zero:\n"
      "  char nome[8] = \"rato\";\n"
      "  nome[0] = 'g';\n"
      "  printf(\"%s tem %d letras\\n\", nome, strlen(nome));\n"
      "\"rato\" ocupa 5 bytes: as 4 letras e o \\0. Esquecer desse byte é o erro mais comum.\n"
      "# Percorrer\n"
      "  for (int i = 0; nome[i] != '\\0'; i++) { putchar(nome[i]); }\n"
      "# Funções\n"
      "- strlen(s): quantas letras, sem o \\0\n"
      "- strcmp(a, b): 0 se são iguais; < 0 se a vem antes\n"
      "- strcpy(d, s): copia s para d, que precisa ter espaço\n"
      "- strcat(d, s): põe s no fim de d\n"
      "- strchr(s, 'x'): endereço da primeira 'x', ou NULL\n"
      "- atoi(s): o número escrito no texto\n"
      "# Cuidado\n"
      "- a == \"rato\" compara endereços. Use strcmp(a, \"rato\") == 0.\n"
      "- char *s = \"rato\" aponta para um texto que não pode mudar. Para mudar, use um vetor: char s[] = \"rato\".",
      "A char holds one byte: a small number that is usually a letter.\n"
      "  char letter = 'r';\n"
      "  printf(\"%c %d\\n\", letter, letter);   // r 114\n"
      "A text is an array of char ending in \\0, a zero byte:\n"
      "  char name[8] = \"rato\";\n"
      "  name[0] = 'g';\n"
      "  printf(\"%s has %d letters\\n\", name, strlen(name));\n"
      "\"rato\" takes 5 bytes: its 4 letters and the \\0. Forgetting that byte is the most common mistake.\n"
      "# Going through it\n"
      "  for (int i = 0; name[i] != '\\0'; i++) { putchar(name[i]); }\n"
      "# Functions\n"
      "- strlen(s): how many letters, without the \\0\n"
      "- strcmp(a, b): 0 if they are equal; < 0 if a comes first\n"
      "- strcpy(d, s): copies s to d, which needs the room\n"
      "- strcat(d, s): puts s at the end of d\n"
      "- strchr(s, 'x'): address of the first 'x', or NULL\n"
      "- atoi(s): the number written in the text\n"
      "# Careful\n"
      "- a == \"rato\" compares addresses. Use strcmp(a, \"rato\") == 0.\n"
      "- char *s = \"rato\" points to a text that cannot change. To change it, use an array: char s[] = \"rato\"."},
     true},
    {"structs", {"C: struct, enum e switch", "C: struct, enum and switch"},
     {"Uma struct junta o que pertence à mesma coisa. Um enum dá nomes a números. Uma variável fora das funções é global: todas a veem, e ela começa em zero.\n"
      "  #define LADO 12\n"
      "  enum { BUSCA, VOLTA, FOGE };   // 0, 1, 2\n"
      "  struct Rato {\n"
      "      int x;\n"
      "      int y;\n"
      "      int vida;\n"
      "  };\n"
      "  int mapa[LADO][LADO];          // global, uma matriz\n"
      "Uma função recebe o endereço da struct, e usa -> no lugar do ponto:\n"
      "  void cura(struct Rato *r) {\n"
      "      r->vida = 5;\n"
      "  }\n"
      "# switch: escolher por um número\n"
      "  int passo(int estado) {\n"
      "      switch (estado) {\n"
      "          case BUSCA:\n"
      "              return 1;\n"
      "          case FOGE:\n"
      "              return 2;\n"
      "          default:\n"
      "              break;\n"
      "      }\n"
      "      return 0;\n"
      "  }\n"
      "Sem break nem return, o programa continua no caso de baixo.\n"
      "# Tudo junto\n"
      "  int main(void) {\n"
      "      struct Rato r = {3, 4, 1};\n"
      "      r.x++;\n"
      "      cura(&r);\n"
      "      mapa[r.y][r.x] = 1;\n"
      "      printf(\"%d %d\\n\", r.vida, passo(FOGE));\n"
      "      return 0;\n"
      "  }\n"
      "typedef struct Rato Rato; dá um nome curto ao tipo.\n"
      "Na Arena cada turno é um programa novo, e as globais recomeçam. Entre turnos, use remember e share.\n"
      "# Ainda não existem na RatVM\n"
      "float, unsigned, union, goto, macros com parâmetros, ponteiro para função, e struct passada ou devolvida inteira por uma função.",
      "A struct keeps together what belongs to one thing. An enum gives names to numbers. A variable outside functions is global: all of them see it, and it starts at zero.\n"
      "  #define SIDE 12\n"
      "  enum { SEARCH, RETURN, FLEE };   // 0, 1, 2\n"
      "  struct Rat {\n"
      "      int x;\n"
      "      int y;\n"
      "      int health;\n"
      "  };\n"
      "  int map[SIDE][SIDE];             // global, a matrix\n"
      "A function takes the struct's address, and uses -> instead of the dot:\n"
      "  void heal(struct Rat *r) {\n"
      "      r->health = 5;\n"
      "  }\n"
      "# switch: choosing by a number\n"
      "  int pace(int state) {\n"
      "      switch (state) {\n"
      "          case SEARCH:\n"
      "              return 1;\n"
      "          case FLEE:\n"
      "              return 2;\n"
      "          default:\n"
      "              break;\n"
      "      }\n"
      "      return 0;\n"
      "  }\n"
      "Without break or return, the program goes on into the case below.\n"
      "# All together\n"
      "  int main(void) {\n"
      "      struct Rat r = {3, 4, 1};\n"
      "      r.x++;\n"
      "      heal(&r);\n"
      "      map[r.y][r.x] = 1;\n"
      "      printf(\"%d %d\\n\", r.health, pace(FLEE));\n"
      "      return 0;\n"
      "  }\n"
      "typedef struct Rat Rat; gives the type a short name.\n"
      "In the Arena each turn is a new program, and globals start over. Between turns, use remember and share.\n"
      "# Not in the RatVM yet\n"
      "float, unsigned, union, goto, macros with parameters, pointers to functions, and structs passed or returned whole by a function."},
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
      "- o programa passou de N passos sem terminar: laço infinito, ou trabalho demais.\n"
      "- divisão por zero: teste o divisor antes.\n"
      "- ler(): não há mais leituras: você leu mais do que a missão tinha.\n"
      "- acesso fora do limite: índice menor que 0, ou maior que n - 1. Num texto, quase sempre falta lugar para o \\0.\n"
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
      "- the program went over N steps without ending: an endless loop, or too much work.\n"
      "- division by zero: check the divisor first.\n"
      "- ler(): there are no more readings: you read more than the mission had.\n"
      "- out of bounds: an index below 0, or above n - 1.\n"
      "# Warnings\n"
      "The program runs, but be suspicious: a variable never read, or read before it has a value, is almost always a mistake."},
     false},
    {"resultado", {"Ler o resultado", "Reading the result"},
     {"# Batalha · depois de O pico da noite\n"
      "Leia o símbolo, a regra e o turno. O placar mostra seu valor à esquerda e o rival à direita. Uma vitória por força, por exemplo, pode valer mesmo com placar menor.\n"
      "  [+] vitória    [X] derrota    [=] empate\n"
      "Obras conta conclusões, Reparos inclui curas, Reforços conta aplicações e Obras perdidas exclui o ninho. Os totais são da sua colônia. Uma ordem interrompida não é um reparo.\n"
      "# Investigue uma decisão\n"
      "O destaque guarda o evento visível de maior prioridade. Uma queda de obra pesa mais que um reparo. Em empate de prioridade vale o mais recente. O destaque pode ter ocorrido muito antes do fim.\n"
      "No relatório, H abre o replay. Volte ao turno indicado e compare com o anterior. Em F3, aba 6, filtre os eventos. F2 abre o código. Mude uma condição e repita com a mesma semente.\n"
      "Experimento na oficina de torre: compare uma tentativa sem madeira com uma após a entrega. Confira a vida antes e depois. Rivais com engenheiros podem guardar madeira para o ninho e reforçar defesas sob ameaça.",
      "# Battle · after The night's peak\n"
      "Read the symbol, rule and turn. The score shows your worth on the left and the rival's on the right. Force, for example, can win even with a lower score.\n"
      "  [+] victory    [X] defeat    [=] draw\n"
      "Built counts completions, Repairs includes healing, Reinforced counts applications and Buildings lost excludes the nest. Totals cover your colony. An interrupted order is not a repair.\n"
      "# Investigate a decision\n"
      "The highlight keeps the highest priority visible event. A building falling ranks above a repair. The latest event wins ties. The highlight may come long before the end.\n"
      "From the report, H opens replay. Go back to the indicated turn and compare the previous one. In F3, tab 6, filter events. F2 opens the code. Change one condition and repeat with the same seed.\n"
      "Tower workshop experiment: compare a try without wood to one after delivery. Check health before and after. Rivals with engineers can save wood for the nest and reinforce defenses under threat."},
     false},
    {"repair", {"Oficina: reparar uma torre", "Workshop: repair a tower"},
     {"# Batalha · depois de aprender if e direções\n"
      "Em uma nova batalha livre, prepare um engenheiro uma casa a oeste de uma torre aliada danificada. EAST aponta para a direita.\n"
      "  ENGINEER -> TOWER\n"
      "Em F2, teste este bot em um projeto separado. F5 compila. Avance um turno em modo manual e veja a decisão em F3.\n"
      REPAIR_EXAMPLE
      "# Memória e custo · depois de A fita ao contrário\n"
      "Após vencer a Engenheira, abra rivais/engenheira-taticas.txt em F2. Ela guarda o turno do próximo reparo em 4. A busca usa 5 e 6 para x + 1 e y. Se escrever o turno em 6, a busca pode voltar à linha errada durante a interferência.\n"
      "No exemplo acima, k guarda o tipo de obra. Troque k por chamadas repetidas de building_at(x, y) nos testes e compare os passos em F3 na mesma situação. Guarde o resultado só enquanto o mapa não mudar.\n"
      "# Preveja antes de executar\n"
      "1. Observe building_at(x,y). O sinal negativo identifica a torre inimiga. attack(dir) pode destruí-la. A colônia atacante recebe sucata uma vez.\n2. integrity(x,y) devolve a vida em porcentagem inteira. 0 indica ausência ou falta de visão. De 1 a 25 a obra está crítica, de 26 a 99 está danificada. Uma torre ferida causa menos dano. Farms produzem menos e farms e estalagens abrigam menos.\n3. repair(dir) recupera até o limite. Cada reparo efetivo de obra ou ninho usa 1 madeira. Dano no alvo ou no reparador interrompe a ação sem cobrar madeira. Proteja os dois.\n4. A 100%, reinforce(dir) usa 1 pedra. Só um engenheiro reforça uma obra aliada pronta. O bônus é 1/4 da vida máxima, arredondado para cima. Acima de 100% ele não acumula.\n"
      "A primeira ação conta. As ações são void. Reparo, reforço e construção gastam 1 de fôlego, ataque gasta 2. As consultas usam passos da VM. Compare em F3 o que acontece com e sem madeira.\n"
      "Uma torre destruída libera a casa. Use build(dir, TOWER) para construir outra e pagar uma nova obra. Na torre pronta, build pede uma melhoria. Consulte F4 para os custos.",
      "# Battle · after if and directions\n"
      "In a new free battle, position an engineer one tile west of a damaged friendly tower. EAST points right.\n"
      "  ENGINEER -> TOWER\n"
      "In F2, try this bot in a separate project. F5 builds it. Advance one turn in manual mode and inspect the decision in F3.\n"
      REPAIR_EXAMPLE
      "# Memory and cost · after The tape in reverse\n"
      "After beating the Engineer, open rivais/engenheira-taticas.txt in F2. She stores the next repair turn in slot 4. The search uses 5 and 6 for x + 1 and y. Writing the turn in 6 can send a rat to the wrong row during jamming.\n"
      "In the example above, k holds the building type. Replace k in the conditions with repeated building_at(x, y) calls and compare steps in F3 in the same situation. Reuse the result only while the map stays unchanged.\n"
      "# Predict before running\n"
      "1. Read building_at(x,y). A negative sign identifies the enemy tower. attack(dir) can destroy it. The attacking colony receives scrap once.\n2. integrity(x,y) returns integer health percent. 0 means absent or unseen. At 1 through 25 the structure is critical, at 26 through 99 damaged. Damaged towers deal less damage. Farms produce less and farms and inns house fewer rats.\n3. repair(dir) restores health up to the cap. Each effective structure or nest repair costs 1 wood. Damage to the target or repairer interrupts work without charging wood. Protect both.\n4. At 100%, reinforce(dir) costs 1 stone. Only engineers brace a finished friendly structure. The bonus is 1/4 of maximum health rounded up. Above 100% it cannot stack.\n"
      "The first action counts. Actions return void. Repair, reinforcement and building cost 1 breath, attacking costs 2. Queries use VM steps. Compare turns with and without wood in F3.\n"
      "A destroyed tower frees the tile. Use build(dir, TOWER) to pay for a new one. On a finished tower, build requests an upgrade. See F4 for costs."},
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
      "- F3 mostra o que cada rato pediu, quanto valiam as variáveis nessa hora e por que foi recusado. Com PgUp e PgDn você anda no turno dele, linha por linha.\n"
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
      "- F3 shows what each rat asked for, what its variables held then and why it was refused. PgUp and PgDn walk through its turn, line by line.\n"
      "- V, in F1, shows only what the code can see.\n"
      "- The match repeats exactly: change one thing at a time, F5, R, and compare.\n"
      "- F4 has the full documentation."},
     false},
    {"batalha", {"Batalha de colônias", "Colony battles"},
     {"Digite batalha na mesa, ou tecle B na Arena. Sua colônia contra outra, cada uma com um programa. Na Arena você treina sozinho; aqui há obras, materiais e rival.\n"
      "# Os primeiros passos\n"
      "1. Escolha mapa, terreno e adversário com as setas. Comece pela Distraída, em 12 x 12 ou 32 x 32. Enter começa.\n"
      "2. Espaço começa, e a batalha corre até a próxima rodada ou até um erro no programa. + acelera, e 1 a 6 ligam outras paradas.\n"
      "3. Quando a rodada vira, leia o painel. F6 leva à linha do seu código que sente a mudança. Reescreva, e Espaço segue.\n"
      "4. No fim, leia o relatório: a coluna vermelha diz onde o rival foi melhor. Mude uma coisa, e Espaço joga de novo no mesmo mapa.\n"
      "# Boas primeiras mudanças\n"
      "- build(dir, FARM) quando affordable(FARM): bytes sem andar.\n"
      "- gather() num bosque (GROVE): a madeira das próximas fazendas.\n"
      "- recruit(WORKER) em on_colony_turn enquanto population() for menor que population_max().\n"
      "- build(dir, TOWER) perto do ninho, se o rival ataca.\n"
      "- share e shared para dois ratos não buscarem o mesmo depósito.\n"
      "# No mapa\n"
      "Z zoom, F10 ou Ctrl+0 mapa na tela toda, V visões, Tab outro rato, H replay.\n"
      "Suas letras são claras e as do rival, vermelhas: r operário, x explorador, s soldado, a atirador, e engenheiro, c carregador, m médico, p pedreiro. ♦ bytes, ♣ madeira, ≡ sucata, ▓ parede, que vira pedra. Obras: A armazém, F fazenda, T torre, Q quartel, L laboratório, R radar, E estalagem, C clínica, K cozinha, O oficina, D arquivo, M monumento, com o nível ao lado; == cano, ## cerca, ░▒▓ obra em andamento.\n"
      "Com o cursor num rato, a CÉLULA diz o que a classe dele faz de especial. Na tabela, a barra de calor mostra quem pensa demais.\n"
      "# Conquista, aliado e liga\n"
      "Em Partida, a conquista são oito setores em fila: a colônia leva adiante o que pesquisou e parte dos bytes. Perder não tira nada, e o setor que resiste gasta parte do que tinha.\n"
      "Em Aliado, outro programa dirige metade dos seus ratos. Combinem com share e shared.\n"
      "L joga o seu programa contra todos os adversários, no mesmo mapa. V, contra as suas versões anteriores. C compara duas versões em muitos mapas: veja a página da bancada.\n"
      "# Contra um amigo\n"
      "Cada um escreve a colônia no próprio save, neste computador. Em Adversário, escolha o jogo do outro.\n"
      "F4 tem todas as funções e preços.",
      "Type battle at the desk, or press B in the Arena. Your colony against another, each with a program. In the Arena you train alone; here there are works, materials and a rival.\n"
      "# First steps\n"
      "1. Choose map, terrain and opponent with the arrows. Start with the Scatterbrain, at 12 x 12 or 32 x 32. Enter starts.\n"
      "2. Space starts it, and the battle runs until the next round or a mistake in the program. + speeds up, and 1 to 6 turn on other stops.\n"
      "3. When the round turns, read the panel. F6 goes to the line of your code that feels the change. Rewrite, and Space goes on.\n"
      "4. At the end, read the report: red numbers say where the rival did better. Change one thing, and Space plays again on the same map.\n"
      "# Good first changes\n"
      "- build(dir, FARM) when affordable(FARM): bytes without walking.\n"
      "- gather() in a grove (GROVE): the wood of the next farms.\n"
      "- recruit(WORKER) in on_colony_turn while population() is below population_max().\n"
      "- build(dir, TOWER) near the nest, if the rival attacks.\n"
      "- share and shared so two rats do not go for the same deposit.\n"
      "# On the map\n"
      "Z zoom, F10 or Ctrl+0 the map on the whole screen, V views, Tab another rat, H replay.\n"
      "Your letters are bright and the rival's are red: r worker, x scout, s soldier, a slinger, e engineer, c carrier, m medic, p miner. ♦ bytes, ♣ wood, ≡ scrap, ▓ wall, which turns into stone. Works: A store, F farm, T tower, Q barracks, L lab, R radar, E inn, C clinic, K kitchen, O workshop, D archive, M monument, with the level beside; == pipe, ## fence, ░▒▓ being built.\n"
      "With the cursor on a rat, CELL says what its class does that no other does. In the table, the heat bar shows who thinks too much.\n"
      "# Conquest, ally and league\n"
      "In Match, the conquest is eight sectors in a row: the colony takes along what it researched and part of the bytes. Losing takes nothing away, and the sector that holds out spends part of what it had.\n"
      "In Ally, another program runs half of your rats. Agree through share and shared.\n"
      "L plays your program against every opponent, on the same map. V, against your earlier versions. C compares two versions on many maps: see the page of the bench.\n"
      "# Against a friend\n"
      "Each writes a colony in their own save, on this computer. In Opponent, choose the other's game.\n"
      "F4 has every function and price."},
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

#define OWN_PAGES ((int)(sizeof pages / sizeof pages[0]))

/* The last page of this file stays the last of all. */
static const struct {
    const HandbookPage *first;
    int count;
} parts[] = {
    {pages, OWN_PAGES - 1},
    {handbook_run_pages, HANDBOOK_RUN_PAGES},
    {handbook_colony_pages, HANDBOOK_COLONY_PAGES},
    {handbook_battle_pages, HANDBOOK_BATTLE_PAGES},
    {&pages[OWN_PAGES - 1], 1},
};

int handbook_count(void)
{
    return OWN_PAGES + HANDBOOK_RUN_PAGES + HANDBOOK_COLONY_PAGES + HANDBOOK_BATTLE_PAGES;
}

const HandbookPage *handbook_page(int i)
{
    int part = 0;
    while (i >= parts[part].count) {
        i -= parts[part++].count;
    }
    return &parts[part].first[i];
}

int handbook_index(const char *id)
{
    for (int i = 0; i < handbook_count(); i++) {
        if (strcmp(handbook_page(i)->id, id) == 0) {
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
            bool in_title = mentions(handbook_page(i)->title[lang], query);
            if (pass == 0 ? in_title : !in_title && mentions(handbook_page(i)->body[lang], query)) {
                out[n++] = i;
            }
        }
    }
    return n;
}
