/* Academy cards: programming, the editor and memory. */
#include "guide/guide_parts.h"

/* --- Module 0: What is programming? --------------------------------------------- */

static const GuideCard mod_programming_cards[] = {
    {
        .heading = {"1. O que é uma Linguagem de Programação?",
                    "1. What is a Programming Language?"},
        .diagram = {
            "  Ideia humana         Código em C            Ação do rato\n"
            "  \"anda pra lá\"   -->  move(EAST);       -->  r1 vai para leste!",
            "  Human idea           C Code                 Rat action\n"
            "  \"walk over there\" -> move(EAST);       -->  r1 walks east!"},
        .body = {
            "Entre humanos, falar \"pega aquilo ali\" funciona porque a gente adivinha o contexto. "
            "Computadores (e ratos robóticos!) são super rápidos, mas levam tudo 100% ao pé da letra.\n"
            "Uma LINGUAGEM DE PROGRAMAÇÃO — aqui usamos C — é um vocabulário preciso de palavras e "
            "regras (como int, if, while, move) para dar ordens sem nenhuma dúvida!",
            "With humans, saying \"grab that thing\" works because we guess the context. "
            "Computers (and robotic rats!) are super fast, yet take every single word literally.\n"
            "A PROGRAMMING LANGUAGE — here we use C — is a precise vocabulary of words and "
            "rules (like int, if, while, move) to give orders with zero ambiguity!"},
    },
    {
        .heading = {"2. O que é um Programa?",
                    "2. What is a Program?"},
        .diagram = {
            "  ┌─ bot.c (um programa = uma receita de passos) ───────────┐\n"
            "  │  if (my_load() > 0)  drop();     // estou cheio? entrego │\n"
            "  │  else                move(EAST); // senão, ando a leste  │\n"
            "  └──────────────────────────────────────────────────────────┘",
            "  ┌─ bot.c (a program = a recipe of steps) ─────────────────┐\n"
            "  │  if (my_load() > 0)  drop();     // carrying? deliver    │\n"
            "  │  else                move(EAST); // else walk east       │\n"
            "  └──────────────────────────────────────────────────────────┘"},
        .body = {
            "Um PROGRAMA é uma receita passo a passo escrita em um arquivo de texto (como missao1.c ou bot.c). "
            "Sozinho no disco, o arquivo não faz nada — assim como uma receita de bolo no caderno não assa sozinha!\n"
            "No RatOS, você escreve programas para consertar a máquina (RatStudio) e para dar cérebro aos ratos (Arena e Modo História).",
            "A PROGRAM is a step-by-step recipe written in a text file (like missao1.c or bot.c). "
            "Sitting on disk, the file does nothing — just like a cake recipe in a notebook does not bake itself!\n"
            "In RatOS, you write programs to repair the machine (RatStudio) and to give brains to your rats (Arena and Story Mode)."},
    },
    {
        .heading = {"3. Como um Programa é Executado?",
                    "3. How is a Program Executed?"},
        .diagram = {
            "  [1. Código .c] --> [2. Compilador/RatVM] --> [3. Memória + CPU] --> [4. Resultado!]\n"
            "  texto que você     confere a gramática       caixinhas (variáveis)  texto na tela ou\n"
            "  escreve            e traduz p/ máquina       + 1 instrução por vez  rato agindo!",
            "  [1. .c Source] --> [2. Compiler/RatVM]   --> [3. Memory + CPU]  --> [4. Result!]\n"
            "  text you write     checks grammar and        labeled boxes (vars)   screen output or\n"
            "                     translates for machine    + 1 step at a time     a rat acting!"},
        .body = {
            "Quando você aperta F5 (rodar/compilar), 3 mágicas acontecem em milissegundos:\n"
            "1) O COMPILADOR lê seu texto. Se faltar um ';' no fim da frase, ele avisa na hora (erro de sintaxe).\n"
            "2) A MEMÓRIA guarda números em caixinhas com nome: int queijo = 4;\n"
            "3) A CPU executa linha por linha, na ordem! Em F7 você vê a memória viva passo a passo!",
            "When you press F5 (run/build), 3 cool things happen in milliseconds:\n"
            "1) The COMPILER reads your text. Missing a ';' at the end? It tells you right away (syntax error).\n"
            "2) MEMORY stores numbers in labeled boxes: int cheese = 4;\n"
            "3) The CPU runs line by line, in order! With F7 you can watch memory live step by step!"},
    },
    {
        .heading = {"4. Mini-Desafio: Pense como a CPU!",
                    "4. Mini-Challenge: Think like the CPU!"},
        .diagram = {
            "  int queijo = 3;          // caixa 'queijo' recebe 3\n"
            "  queijo = queijo + 2;     // lê 3, soma 2, guarda de volta",
            "  int cheese = 3;          // box 'cheese' gets 3\n"
            "  cheese = cheese + 2;     // reads 3, adds 2, stores back"},
        .body = {
            "Teste seu superpoder agora! A CPU roda a linha 1 e depois a linha 2. "
            "Aperte 1, 2 ou 3 no teclado para responder:",
            "Test your superpower right now! The CPU runs line 1, then line 2. "
            "Press 1, 2 or 3 on your keyboard to answer:"},
        .quiz = {
            .has_quiz = true,
            .question = {"Quanto fica guardado na caixa 'queijo' no final?",
                         "What number is stored inside box 'cheese' at the end?"},
            .choices = {
                {"1) 3 (não mudou)", "1) 3 (unchanged)"},
                {"2) 5 (3 + 2)",     "2) 5 (3 + 2)"},
                {"3) 32 (grudou)",   "3) 32 (glued together)"},
            },
            .correct = 1,
            .ok_reply = {"SQUEAK! Exato: 5! A CPU lê o valor antigo (3), soma 2 e atualiza a caixa. Você já pensa como programador!",
                         "SQUEAK! Exact: 5! The CPU reads the old value (3), adds 2 and updates the box. You already think like a coder!"},
            .wrong_reply = {"Quase! Em C, '=' quer dizer 'guarde aqui'. Ele calcula 3 + 2 (= 5) e coloca 5 dentro da caixa! Tente apertar 2.",
                            "Almost! In C, '=' means 'store here'. It computes 3 + 2 (= 5) and puts 5 in the box! Try pressing 2."},
        },
    },
    {
        .heading = {"5. Funções: quem chama a main?",
                    "5. Functions: who calls main?"},
        .has_whiteboard = true, .whiteboard = DIAG_FUNCTIONS,
        .body = {
            "Uma função é um trecho com nome: recebe valores, trabalha e devolve um resultado com return. A main é a função "
            "por onde o programa começa, e quem a chama é o sistema. O return 0; do fim responde que deu tudo certo. "
            "Pratique nas missões 'saida', 'area' e 'senha'.",
            "A function is a named piece of code: it takes values, works and gives a result back with return. main is the "
            "function where the program starts, and the system calls it. The return 0; at the end answers that all went well. "
            "Practice in missions 'saida', 'area' and 'senha'."},
    },
    {
        .heading = {"6. Desenhar com Laços",
                    "6. Drawing with Loops"},
        .has_whiteboard = true, .whiteboard = DIAG_PATTERNS,
        .body = {
            "Escadas, pirâmides e losangos treinam o laço dentro de laço. Antes de escrever, faça a tabela no papel: "
            "em cada linha, quantos espaços e quantos asteriscos? A fórmula sai dela. "
            "Pratique em 'escada', 'piramide', 'losango' e 'tela'.",
            "Staircases, pyramids and diamonds train the loop inside a loop. Before writing, make the table on paper: "
            "on each line, how many spaces and how many stars? The formula comes from it. "
            "Practice in 'escada', 'piramide', 'losango' and 'tela'."},
    },
    {
        .heading = {"7. O Segredo de Se Divertir Programando",
                    "7. The Secret to Having Fun Coding"},
        .diagram = {
            "  Testar (F5) --> Deu erro? Oba, pista! --> Espiar (F7 / F3) --> Ajustar --> Funciona!",
            "  Run (F5)    --> Error? Great, a clue! --> Inspect (F7/F3)  --> Tweak   --> It works!"},
        .body = {
            "Programadores experientes erram O TEMPO TODO! A diferença é que erro não é nota baixa — é um radar dizendo onde ajustar.\n"
            "No RatOS nada quebra de verdade: Ctrl+Z desfaz tudo e Ctrl+R volta o código original. "
            "Experimente, faça perguntas ao Ctrl+E, e comemore cada rato que obedece seu código!",
            "Experienced programmers make mistakes ALL THE TIME! An error is not a bad grade — it is a radar telling you where to tweak.\n"
            "In RatOS nothing ever really breaks: Ctrl+Z undoes everything and Ctrl+R restores starter code. "
            "Experiment freely, ask Ctrl+E for hints, and celebrate every rat that obeys your code!"},
    },
};

/* --- Module 1: Friendly Text Editor + Hands-On Sandbox -------------------------- */

static const GuideCard mod_editor_cards[] = {
    {
        .heading = {"1. O Editor de Texto Não Morde!",
                    "1. The Text Editor Won't Bite!"},
        .diagram = {
            "   1 │ // isto é um comentário (anotação só para você)\n"
            "   2 │ int queijo = 4;█   <-- o cursor mostra onde a letra entra\n"
            "   ^-- número da linha (ajuda a achar qualquer linha rápido!)",
            "   1 │ // this is a comment (a note just for you)\n"
            "   2 │ int cheese = 4;█   <-- cursor shows where letters go\n"
            "   ^-- line number (helps you spot any line right away!)"},
        .body = {
            "Um editor de código pode intimidar no começo com números, cores e o cursor piscando — mas ele é só um caderno inteligente!\n"
            "As cores NÃO são regras extras: o editor pinta palavras do C, números e comentários só para ficar mais gostoso de ler. "
            "Você pode usar tanto o teclado (setas) quanto o mouse (clicar, arrastar e rolar).",
            "A code editor can feel intimidating at first with line numbers, colors and a blinking cursor — yet it is just a smart notebook!\n"
            "Colors are NOT extra rules: the editor tints C keywords, numbers and comments simply to make reading easier. "
            "You can use either the keyboard (arrow keys) or the mouse (click, drag and scroll)."},
    },
    {
        .heading = {"2. Sua Rede de Segurança: Errar é 100% Reversível!",
                    "2. Your Safety Net: Mistakes Are 100% Reversible!"},
        .diagram = {
            "  Ctrl+Z          DESFAZ o último passo (até 64 vezes seguidas!)\n"
            "  Ctrl+Y          REFAZ se você desfez demais\n"
            "  Ctrl+R          Restaura o arquivo inicial da missão inteirinho\n"
            "  Shift+Setas     Seleciona texto · Ctrl+C copia · Ctrl+V cola",
            "  Ctrl+Z          UNDOES the last edit (up to 64 steps back!)\n"
            "  Ctrl+Y          REDOES if you undid one step too far\n"
            "  Ctrl+R          Restores the mission's original starter file\n"
            "  Shift+Arrows    Selects text · Ctrl+C copies · Ctrl+V pastes"},
        .body = {
            "O maior segredo para perder o medo do editor: VOCÊ NÃO CONSEGUE ESTRAGAR NADA AQUI!\n"
            "Apagou uma função inteira sem querer? Aperte Ctrl+Z e ela volta na hora! "
            "Quer testar uma ideia maluca? Teste! Se não der certo, Ctrl+Z ou Ctrl+R traz tudo de volta.",
            "The biggest secret to feeling at home in an editor: YOU CANNOT BREAK ANYTHING HERE!\n"
            "Accidentally erased a whole function? Press Ctrl+Z and it comes right back! "
            "Want to try a wild idea? Go for it! If it fails, Ctrl+Z or Ctrl+R brings everything back."},
    },
    {
        .heading = {"3. O Editor Trabalha JUNTO Com Você",
                    "3. The Editor Works WITH You"},
        .diagram = {
            "  ( [ { \"        fecha o par sozinho: você digita '(' e ganha '()'\n"
            "  Tab            aceita sugestões de comandos (ex: pri + Tab -> printf)\n"
            "  Ctrl+/         transforma a linha em comentário (ou desfaz!)\n"
            "  Alt+Shift+F    alinha e indenta todo o código automaticamente!",
            "  ( [ { \"        auto-closes pairs: type '(' and get '()'\n"
            "  Tab            accepts suggestions (e.g. pri + Tab -> printf)\n"
            "  Ctrl+/         toggles a line as a comment (or uncomments!)\n"
            "  Alt+Shift+F    auto-aligns and indents your entire file!"},
        .body = {
            "Você não precisa digitar tudo na mão nem sofrer alinhando espaços! "
            "O editor fecha parênteses e chaves, sugere nomes de funções enquanto você digita e organiza toda a indentação com Alt+Shift+F.\n"
            "E quando você aperta F5, o editor acende a linha exata com ✗ se faltar um ';'.",
            "You never have to type everything by hand or fight with spacing! "
            "The editor closes parentheses and braces, suggests function names as you type and tidies all indentation with Alt+Shift+F.\n"
            "And when you press F5, the editor marks the exact line with ✗ if a ';' is missing."},
    },
    {
        .heading = {"4. Mão na Massa: Sandbox do Editor (Sem Pressão!)",
                    "4. Hands-On: Editor Sandbox (Zero Pressure!)"},
        .diagram = {
            "  5 micro-desafios no editor REAL com o R-07 torcendo por você:\n"
            "    1) Digitar  ->  2) Apagar BUG  ->  3) Testar Ctrl+Z!\n"
            "    4) Nova linha / Alt+Shift+F   ->  5) Consertar ';' e rodar F5!",
            "  5 micro-drills in the REAL editor with R-07 cheering you on:\n"
            "    1) Type     ->  2) Delete BUG  ->  3) Test Ctrl+Z!\n"
            "    4) New line / Alt+Shift+F     ->  5) Fix ';' and run F5!"},
        .body = {
            "Nada substitui sentir as teclas na prática! Responda rapidinho e aperte ENTER para abrir o Sandbox do Editor: "
            "você pode digitar, errar de propósito, desfazer com Ctrl+Z e rodar um código C real!",
            "Nothing beats trying the keys for real! Answer quickly and press ENTER to open the Editor Sandbox: "
            "type freely, break code on purpose, undo with Ctrl+Z and run a real C program!"},
        .quiz = {
            .has_quiz = true,
            .question = {"Você apagou 5 linhas sem querer no editor. Qual tecla salva o dia?",
                         "You accidentally deleted 5 lines in the editor. Which key saves the day?"},
            .choices = {
                {"1) Ctrl+Z (Desfazer)", "1) Ctrl+Z (Undo)"},
                {"2) Desligar o PC",     "2) Unplug the PC"},
                {"3) Chutar a CPU",      "3) Kick the CPU"},
            },
            .correct = 0,
            .ok_reply = {"PERFEITO! Ctrl+Z desfaz passo a passo — é o melhor amigo de todo programador! Aperte ENTER para brincar no Sandbox!",
                         "SPOT ON! Ctrl+Z undoes step by step — every coder's best friend! Press ENTER to play in the Sandbox!"},
            .wrong_reply = {"Haha, calma! A tecla mágica que traz tudo de volta instantaneamente é Ctrl+Z. Tente apertar 1!",
                            "Haha, breathe easy! The magic key that brings everything back instantly is Ctrl+Z. Try pressing 1!"},
        },
        .launches_sandbox = true,
        .tour_cta = {"ENTER: Abrir Sandbox Prático do Editor (5 passos sem medo!)",
                     "ENTER: Open Hands-On Editor Sandbox (5 fearless steps!)"},
    },
};

/* --- Module 2: Types, Arrays, Matrices, Pointers & Heap (Live Whiteboard) ------- */

static const GuideCard mod_memory_cards[] = {
    {
        .heading = {"1. Tipos Primitivos: Caixas de Tamanhos Diferentes",
                    "1. Primitive Types: Boxes of Different Sizes"},
        .has_whiteboard = true, .whiteboard = DIAG_TYPES,
        .body = {
            "Aperte Espaço/Tab para ver o R-07 desenhar cada quadro! Em C, escolher o tipo define quantos bytes a caixa "
            "ocupa e como a conta funciona: char (1B), short (2B), int (4B) e double (8B). Pratique na missão 'tipos'!",
            "Press Space/Tab to watch R-07 draw each frame! In C, choosing a type picks box size and math rules: "
            "char (1B), short (2B), int (4B) and double (8B). Practice right away in mission 'tipos'!"},
    },
    {
        .heading = {"2. Vetores 1D: Casas Vizinhas na Memória",
                    "2. 1D Arrays: Neighboring Boxes in Memory"},
        .has_whiteboard = true, .whiteboard = DIAG_ARRAYS,
        .body = {
            "Um vetor int v[4] coloca 4 inteiros lado a lado na RAM (+4 bytes cada). Por isso índices começam em 0 "
            "e v[i] é exatamente *(v + i)! Pratique sem saltos bruscos em 'soma_v', 'inverter' e 'buscar'!",
            "An array int v[4] places 4 ints side by side in RAM (+4 bytes each). That is why indices start at 0 "
            "and v[i] equals *(v + i)! Practice smoothly across 'soma_v', 'inverter' and 'buscar'!"},
    },
    {
        .heading = {"3. Matrizes 2D & Preparação para BFS",
                    "3. 2D Matrices & Stepping Toward BFS"},
        .has_whiteboard = true, .whiteboard = DIAG_MATRIX,
        .body = {
            "Mapas da Arena e labirintos são matrizes 2D: m[y][x] (linha y primeiro, coluna x depois). "
            "Na memória plana (ou no heap!), a fórmula y * largura + x encontra qualquer casa. Pratique em 'grade' e 'mapa_din'!",
            "Arena maps and mazes are 2D matrices: m[y][x] (row y first, column x second). "
            "In flat RAM (or on the heap!), y * width + x finds every cell. Practice in 'grade' and 'mapa_din'!"},
    },
    {
        .heading = {"4. Ponteiros: O Mapa do Tesouro (& e *)",
                    "4. Pointers: The Treasure Map (& and *)"},
        .has_whiteboard = true, .whiteboard = DIAG_POINTERS,
        .body = {
            "Um ponteiro não guarda o queijo — guarda o ENDEREÇO onde o queijo está! '&x' descobre o endereço e '*p' "
            "segue a seta até o valor original. Comece devagar em 'endereco', depois 'troca', 'extremos' e 'ponteiro_v'!",
            "A pointer does not hold the cheese — it holds the ADDRESS where the cheese sits! '&x' finds the address "
            "and '*p' follows the arrow to the original value. Start gently in 'endereco', then 'troca' and 'ponteiro_v'!"},
    },
    {
        .heading = {"5. Heap Dinâmico: malloc, calloc e free!",
                    "5. Dynamic Heap: malloc, calloc and free!"},
        .has_whiteboard = true, .whiteboard = DIAG_DYNAMIC,
        .body = {
            "Variáveis locais morrem no return; o Heap (0x8000) vive até você chamar free(p)! "
            "Use calloc quando quiser tudo zerado e malloc quando for preencher na hora. Teste seu olhar abaixo:",
            "Local variables vanish on return; the Heap (0x8000) lives until you call free(p)! "
            "Use calloc when you need zeroes and malloc when you overwrite right away. Quick check below:"},
        .quiz = {
            .has_quiz = true,
            .question = {"Qual alocador já entrega o bloco do heap inteiro preenchido com zeros?",
                         "Which allocator hands over a heap block already filled with zeroes?"},
            .choices = {
                {"1) calloc(n, sizeof(int))", "1) calloc(n, sizeof(int))"},
                {"2) malloc(n * sizeof(int))", "2) malloc(n * sizeof(int))"},
                {"3) free(p)",                 "3) free(p)"},
            },
            .correct = 0,
            .ok_reply = {"EXATO! calloc zera todos os bytes (ótimo p/ contadores e tabelas de visitados!). E nunca esqueça o free(p)!",
                         "EXACT! calloc zeroes every byte (great for counters and visited tables!). And always pair with free(p)!"},
            .wrong_reply = {"Dica: malloc entrega bytes crus sem zerar; quem garante tudo 0 desde o início é calloc (opção 1)!",
                            "Hint: malloc leaves raw bytes uninitialized; calloc (option 1) guarantees all zeroes from the start!"},
        },
    },
};

const GuideModule guide_programming = {
    .id = "programacao",
    .title = {"O que é Programar? (Do Zero!)", "What is Programming? (From Zero!)"},
    .subtitle = {"Linguagem, programas e execução", "Language, programs & execution"},
    .summary = {
        "Nunca programou? Comece aqui! Em 7 cartões visuais (com mini-desafio!), R-07 explica o que é uma linguagem "
        "de programação, o que é um programa, como a CPU e a memória executam seu código e como se divertir aprendendo.",
        "Never coded before? Start here! In 7 visual cards (with a mini-challenge!), R-07 explains what a programming "
        "language is, what a program is, how CPU and memory run your code and how to have fun learning."},
    .cards = mod_programming_cards,
    .card_count = (int)(sizeof mod_programming_cards / sizeof mod_programming_cards[0]),
};

const GuideModule guide_editor = {
    .id = "editor-amigo",
    .title = {"O Editor de Texto é Seu Amigo", "The Text Editor Is Your Friend"},
    .subtitle = {"Cursor, Ctrl+Z + Sandbox ao vivo!", "Cursor, Ctrl+Z + Live Sandbox!"},
    .summary = {
        "O cursor piscando ainda intimida? Perca o medo em 2 minutos! Entenda cores, números de linha, Ctrl+Z e "
        "pratique num Sandbox interativo real para digitar, apagar, errar de propósito, desfazer e rodar C sem pressão!",
        "Does the blinking cursor still feel intimidating? Feel at home in 2 minutes! Learn colors, line numbers, "
        "Ctrl+Z and practice in a real interactive Sandbox to type, erase, break code, undo and run C pressure-free!"},
    .cards = mod_editor_cards,
    .card_count = (int)(sizeof mod_editor_cards / sizeof mod_editor_cards[0]),
};

const GuideModule guide_memory = {
    .id = "tipos-ponteiros-heap",
    .title = {"Tipos, Vetores, Ponteiros & Heap", "Types, Arrays, Pointers & Heap"},
    .subtitle = {"Lousa Viva desenhada pelo R-07!", "Live animated R-07 Whiteboard!"},
    .summary = {
        "Assista os ratinhos desenhando na lousa passo a passo: tipos primitivos (char, int, double, sizeof), "
        "vetores 1D contíguos, matrizes 2D (m[y][x] e y*W+x), ponteiros (& e *) e heap dinâmico (malloc/calloc/free)!",
        "Watch the little rats draw step by step on the whiteboard: primitive types (char, int, double, sizeof), "
        "contiguous 1D arrays, 2D matrices (m[y][x] & y*W+x), pointers (& and *) and dynamic heap (malloc/calloc/free)!"},
    .cards = mod_memory_cards,
    .card_count = (int)(sizeof mod_memory_cards / sizeof mod_memory_cards[0]),
};
