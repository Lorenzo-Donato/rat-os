#include "core/guide.h"

#include <stddef.h>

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
        .heading = {"5. O Segredo de Se Divertir Programando",
                    "5. The Secret to Having Fun Coding"},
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

/* --- Module 3: How to use RatOS & the Terminal ---------------------------------- */

static const GuideCard mod_ratos_cards[] = {
    {
        .heading = {"1. O Mapa do RatOS (Os 4 Cantos da Máquina)",
                    "1. The RatOS Map (4 Corners of the Machine)"},
        .diagram = {
            "  ┌─ TERMINAL (Mesa) ──────────────────────────────────────┐\n"
            "  │  estudio  -> Aprender C do zero em missões curtas       │\n"
            "  │  historia -> Campanha linear (10 caps: do zero até BFS!)│\n"
            "  │  pratica  -> Arena livre para treinar e testar bots     │\n"
            "  │  F9       -> Manual com busca instantânea em toda tela  │\n"
            "  └────────────────────────────────────────────────────────┘",
            "  ┌─ TERMINAL (Desk) ──────────────────────────────────────┐\n"
            "  │  studio   -> Learn C from scratch in bite-sized missions│\n"
            "  │  story    -> Linear campaign (10 chapters: zero to BFS!)│\n"
            "  │  practice -> Free Arena sandbox to train & test bots    │\n"
            "  │  F9       -> Instant searchable Handbook on any screen  │\n"
            "  └────────────────────────────────────────────────────────┘"},
        .body = {
            "Você escolhe como quer jogar! Quer aprender C com calma? Digite estudio. "
            "Quer aprender direto comandando ratos em batalhas progressivas? Digite historia. "
            "Quer brincar na Arena e testar ideias sem compromisso? Digite pratica!",
            "You choose how to play! Want to learn C gently? Type studio. "
            "Want to learn right away by commanding rats in progressive battles? Type story. "
            "Want to tinker in the Arena with zero pressure? Type practice!"},
    },
    {
        .heading = {"2. O que é o Terminal (e por que ele é legal)?",
                    "2. What is the Terminal (and why is it cool)?"},
        .diagram = {
            "  operador@ratos:~$ historia█\n"
            "  └─ quem ─┘ └pasta┘ └─ comando que você digita + Enter",
            "  operador@ratos:~$ story█\n"
            "  └─ who ──┘ └folder┘ └─ command you type + Enter"},
        .body = {
            "Um terminal parece sério porque só tem texto, mas é super simples: é como mandar uma mensagem de texto pro computador!\n"
            "Você digita uma palavra curta (como ajuda, estudio ou historia), aperta Enter, e o RatOS executa na hora. "
            "Se errar uma letra (ex: estduio), o RatOS até sugere o que você quis dizer!",
            "A terminal looks serious because it is text-only, yet it is super simple: it is like texting the computer!\n"
            "You type a short word (like help, studio or story), press Enter, and RatOS runs it immediately. "
            "If you mistype a word (like studo), RatOS even suggests what you meant!"},
    },
    {
        .heading = {"3. Superpoderes do Terminal",
                    "3. Terminal Superpowers"},
        .diagram = {
            "  Tab         completa comandos e nomes de arquivo sozinho!\n"
            "  ↑ / ↓       repete comandos que você já digitou antes\n"
            "  PgUp / PgDn rola mensagens antigas (Ctrl+End volta ao fim)\n"
            "  ls · tree   lista arquivos do seu bot (cd arena / cat bot.c)\n"
            "  radio       controla a RAT-FM (Alt+N prox, Alt+M modo)",
            "  Tab         auto-completes commands and file names for you!\n"
            "  ↑ / ↓       recalls commands you typed earlier\n"
            "  PgUp / PgDn scrolls past output (Ctrl+End jumps to bottom)\n"
            "  ls · tree   lists your bot files (cd arena / cat bot.c)\n"
            "  radio       controls RAT-FM (Alt+N next, Alt+M mode)"},
        .body = {
            "Ninguém decora tudo no terminal! Use Tab o tempo todo: digite 'his' + Tab e vira 'historia'. "
            "E digite 'explain move()' para ver o cartão de qualquer comando dos ratos direto na mesa!",
            "Nobody memorizes everything in a terminal! Use Tab all the time: type 'sto' + Tab and it becomes 'story'. "
            "And type 'explain move()' to see the card of any rat command right at the desk!"},
    },
    {
        .heading = {"4. Mini-Desafio + Tour Prático no Terminal!",
                    "4. Mini-Challenge + Live Terminal Tour!"},
        .diagram = {
            "  operador@ratos:~$ est[ ??? ]  -->  operador@ratos:~$ estudio",
            "  operador@ratos:~$ stu[ ??? ]  -->  operador@ratos:~$ studio"},
        .body = {
            "Responda rapidinho e depois aperte ENTER para fazer um tour prático de 1 minuto no terminal real com o R-07!",
            "Quick check first — then press ENTER to run a 1-minute hands-on tour in the real terminal with R-07!"},
        .quiz = {
            .has_quiz = true,
            .question = {"Qual tecla completa o comando sozinho no terminal?",
                         "Which key auto-completes commands in the terminal?"},
            .choices = {
                {"1) Tab",   "1) Tab"},
                {"2) Esc",   "2) Esc"},
                {"3) Shift", "3) Shift"},
            },
            .correct = 0,
            .ok_reply = {"ISSO! Tab é o melhor amigo de quem usa terminal (e funciona no editor de código também!). Aperte ENTER para praticar ao vivo!",
                         "YES! Tab is every terminal user's best friend (and works inside the code editor too!). Press ENTER to practice live!"},
            .wrong_reply = {"Dica: fica acima do Caps Lock no teclado! É a tecla Tab — tente apertar 1.",
                            "Hint: it sits right above Caps Lock! It is the Tab key — try pressing 1."},
        },
        .launches_tour = true,
        .tour = TRACK_TERMINAL,
        .tour_cta = {"ENTER: Iniciar Tour Prático no Terminal (5 passos com R-07)",
                     "ENTER: Start Live Terminal Tour (5 steps with R-07)"},
    },
};

/* --- Module 3: RatVision, Stack & Memory Visualizer ----------------------------- */

static const GuideCard mod_vision_cards[] = {
    {
        .heading = {"1. RatVision no RatStudio: Enxergando Cada Passo (F7)",
                    "1. RatVision in RatStudio: Seeing Every Step (F7)"},
        .diagram = {
            "  [Código à esquerda]            [Painel F7 · Memória & Pilha à direita]\n"
            "   4 │ int soma = 0;             Passo 3 de 14  [===-------]\n"
            "  ▸5 │ soma = soma + 5;  <--     soma  0x1000 :  0 -> 5\n"
            "   6 │ printf(\"%d\", soma);       PgUp/PgDn: viaje no tempo da execução!",
            "  [Code on left]                 [F7 Panel · Stack & Memory on right]\n"
            "   4 │ int sum = 0;              Step 3 of 14   [===-------]\n"
            "  ▸5 │ sum = sum + 5;    <--     sum   0x1000 :  0 -> 5\n"
            "   6 │ printf(\"%d\", sum);        PgUp/PgDn: time-travel through execution!"},
        .body = {
            "Programar no escuro é difícil — por isso o RatOS tem visão de Raio-X! "
            "No RatStudio, rode com F5 e aperte F7: você vê a linha exata que está executando (▸) e pode avançar (PgDn / Alt+→) "
            "ou voltar no tempo (PgUp / Alt+←) para ver o instante exato em que um valor mudou!",
            "Coding in the dark is hard — that is why RatOS gives you X-Ray vision! "
            "In RatStudio, run with F5 and press F7: you see the exact active line (▸) and can step forward (PgDn / Alt+→) "
            "or rewind in time (PgUp / Alt+←) to watch the exact instant a value changed!"},
    },
    {
        .heading = {"2. Visualizador de Pilha (Stack Frames & Paradas)",
                    "2. Stack Visualizer (Call Frames & Breakpoints)"},
        .diagram = {
            "  PILHA DE CHAMADAS (Stack)         PONTOS DE PARADA\n"
            "  ┌─ mdc(4, 0)   [ativa agora!] ┐   Ctrl+B  marca/desmarca linha (●)\n"
            "  │  mdc(8, 4)   [esperando]    │   Ctrl+J  salta p/ próxima parada!\n"
            "  │  mdc(12, 8)  [esperando]    │   Shift+Ctrl+J  volta à anterior\n"
            "  └─ main()      [base]         ┘",
            "  CALL STACK (Frames)               BREAKPOINTS\n"
            "  ┌─ gcd(4, 0)   [active now!]  ┐   Ctrl+B  toggle line breakpoint (●)\n"
            "  │  gcd(8, 4)   [waiting]      │   Ctrl+J  jump to next breakpoint!\n"
            "  │  gcd(12, 8)  [waiting]      │   Shift+Ctrl+J  jump to previous\n"
            "  └─ main()      [base]         ┘"},
        .body = {
            "Sempre que uma função chama outra (ou chama a si mesma na recursão!), o computador empilha um novo quadro na PILHA (Stack). "
            "Quando ela dá return, o quadro sai do topo! No painel F7 você vê a pilha crescendo e encolhendo ao vivo, "
            "e com Ctrl+B + Ctrl+J você pula direto para a linha suspeita sem passar por 100 voltas de laço!",
            "Whenever a function calls another (or itself in recursion!), the computer pushes a fresh frame onto the STACK. "
            "When it returns, that frame pops off the top! In F7 you watch the stack grow and unwind live, "
            "and with Ctrl+B + Ctrl+J you jump straight to a suspect line without stepping through 100 loop turns!"},
    },
    {
        .heading = {"3. Mapa Completo: Pilha, Globais, Heap e Textos",
                    "3. Full Memory Map: Stack, Globals, Heap & Text"},
        .has_whiteboard = true, .whiteboard = DIAG_MEMORY_MAP,
        .body = {
            "Ponteiros deixam de ser mistério quando você ENXERGA os endereços! Aperte Espaço/Tab para ver a função "
            "alocar no Heap (0x8000), sair da Pilha (0x1000) e o bloco continuar vivo até o free(p)!",
            "Pointers stop being mysterious the moment you SEE the addresses! Press Space/Tab to watch a function "
            "allocate on the Heap (0x8000), pop from the Stack (0x1000), and keep the block alive until free(p)!"},
    },
    {
        .heading = {"4. RatVision na Arena (V, F3 RatMonitor, H) + Tour!",
                    "4. Arena RatVision (V, F3 RatMonitor, H) + Tour!"},
        .diagram = {
            "  V (em F1)   Alterna RatVision (o que seus ratos realmente enxergam!)\n"
            "  F3          RatMonitor: variáveis vivas, pilha, passos/turno e recusas\n"
            "  H           Replay: volta qualquer turno para caçar o erro do bot!",
            "  V (in F1)   Toggles RatVision (what your rats actually perceive!)\n"
            "  F3          RatMonitor: live variables, stack, steps/turn & refusals\n"
            "  H           Replay: rewind any turn to catch your bot's mistake!"},
        .body = {
            "Na Arena, aperte V para enxergar com os olhos da sua colônia (RatVision / névoa de guerra), "
            "F3 para abrir o RatMonitor (calor de passos da RatVM + memória do rato selecionado) e H para voltar turnos! "
            "Responda rapidinho e aperte ENTER para testar F5 -> F7 -> PgDn -> Ctrl+B ao vivo!",
            "In the Arena, press V to see through your colony's eyes (RatVision / fog of war), "
            "F3 to open RatMonitor (RatVM step heat + selected rat's memory) and H to rewind turns! "
            "Answer quickly and press ENTER to try F5 -> F7 -> PgDn -> Ctrl+B live!"},
        .quiz = {
            .has_quiz = true,
            .question = {"No RatStudio, qual combinação abre a Pilha/Memória e avança 1 passo?",
                         "In RatStudio, which keys open Stack/Memory and step forward 1 step?"},
            .choices = {
                {"1) F7 e depois PgDn", "1) F7 then PgDn"},
                {"2) Esc e depois F11", "2) Esc then F11"},
                {"3) Alt+N e Alt+P",    "3) Alt+N and Alt+P"},
            },
            .correct = 0,
            .ok_reply = {"EXATO! F7 liga a visão de Pilha & Memória e PgDn/PgUp viajam passo a passo (Ctrl+B marca paradas!). Aperte ENTER para o tour ao vivo!",
                         "EXACT! F7 opens Stack & Memory vision and PgDn/PgUp travel step by step (Ctrl+B sets breakpoints!). Press ENTER for the live tour!"},
            .wrong_reply = {"Quase! F7 abre o visualizador de Pilha & Memória à direita, e PgDn avança um passo de cada vez. Tente apertar 1!",
                            "Close! F7 opens the Stack & Memory visualizer on the right, and PgDn steps forward one step at a time. Try pressing 1!"},
        },
        .launches_tour = true,
        .tour = TRACK_VISION,
        .tour_cta = {"ENTER: Iniciar Tour de RatVision, Pilha & Memória (5 passos ao vivo)",
                     "ENTER: Start Live RatVision, Stack & Memory Tour (5 steps)"},
    },
};

/* --- Module 5: Honest RatVM vs Real C & Engineering Trade-offs ------------------ */

static const GuideCard mod_honesty_cards[] = {
    {
        .heading = {"1. Jogo Limpo: A RatVM NÃO é um Compilador C 1:1",
                    "1. Honest Talk: RatVM Is NOT a 1:1 Native C Compiler"},
        .has_whiteboard = true, .whiteboard = DIAG_RATVM_VS_GCC,
        .body = {
            "A RatVM é um interpretador didático de um subconjunto de C17, feito para segurança e visualização (F7). "
            "Ela barra acessos fora do vetor na hora, fixa tamanhos de tipos e não tem goto nem chamadas ao SO — mas "
            "todo raciocínio de tipos, ponteiros, heap e algoritmos que você domina aqui funciona direto no GCC/Clang!",
            "RatVM is a teaching interpreter for a C17 subset built for safety and live inspection (F7). "
            "It catches out-of-bounds bugs immediately, fixes type widths and omits goto/OS syscalls — yet every skill "
            "with types, pointers, heap and algorithms you build here transfers straight to real GCC/Clang!"},
    },
    {
        .heading = {"2. Inúmeras Maneiras de Jogar & Trade-offs Reais",
                    "2. Countless Ways to Play & Real Trade-offs"},
        .has_whiteboard = true, .whiteboard = DIAG_TRADEOFFS,
        .body = {
            "No RatOS nunca existe um único gabarito secreto! Você pode resolver com laço ou recursão, vetor fixo ou "
            "malloc/calloc, bot guloso barato ou BFS completo, vitória por Força, Economia, Saber ou Monumento. "
            "Cada escolha tem trade-offs de clareza, passos da VM e memória — experimentar faz parte da arte!",
            "In RatOS there is never a single secret answer key! Solve with loops or recursion, fixed arrays or "
            "malloc/calloc, cheap greedy bots or full BFS, winning by Force, Economy, Knowledge or Monument. "
            "Every choice trades off clarity, VM steps and memory — experimenting is the heart of engineering!"},
    },
    {
        .heading = {"3. Do Vetor ao Algoritmo: Veja a BFS em Ação!",
                    "3. From Arrays to Algorithms: Watch BFS in Action!"},
        .has_whiteboard = true, .whiteboard = DIAG_BFS,
        .body = {
            "Com vetores ('soma_v'), matrizes ('grade'), grade dinâmica ('mapa_din') e fila ('fila'), você chega "
            "pronto à missão 'labirinto' e à Arena 'busca' para implementar BFS sem mistério! Teste o conceito:",
            "With arrays ('soma_v'), matrices ('grade'), dynamic grids ('mapa_din') and queues ('fila'), you arrive "
            "ready for mission 'labirinto' and Arena 'busca' to build BFS smoothly! Quick concept check:"},
        .quiz = {
            .has_quiz = true,
            .question = {"Qual trade-off descreve melhor usar BFS completa vs passo guloso na Arena?",
                         "Which trade-off best describes full BFS vs a simple greedy step in the Arena?"},
            .choices = {
                {"1) BFS gasta mais passos/RAM, mas acha rotas ótimas em labirintos",
                 "1) BFS uses more steps/RAM, yet finds optimal detours around walls"},
                {"2) BFS não usa memória nenhuma",
                 "2) BFS uses zero memory at all"},
                {"3) Só existe um único bot válido na Arena",
                 "3) Only one single bot strategy is allowed in the Arena"},
            },
            .correct = 0,
            .ok_reply = {"ISSO! Em campo aberto o guloso economiza passos (e age antes!); com paredes, a BFS compensa o custo achando o atalho real!",
                         "EXACT! On open ground greedy saves steps (and acts earlier!); around walls, BFS earns its cost by finding the true shortest path!"},
            .wrong_reply = {"Pense nos trade-offs: BFS usa fila + matriz de visitados (mais passos/RAM), em troca de contornar paredes com caminho mínimo (opção 1)!",
                            "Think in trade-offs: BFS uses a queue + visited grid (more steps/RAM) in exchange for optimal wall detours (option 1)!"},
        },
    },
};

/* --- Module 6: Classic RatStudio + First Rat Tour ------------------------------- */

static const GuideCard mod_classic_cards[] = {
    {
        .heading = {"Tour Clássico: RatStudio + Primeiro Rato (5 min)",
                    "Classic Tour: RatStudio + First Rat (5 min)"},
        .diagram = {
            "  [1. RatStudio]       --> [2. Memória F7]     --> [3. 1º Rato na Arena]\n"
            "  consertar missao1.c      ver caixinhas vivas     guiar r1 com move(EAST)",
            "  [1. RatStudio]       --> [2. Memory F7]      --> [3. 1st Rat in Arena]\n"
            "  fix missao1.c            watch live boxes        guide r1 with move(EAST)"},
        .body = {
            "Este é o tour guiado clássico de 13 passos com R-07! Você vai rodar código errado de propósito, "
            "corrigir sua primeira missão em C, abrir a visão de memória, usar o autocomplete e pilotar seu primeiro rato na Arena.\n"
            "É um sandbox seguro: nada do tour altera seu save atual.",
            "This is the classic 13-step guided tour with R-07! You will run broken code on purpose, "
            "fix your first C mission, inspect live memory, try autocomplete and drive your first rat in the Arena.\n"
            "It is a safe sandbox: nothing in the tour changes your active save."},
        .launches_tour = true,
        .tour = TRACK_CLASSIC,
        .tour_cta = {"ENTER: Iniciar Tour Clássico (13 passos com R-07)",
                     "ENTER: Start Classic Tour (13 steps with R-07)"},
    },
};

/* --- Module 3: Arena & Complete Training Playbook ------------------------------- */

static const GuideCard mod_arena_cards[] = {
    {
        .heading = {"1. Como a Arena Funciona (Os 4 Painéis F1–F4)",
                    "1. How the Arena Works (The 4 Panels F1-F4)"},
        .diagram = {
            "  [F1 Operações]   o mapa vivo, placar, velocidade (+/-), ensaio (E)\n"
            "  [F2 Código]      seu bot.c — roda 1 vez por turno p/ CADA rato!\n"
            "  [F3 Diagnóstico] raio-X: por que o rato agiu ou foi recusado!\n"
            "  [F4 API]         dicionário pesquisável de todos os comandos",
            "  [F1 Operations]  live map, score, speed (+/-), rehearsal (E)\n"
            "  [F2 Code]        your bot.c — runs once per turn for EACH rat!\n"
            "  [F3 Diagnostics] X-ray: why a rat acted or got refused!\n"
            "  [F4 API]         searchable dictionary of every command"},
        .body = {
            "Regra de ouro da Arena: cada rato faz UMA ação por turno (andar, coletar, entregar, atacar ou construir). "
            "Se o código pedir duas ações no mesmo turno, a segunda é ignorada — e o F3 avisa exatamente qual linha foi!",
            "Golden rule of the Arena: each rat performs ONE action per turn (move, gather, drop, attack or build). "
            "If your code asks for two actions in one turn, the second is ignored — and F3 tells you the exact line!"},
    },
    {
        .heading = {"2. Como Treinar na Arena (O Ciclo do Campeão)",
                    "2. How to Train in the Arena (Champion's Loop)"},
        .diagram = {
            "  1) P  -> Seletor de Prática (escolha qualquer treino, livre do Estúdio!)\n"
            "  2) E  -> Ensaio: pilote com as setas e VEJA o código C sendo escrito!\n"
            "  3) F2 -> Escreva a ideia em bot.c e aperte F7 (1 turno por vez!)\n"
            "  4) F3 -> Rato travou? Veja 'recusado' e 'desperdício' no Diagnóstico!\n"
            "  5) Shift+R -> Repita com seu código novo e compare antes vs depois!",
            "  1) P  -> Practice Picker (pick any drill, independent of RatStudio!)\n"
            "  2) E  -> Rehearsal: drive with arrows and WATCH C code appear live!\n"
            "  3) F2 -> Write the idea in bot.c and press F7 (1 turn at a time!)\n"
            "  4) F3 -> Rat stuck? Check 'refused' and 'waste' in Diagnostics!\n"
            "  5) Shift+R -> Retry with your new code and compare before vs after!"},
        .body = {
            "Não tente escrever um bot gigante de primeira! Comece pequeno: 1) coletar queijo e voltar ao ninho; "
            "2) desviar de parede; 3) recrutar um segundo rato; 4) defender o ninho. "
            "Cada melhoria pequena já dá uma sensação incrível vendo a colônia ganhar vida!",
            "Never try to write a giant bot on day one! Start tiny: 1) gather cheese and bring it home; "
            "2) walk around walls; 3) recruit a second rat; 4) defend the nest. "
            "Every small upgrade feels amazing as you watch your colony come alive!"},
    },
    {
        .heading = {"3. Preparando-se para Batalhas Reais (B, Liga e Bancada)",
                    "3. Training for Real Battles (B, League & Benchmark)"},
        .diagram = {
            "  B        -> Abre Batalha Livre (escolha Rival, Mapa e Semente)\n"
            "  M / +/-  -> Modo Manual, Semi (para em eventos) ou Auto + Turbo\n"
            "  H        -> Replay: volte turnos para ver onde perdeu ou brilhou\n"
            "  Liga/V   -> No setup de batalha: teste seu bot contra vários rivais!",
            "  B        -> Opens Free Battle (choose Rival, Map and Seed)\n"
            "  M / +/-  -> Manual, Semi (stops on events) or Auto + Turbo\n"
            "  H        -> Replay: rewind turns to see where you won or slipped\n"
            "  League/V -> In battle setup: test your bot against multiple rivals!"},
        .body = {
            "Dica de ouro para evoluir rápido: enfrente um rival calmo primeiro (como Vigia ou Formiga) mantendo a MESMA semente de mapa. "
            "Mude uma coisa no bot.c, rode de novo e olhe o comparativo 'esta vs anterior' em F3 — você vê na hora se o bot ficou mais forte!",
            "Golden tip to improve fast: spar against a gentle rival first (like Watcher or Ant) while keeping the SAME map seed. "
            "Change one thing in bot.c, run again and check 'this vs previous' in F3 — you immediately see if your bot got stronger!"},
    },
    {
        .heading = {"4. Mini-Desafio + Tour Prático na Arena Livre!",
                    "4. Mini-Challenge + Live Free Arena Tour!"},
        .diagram = {
            "  Seu rato tentou andar na parede e parou. Onde você descobre o porquê?",
            "  Your rat tried to walk into a wall and stopped. Where do you check why?"},
        .body = {
            "Responda e depois aperte ENTER para abrir a Arena Livre com o R-07 guiando você por P, E, F2, F3 e F4 ao vivo!",
            "Answer and then press ENTER to open the Free Arena with R-07 walking you through P, E, F2, F3 and F4 live!"},
        .quiz = {
            .has_quiz = true,
            .question = {"Qual painel da Arena mostra ações recusadas e passo a passo?",
                         "Which Arena panel shows refused actions and turn step-by-step?"},
            .choices = {
                {"1) F1 Operações",   "1) F1 Operations"},
                {"2) F3 Diagnóstico", "2) F3 Diagnostics"},
                {"3) F11 Tela cheia", "3) F11 Fullscreen"},
            },
            .correct = 1,
            .ok_reply = {"Na mosca! F3 (Diagnóstico) é o raio-X do seu bot. Aperte ENTER para treinar na Arena ao vivo!",
                         "Spot on! F3 (Diagnostics) is your bot's X-ray. Press ENTER to train in the Arena live!"},
            .wrong_reply = {"Quase! F1 mostra o mapa, mas quem dá o raio-X das recusas e passos é F3 (Diagnóstico). Tente apertar 2!",
                            "Close! F1 shows the map, while F3 (Diagnostics) gives the X-ray of refusals and steps. Try pressing 2!"},
        },
        .launches_tour = true,
        .tour = TRACK_ARENA,
        .tour_cta = {"ENTER: Iniciar Tour Prático na Arena Livre (6 passos com R-07)",
                     "ENTER: Start Live Free Arena Tour (6 steps with R-07)"},
    },
};

/* --- Module 4: Story Mode Tutorial ---------------------------------------------- */

static const GuideCard mod_story_cards[] = {
    {
        .heading = {"1. Crônicas do Setor 7: Do Zero até BFS Completa!",
                    "1. Sector 7 Chronicles: From Zero to Full BFS!"},
        .diagram = {
            "  ATO 1 · Sobrevivência (Cap 1–3)  move, gather, drop, attack, recruit\n"
            "  ATO 2 · Navegação     (Cap 4–6)  paredes -> BFS COMPLETA -> fazendas\n"
            "  ATO 3 · Domínio       (Cap 7–10) torres, esquadrões, clima, ORÁCULO",
            "  ACT 1 · Survival      (Ch 1-3)   move, gather, drop, attack, recruit\n"
            "  ACT 2 · Navigation    (Ch 4-6)   walls -> FULL BFS -> farms & depots\n"
            "  ACT 3 · Mastery       (Ch 7-10)  towers, squads, storms, THE ORACLE"},
        .body = {
            "O Modo História é uma campanha linear de 10 capítulos com personagens (R-07, Keith, Corvo e Oráculo). "
            "Ele foi feito para você aprender programação de batalha aos poucos: cada capítulo introduz 1 ou 2 comandos novos "
            "sobre o que você já dominou no anterior!",
            "Story Mode is a linear 10-chapter campaign with characters (R-07, Keith, Crow and Oracle). "
            "It is designed so you learn battle programming step by step: each chapter introduces 1 or 2 new commands "
            "building directly on what you mastered before!"},
    },
    {
        .heading = {"2. Como Vencer (e o Segredo da BFS no Capítulo 5!)",
                    "2. How to Beat Chapters (and the BFS Secret in Ch. 5!)"},
        .diagram = {
            "  BFS = ondas na água saindo do seu rato:\n"
            "    fila qx[], qy[]  -> guarda casas a visitar por distância (1, 2, 3...)\n"
            "    matriz vis[y][x] -> evita passar duas vezes no mesmo lugar\n"
            "    1ª vez que achar o queijo = caminho MAIS CURTO garantido!",
            "  BFS = ripples in water spreading from your rat:\n"
            "    queue qx[], qy[] -> stores tiles to visit by distance (1, 2, 3...)\n"
            "    grid vis[y][x]   -> avoids visiting the same tile twice\n"
            "    1st time you hit cheese = GUARANTEED shortest path!"},
        .body = {
            "Dentro de qualquer capítulo: aperte D para dicas progressivas (do empurrão leve até o esqueleto do código), "
            "F7 para testar 1 turno por vez e R para restaurar o código inicial sem medo. "
            "Se quiser testar um capítulo avançado antes da hora, aperte U no menu da História para liberar todos!",
            "Inside any chapter: press D for progressive hints (from gentle nudge to code outline), "
            "F7 to step 1 turn at a time and R to reset starter code safely. "
            "Want to peek at a later chapter early? Press U on the Story hub to unlock all chapters!"},
    },
    {
        .heading = {"3. Pronto para Liderar o Setor 7?",
                    "3. Ready to Lead Sector 7?"},
        .diagram = {
            "  Dica: tudo que você inventar na História funciona na Arena Livre!\n"
            "  Sua BFS do Cap. 5 vira o motor de navegação do seu bot campeão!",
            "  Tip: everything you build in Story Mode works in Free Arena!\n"
            "  Your Ch. 5 BFS becomes the navigation engine of your champion bot!"},
        .body = {
            "Aperte ENTER para abrir o Modo História agora mesmo com o R-07 apresentando o painel dos 10 capítulos!",
            "Press ENTER to open Story Mode right now with R-07 guiding you through the 10-chapter hub!"},
        .launches_tour = true,
        .tour = TRACK_STORY,
        .tour_cta = {"ENTER: Abrir Modo História com Guia do R-07 (3 passos)",
                     "ENTER: Open Story Mode with R-07 Guide (3 steps)"},
    },
};

/* --- Module 5: Golden Tips, Laptop Keys & RAT-FM -------------------------------- */

static const GuideCard mod_tips_cards[] = {
    {
        .heading = {"1. Atalhos de Ouro & Teclado de Notebook",
                    "1. Golden Shortcuts & Laptop Keyboards"},
        .diagram = {
            "  F9 ou Ctrl+9   Manual completo com busca em qualquer tela\n"
            "  Ctrl+1 .. 9    Mesmo que F1 .. F9 (ótimo para notebooks!)\n"
            "  Ctrl+Enter     Mesmo que F5 (rodar / compilar)\n"
            "  F10 ou Ctrl+0  Modo Foco (tela cheia para código ou mapa)\n"
            "  Ctrl+Z / Ctrl+R  Desfaz tudo / restaura código inicial",
            "  F9 or Ctrl+9   Full searchable Handbook from any screen\n"
            "  Ctrl+1 .. 9    Same as F1 .. F9 (great for laptops!)\n"
            "  Ctrl+Enter     Same as F5 (run / compile)\n"
            "  F10 or Ctrl+0  Focus mode (full screen for code or map)\n"
            "  Ctrl+Z / Ctrl+R  Undo everything / restore starter code"},
        .body = {
            "O jogo salva sozinho o tempo todo — ao rodar, ao trocar de tela e ao sair. "
            "Em Opções você pode ativar alto contraste, reduzir animações, ajustar o CRT e até mostrar '^5' no lugar de 'F5'!",
            "The game autosaves constantly — when you run, switch screens and quit. "
            "In Settings you can toggle high contrast, reduce motion, tune the CRT and even show '^5' instead of 'F5'!"},
    },
    {
        .heading = {"2. Programando na Madrugada com a RAT-FM",
                    "2. Late-Night Coding with RAT-FM"},
        .diagram = {
            "  Alt+N / Alt+P  Próxima / faixa anterior da rádio RAT-FM\n"
            "  Alt+M          Alterna: Adaptativo · Foco · Ambiente · Jungle\n"
            "  radio          No terminal: mostra faixa atual e fase musical",
            "  Alt+N / Alt+P  Next / previous track on RAT-FM radio\n"
            "  Alt+M          Cycles: Adaptive · Focus · Ambient · Jungle\n"
            "  radio          In terminal: shows current track & musical phase"},
        .body = {
            "Travou em um problema difícil? Mude a rádio para o modo Foco ou Ambiente (Alt+M), explique seu código em voz alta "
            "para o R-07 e tome um copo d'água. Metade dos bugs se resolve quando você respira fundo!",
            "Stuck on a tricky puzzle? Switch the radio to Focus or Ambient mode (Alt+M), explain your code out loud "
            "to R-07 and grab a glass of water. Half of all bugs solve themselves when you take a breath!"},
    },
};

static const GuideModule modules[GUIDE_MODULES] = {
    [GUIDE_MOD_PROGRAMMING] = {
        .id = "programacao",
        .title = {"O que é Programar? (Do Zero!)", "What is Programming? (From Zero!)"},
        .subtitle = {"Linguagem, programas e execução", "Language, programs & execution"},
        .summary = {
            "Nunca programou? Comece aqui! Em 5 cartões visuais (com mini-desafio!), R-07 explica o que é uma linguagem "
            "de programação, o que é um programa, como a CPU e a memória executam seu código e como se divertir aprendendo.",
            "Never coded before? Start here! In 5 visual cards (with a mini-challenge!), R-07 explains what a programming "
            "language is, what a program is, how CPU and memory run your code and how to have fun learning."},
        .cards = mod_programming_cards,
        .card_count = (int)(sizeof mod_programming_cards / sizeof mod_programming_cards[0]),
    },
    [GUIDE_MOD_EDITOR] = {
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
    },
    [GUIDE_MOD_MEMORY] = {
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
    },
    [GUIDE_MOD_RATOS_TERM] = {
        .id = "ratos-terminal",
        .title = {"Como Usar o RatOS & Terminal", "Using RatOS & the Terminal"},
        .subtitle = {"Mapa do sistema + Tour Prático", "System map + Live Tour"},
        .summary = {
            "Entenda os 4 espaços do RatOS (Terminal, RatStudio, Modo História e Arena Livre), descubra os superpoderes "
            "do terminal (Tab, histórico, ls) e faça um tour prático de 5 passos no terminal real!",
            "Understand RatOS's 4 spaces (Terminal, RatStudio, Story Mode and Free Arena), discover terminal superpowers "
            "(Tab, history, ls) and run a 5-step hands-on tour in the real terminal!"},
        .cards = mod_ratos_cards,
        .card_count = (int)(sizeof mod_ratos_cards / sizeof mod_ratos_cards[0]),
    },
    [GUIDE_MOD_VISION] = {
        .id = "ratvision-pilha",
        .title = {"RatVision, Pilha e Memória (F7)", "RatVision, Stack & Memory (F7)"},
        .subtitle = {"Pilha, mapa de memória + Tour", "Call stack, memory map + Tour"},
        .summary = {
            "Domine o Raio-X do RatOS! Aprenda a ler o Visualizador de Pilha (stack frames), variáveis passo a passo "
            "(PgDn/PgUp), pontos de parada (Ctrl+B), mapa Pilha/Heap animado e o RatVision da Arena (V, F3 e H)!",
            "Master RatOS X-Ray vision! Learn to read the Stack Visualizer (call frames), step through variables "
            "(PgDn/PgUp), set breakpoints (Ctrl+B), animated Stack/Heap map and Arena RatVision (V, F3 & H)!"},
        .cards = mod_vision_cards,
        .card_count = (int)(sizeof mod_vision_cards / sizeof mod_vision_cards[0]),
    },
    [GUIDE_MOD_HONESTY] = {
        .id = "ratvm-tradeoffs",
        .title = {"RatVM vs C Real & Trade-offs", "RatVM vs Real C & Trade-offs"},
        .subtitle = {"Honestidade técnica + BFS + estilos", "Technical honesty + BFS + styles"},
        .summary = {
            "Jogo limpo sobre o que a RatVM é (e não é!) em relação ao GCC/Clang, por que existem inúmeras formas "
            "válidas de resolver cada desafio com trade-offs reais de passos/RAM/clareza, e a lousa animada da BFS!",
            "Honest breakdown of what RatVM is (and isn't!) versus native GCC/Clang, why countless valid solutions "
            "exist with real steps/RAM/clarity trade-offs, plus the animated BFS wavefront whiteboard!"},
        .cards = mod_honesty_cards,
        .card_count = (int)(sizeof mod_honesty_cards / sizeof mod_honesty_cards[0]),
    },
    [GUIDE_MOD_CLASSIC] = {
        .id = "tour-classico",
        .title = {"Tour Clássico: RatStudio + 1º Rato", "Classic Tour: RatStudio + 1st Rat"},
        .subtitle = {"13 passos ao vivo com R-07", "13 live steps with R-07"},
        .summary = {
            "O tour completo de 5 minutos: conserte sua primeira missão em C, veja a memória viva em F7, teste o "
            "autocomplete do editor e pilote o R-07 na Arena pela primeira vez!",
            "The full 5-minute hands-on tour: fix your first C mission, watch live memory in F7, try editor "
            "autocomplete and drive R-07 in the Arena for the first time!"},
        .cards = mod_classic_cards,
        .card_count = (int)(sizeof mod_classic_cards / sizeof mod_classic_cards[0]),
    },
    [GUIDE_MOD_ARENA] = {
        .id = "arena-treino",
        .title = {"Arena & Guia de Como Treinar", "Arena & Training Playbook"},
        .subtitle = {"P, E, F2-F4, Batalhas + Tour", "P, E, F2-F4, Battles + Tour"},
        .summary = {
            "Aprenda a treinar seus bots de forma independente na Arena Livre: Seletor P, Ensaio manual (E), "
            "Diagnóstico (F3), Batalhas Livre (B), Replay (H), Liga e Bancada — mais um tour prático ao vivo!",
            "Learn how to train bots independently in the Free Arena: Practice Picker (P), manual Rehearsal (E), "
            "Diagnostics (F3), Free Battles (B), Replay (H), League & Benchmark — plus a live hands-on tour!"},
        .cards = mod_arena_cards,
        .card_count = (int)(sizeof mod_arena_cards / sizeof mod_arena_cards[0]),
    },
    [GUIDE_MOD_STORY] = {
        .id = "modo-historia",
        .title = {"Tutorial do Modo História", "Story Mode Tutorial"},
        .subtitle = {"10 capítulos: do básico até BFS", "10 chapters: basics to BFS"},
        .summary = {
            "Conheça as Crônicas do Setor 7: 3 Atos e 10 capítulos que evoluem dos comandos básicos até Busca em "
            "Largura (BFS) completa e guerra de colônias — com tour prático no hub da História!",
            "Explore Sector 7 Chronicles: 3 Acts and 10 chapters progressing from basic commands up to full "
            "Breadth-First Search (BFS) and colony warfare — with a live tour of the Story hub!"},
        .cards = mod_story_cards,
        .card_count = (int)(sizeof mod_story_cards / sizeof mod_story_cards[0]),
    },
    [GUIDE_MOD_TIPS] = {
        .id = "dicas-atalhos",
        .title = {"Dicas de Ouro, Teclas & RAT-FM", "Golden Tips, Keys & RAT-FM"},
        .subtitle = {"Notebook, foco, rádio e calma", "Laptop keys, focus & radio"},
        .summary = {
            "Atalhos para notebooks (Ctrl+1..9), modo Foco (F10), Manual (F9) e como controlar a rádio RAT-FM "
            "(Alt+N, Alt+M) para longas sessões de código sem estresse.",
            "Laptop shortcuts (Ctrl+1..9), Focus mode (F10), Handbook (F9) and how to steer RAT-FM radio "
            "(Alt+N, Alt+M) for long, relaxed coding sessions."},
        .cards = mod_tips_cards,
        .card_count = (int)(sizeof mod_tips_cards / sizeof mod_tips_cards[0]),
    },
};

int guide_module_count(void)
{
    return GUIDE_MODULES;
}

const GuideModule *guide_module(int index)
{
    if (index < 0 || index >= GUIDE_MODULES) {
        return NULL;
    }
    return &modules[index];
}

/* --- Familiarity Check-in ------------------------------------------------------- */

static const char *const checkin_questions[GUIDE_CHECKIN_QUESTIONS][LANG_COUNT] = {
    {"Passo 1/3 — Qual a sua familiaridade com TERMINAL (a tela preta de comandos)?",
     "Step 1/3 — How familiar are you with a TERMINAL (command-line screen)?"},
    {"Passo 2/3 — Qual a sua familiaridade com EDITORES DE TEXTO / CÓDIGO?",
     "Step 2/3 — How familiar are you with TEXT / CODE EDITORS?"},
    {"Passo 3/3 — Qual a sua familiaridade com LINGUAGENS DE PROGRAMAÇÃO?",
     "Step 3/3 — How familiar are you with PROGRAMMING LANGUAGES?"},
};

static const char *const checkin_choices[GUIDE_CHECKIN_QUESTIONS][3][LANG_COUNT] = {
    {
        {"Nunca usei terminal  (\"Cadê os botões?!\")",
         "Never used a terminal  (\"Where are the buttons?!\")"},
        {"Sei o básico  (já usei cd, ls ou comandos simples)",
         "Know the basics  (used cd, ls or simple commands)"},
        {"Uso no dia a dia  (me sinto em casa no terminal)",
         "Use it daily  (right at home in the terminal)"},
    },
    {
        {"Nunca usei editor de código  (o cursor piscando ainda intimida!)",
         "Never used a code editor  (the blinking cursor still intimidates!)"},
        {"Sei o básico  (digito e apago, mas atalhos ainda confundem)",
         "Know the basics  (I type & erase, though shortcuts still confuse)"},
        {"Me sinto em casa  (seleção, Ctrl+Z, Tab e atalhos no automático)",
         "Right at home  (selection, Ctrl+Z, Tab and shortcuts on autopilot)"},
    },
    {
        {"Nunca programei  (quero descobrir o que é código e como funciona!)",
         "Never programmed  (want to discover what code is and how it runs!)"},
        {"Já programei um pouco  (lógica básica ou outra linguagem)",
         "Coded a little  (basic logic or another language)"},
        {"Já programo bem  (conheço C ou quero ir direto aos desafios)",
         "Experienced coder  (know C or want to jump into challenges)"},
    },
};

static const char *const level_short[GUIDE_CHECKIN_QUESTIONS][3][LANG_COUNT] = {
    {
        {"Novo", "New"},
        {"Básico", "Basic"},
        {"Veterano", "Pro"},
    },
    {
        {"Novo", "New"},
        {"Básico", "Basic"},
        {"Ágil", "Pro"},
    },
    {
        {"Zero", "Zero"},
        {"Básico", "Basic"},
        {"Experiente", "Pro"},
    },
};

const char *guide_checkin_question(int q, Lang lang)
{
    if (q < 0 || q >= GUIDE_CHECKIN_QUESTIONS) return "";
    return checkin_questions[q][lang];
}

const char *guide_checkin_choice(int q, int level, Lang lang)
{
    if (q < 0 || q >= GUIDE_CHECKIN_QUESTIONS || level < 0 || level > 2) return "";
    return checkin_choices[q][level][lang];
}

const char *guide_level_short(int q, int level, Lang lang)
{
    if (q < 0 || q >= GUIDE_CHECKIN_QUESTIONS || level < 0 || level > 2) return "";
    return level_short[q][level][lang];
}

GuideRecommendation guide_recommend(int term_level, int editor_level, int code_level)
{
    if (term_level < 0) term_level = 0;
    if (term_level > 2) term_level = 2;
    if (editor_level < 0) editor_level = 0;
    if (editor_level > 2) editor_level = 2;
    if (code_level < 0) code_level = 0;
    if (code_level > 2) code_level = 2;

    GuideRecommendation r = {0};

    if (code_level == 0) {
        r.start_module = GUIDE_MOD_PROGRAMMING;
        r.suggested_level = LEVEL_BEGINNER;
        r.recommended = (1u << GUIDE_MOD_PROGRAMMING) | (1u << GUIDE_MOD_MEMORY) |
                        (1u << GUIDE_MOD_VISION) | (1u << GUIDE_MOD_CLASSIC) | (1u << GUIDE_MOD_STORY);
        if (editor_level < 2) {
            r.recommended |= (1u << GUIDE_MOD_EDITOR);
        }
        if (term_level < 2) {
            r.recommended |= (1u << GUIDE_MOD_RATOS_TERM);
        }
        r.badge[LANG_PT] = "Explorador Iniciante";
        r.badge[LANG_EN] = "First-Time Explorer";
        if (editor_level == 0) {
            r.welcome[LANG_PT] =
                "Squeak! Bem-vindo! Preparei uma trilha leve e sem intimidação: comece por 'O que é Programar?', "
                "brinque no Sandbox de 'O Editor de Texto é Seu Amigo' (errar e usar Ctrl+Z é de graça!) e veja a Pilha em F7!";
            r.welcome[LANG_EN] =
                "Squeak! Welcome! I built a gentle, intimidation-free path: start with 'What is Programming?', "
                "play in 'The Text Editor Is Your Friend' Sandbox (mistakes & Ctrl+Z are free!) and explore F7 Stack view!";
        } else if (term_level == 0) {
            r.welcome[LANG_PT] =
                "Squeak! Bem-vindo ao mundo da programação! Comece por 'O que é Programar?', "
                "depois 'RatOS & Terminal', 'RatVision & Pilha' e o Tour Clássico. Sem pressa e sem medo de errar!";
            r.welcome[LANG_EN] =
                "Squeak! Welcome to programming! Start with 'What is Programming?', then 'RatOS & Terminal', "
                "'RatVision & Stack' and the Classic Tour. Zero rush and zero fear of mistakes!";
        } else {
            r.welcome[LANG_PT] =
                "Você já conhece terminal e editor — ótimo começo! Recomendo abrir 'O que é Programar?' (5 cartões rápidos), "
                "'RatVision, Pilha e Memória' e depois se divertir no Modo História desde o Capítulo 1!";
            r.welcome[LANG_EN] =
                "You already know terminal and editor — great head start! Open 'What is Programming?' (5 quick cards), "
                "'RatVision, Stack & Memory' and then jump into Story Mode from Chapter 1!";
        }
        return r;
    }

    if (code_level == 1) {
        r.suggested_level = LEVEL_INTERMEDIATE;
        r.recommended = (1u << GUIDE_MOD_MEMORY) | (1u << GUIDE_MOD_VISION) | (1u << GUIDE_MOD_HONESTY) |
                        (1u << GUIDE_MOD_ARENA) | (1u << GUIDE_MOD_STORY);
        if (editor_level == 0) {
            r.start_module = GUIDE_MOD_EDITOR;
            r.recommended |= (1u << GUIDE_MOD_EDITOR);
            if (term_level == 0) r.recommended |= (1u << GUIDE_MOD_RATOS_TERM);
            r.badge[LANG_PT] = "Aprendiz em Evolução";
            r.badge[LANG_EN] = "Rising Coder";
            r.welcome[LANG_PT] =
                "Você já tem noção de código! Vale 2 minutos no Sandbox de 'O Editor é Seu Amigo' para ficar à vontade "
                "com Ctrl+Z, Tab e F5 — depois explore RatVision (F7) e o Modo História (até BFS)!";
            r.welcome[LANG_EN] =
                "You already know some coding! Spend 2 minutes in 'The Text Editor Is Your Friend' Sandbox to get comfy "
                "with Ctrl+Z, Tab and F5 — then explore RatVision (F7) and Story Mode (up to BFS)!";
        } else if (term_level == 0) {
            r.start_module = GUIDE_MOD_RATOS_TERM;
            r.recommended |= (1u << GUIDE_MOD_RATOS_TERM);
            r.badge[LANG_PT] = "Aprendiz em Evolução";
            r.badge[LANG_EN] = "Rising Coder";
            r.welcome[LANG_PT] =
                "Você já tem noção de código! Vale dar uma passada rápida em 'RatOS & Terminal' (1 minuto), "
                "depois explorar 'RatVision & Pilha', o Modo História (até BFS!) e o Guia de Treino da Arena.";
            r.welcome[LANG_EN] =
                "You already know some coding! Take a quick 1-minute look at 'RatOS & Terminal', "
                "then dive into 'RatVision & Stack', Story Mode (up to BFS!) and the Arena Training Playbook.";
        } else {
            r.start_module = GUIDE_MOD_STORY;
            r.badge[LANG_PT] = "Piloto de Bots";
            r.badge[LANG_EN] = "Bot Pilot";
            r.welcome[LANG_PT] =
                "Com base em código, editor e terminal, você vai voar aqui! Recomendo o Modo História "
                "(do básico até BFS completa), 'RatVision & Pilha (F7)' e o Guia de Como Treinar na Arena Livre!";
            r.welcome[LANG_EN] =
                "With code, editor and terminal basics, you will fly here! Check out Story Mode "
                "(basics to full BFS), 'RatVision & Stack (F7)' and the Free Arena Training Playbook!";
        }
        return r;
    }

    /* code_level == 2 */
    r.suggested_level = LEVEL_ADVANCED;
    r.recommended = (1u << GUIDE_MOD_HONESTY) | (1u << GUIDE_MOD_VISION) | (1u << GUIDE_MOD_ARENA) |
                    (1u << GUIDE_MOD_STORY) | (1u << GUIDE_MOD_TIPS);
    if (editor_level == 0) {
        r.start_module = GUIDE_MOD_EDITOR;
        r.recommended |= (1u << GUIDE_MOD_EDITOR);
        r.badge[LANG_PT] = "Veterano do Código";
        r.badge[LANG_EN] = "Code Veteran";
        r.welcome[LANG_PT] =
            "Já programa bem! Dê uma passagem rápida pelo Sandbox do Editor para pegar os atalhos do RatOS "
            "(Alt+Shift+F, Ctrl+/, F7 Pilha) e parta direto para a Arena, História e Catálogo!";
        r.welcome[LANG_EN] =
            "Experienced coder! Take a quick spin in the Editor Sandbox to learn RatOS shortcuts "
            "(Alt+Shift+F, Ctrl+/, F7 Stack) and jump straight into Arena, Story and Catalog!";
    } else if (term_level == 0) {
        r.start_module = GUIDE_MOD_RATOS_TERM;
        r.recommended |= (1u << GUIDE_MOD_RATOS_TERM);
        r.badge[LANG_PT] = "Veterano do Código";
        r.badge[LANG_EN] = "Code Veteran";
        r.welcome[LANG_PT] =
            "Já programa bem! Dê uma olhada rápida nos comandos do RatOS ('RatOS & Terminal'), "
            "depois parta direto para RatVision/F3, Guia da Arena e Modo História (BFS + Oráculo)!";
        r.welcome[LANG_EN] =
            "Experienced coder! Take a quick peek at RatOS commands ('RatOS & Terminal'), "
            "then jump straight into RatVision/F3, the Arena Playbook and Story Mode (BFS + Oracle)!";
    } else {
        r.start_module = GUIDE_MOD_ARENA;
        r.badge[LANG_PT] = "Engenheiro do Setor 7";
        r.badge[LANG_EN] = "Sector 7 Engineer";
        r.welcome[LANG_PT] =
            "Casa sua! Vá direto ao Guia da Arena (ciclo P/E/F3/B + Liga e Bancada), 'RatVision & Pilha (F7)' e ao Modo História "
            "(10 capítulos até BFS completa). Dica: 'radio list' mostra todas as 10 faixas da RAT-FM!";
        r.welcome[LANG_EN] =
            "Make yourself at home! Jump straight into the Arena Playbook (P/E/F3/B + League & Benchmark), 'RatVision & Stack (F7)' "
            "and Story Mode (10 chapters to full BFS). Tip: 'radio list' shows all 10 RAT-FM tracks!";
    }
    return r;
}

GuideStartPlan guide_start_plan(int term_level, int editor_level, int code_level, Level diff,
                                int studio_done, int story_done, int catalog_done)
{
    GuideStartPlan p = {0};
    if (term_level < 0) term_level = 0;
    if (term_level > 2) term_level = 2;
    if (editor_level < 0) editor_level = 0;
    if (editor_level > 2) editor_level = 2;
    if (code_level < 0) code_level = 0;
    if (code_level > 2) code_level = 2;

    /* 0. Intimidated by text editors and brand new to RatOS -> Fearless Editor Sandbox first! */
    if (editor_level == 0 && code_level > 0 && studio_done == 0 && story_done == 0) {
        p.route = GUIDE_ROUTE_TUTORIAL;
        p.tutorial_module = GUIDE_MOD_EDITOR;
        p.where[LANG_PT] = "Tutorial: O Editor é Seu Amigo (Sandbox Prático)";
        p.where[LANG_EN] = "Tutorial: The Text Editor Is Your Friend (Sandbox)";
        p.rationale[LANG_PT] =
            "Dois minutos no Sandbox do Editor tiram qualquer desconforto com o cursor, Ctrl+Z, Alt+Shift+F "
            "e erros de compilação — para você focar só nas ideias do seu código!";
        p.rationale[LANG_EN] =
            "Two minutes in the Editor Sandbox remove all hesitation with cursor movement, Ctrl+Z, Alt+Shift+F "
            "and compile errors — so you can focus purely on your ideas!";
        p.next_tip[LANG_PT] = "Depois do Sandbox, experimente 'RatVision & Pilha (F7)' ou digite 'historia'.";
        p.next_tip[LANG_EN] = "After the Sandbox, try 'RatVision & Stack (F7)' or type 'story'.";
        return p;
    }

    /* 1. Brand-new coder or Beginner difficulty with 0 Studio missions -> Guided Tutorial / Studio */
    if ((code_level == 0 || diff == LEVEL_BEGINNER) && studio_done == 0 && story_done == 0) {
        if (code_level == 0) {
            p.route = GUIDE_ROUTE_TUTORIAL;
            p.tutorial_module = GUIDE_MOD_PROGRAMMING;
            p.where[LANG_PT] = "Tutorial: O que é Programar? -> RatStudio";
            p.where[LANG_EN] = "Tutorial: What is Programming? -> RatStudio";
            p.rationale[LANG_PT] =
                "Cinco cartões diretos explicam variáveis, execução e depuração em F7 — depois o RatStudio "
                "te guia do primeiro printf até algoritmos reais sem pressa.";
            p.rationale[LANG_EN] =
                "Five crisp cards unpack variables, execution and F7 debugging — then RatStudio guides you "
                "from your first printf to real algorithms at your own pace.";
            p.next_tip[LANG_PT] = "No terminal, 'estudio' abre as missões guiadas; 'guias' abre qualquer tutorial.";
            p.next_tip[LANG_EN] = "In the terminal, 'studio' opens guided missions; 'guides' opens any tutorial.";
            return p;
        }
        p.route = GUIDE_ROUTE_STUDIO;
        p.where[LANG_PT] = "RatStudio (Fundamentos de C + Memória F7)";
        p.where[LANG_EN] = "RatStudio (C Fundamentals + F7 Memory)";
        p.rationale[LANG_PT] =
            "Na dificuldade Iniciante, começar pelo RatStudio fixa sintaxe, ponteiros e memória em missões "
            "curtas com feedback cirúrgico antes de comandar colônias inteiras.";
        p.rationale[LANG_EN] =
            "On Beginner difficulty, starting in RatStudio locks in C syntax, pointers and memory through "
            "focused missions with surgical feedback before commanding whole colonies.";
        p.next_tip[LANG_PT] = "Digite 'estudio' para começar; quando dominar laços e vetores, teste 'historia'.";
        p.next_tip[LANG_EN] = "Type 'studio' to start; once loops and arrays click, jump into 'story'.";
        return p;
    }

    /* 2. Intermediate coder or player who already started Studio -> Story Mode linear campaign */
    if (story_done < 10 && (code_level == 1 || diff == LEVEL_INTERMEDIATE || (studio_done >= 3 && story_done < 5))) {
        p.route = GUIDE_ROUTE_STORY;
        p.where[LANG_PT] = "Modo História (Crônicas do Setor 7 · do básico até BFS)";
        p.where[LANG_EN] = "Story Mode (Sector 7 Chronicles · basics to full BFS)";
        p.rationale[LANG_PT] =
            "Você já tem base para programar ratos ao vivo. O Modo História apresenta os comandos em ritmo "
            "tático — de coleta e combate até fila BFS no Cap. 5 e guerra completa no Cap. 10.";
        p.rationale[LANG_EN] =
            "You have the fundamentals to command live rats. Story Mode introduces tactics step by step — "
            "from gathering and combat to full BFS in Ch. 5 and colony warfare in Ch. 10.";
        p.next_tip[LANG_PT] = "Digite 'historia' para continuar; use 'pratica' na Arena se quiser ensaiar um bot.";
        p.next_tip[LANG_EN] = "Type 'story' to continue; use 'practice' in the Arena whenever you want to drill.";
        return p;
    }

    /* 3. Experienced coder on Advanced/Purist who cleared Story or wants pure tactical depth -> Arena or Catalog */
    if (diff == LEVEL_PURIST && catalog_done < 8 && story_done >= 5) {
        p.route = GUIDE_ROUTE_CATALOG;
        p.where[LANG_PT] = "Catálogo Competitivo (Clássicos de Algoritmos · Conquistas)";
        p.where[LANG_EN] = "Competitive Catalog (Algorithm Classics · Achievements)";
        p.rationale[LANG_PT] =
            "Perfil Purista detectado: o Catálogo reúne 20 problemas clássicos (8 Fáceis, 8 Médios, 4 Difíceis) "
            "com tags de DP, Dois Ponteiros e Busca Binária para testar eficiência pura em C.";
        p.rationale[LANG_EN] =
            "Purist profile detected: the Catalog gathers 20 classic challenges (8 Easy, 8 Medium, 4 Hard) "
            "tagged DP, Two Pointers and Binary Search to test pure C algorithmic sharpness.";
        p.next_tip[LANG_PT] = "Digite 'catalogo' para desafios de conquistas ou 'batalha' para desafiar os 10 rivais.";
        p.next_tip[LANG_EN] = "Type 'catalog' for achievement challenges or 'battle' to face all 10 rivals.";
        return p;
    }

    if (code_level == 2 || diff >= LEVEL_ADVANCED) {
        p.route = story_done == 0 ? GUIDE_ROUTE_STORY : GUIDE_ROUTE_ARENA;
        if (story_done == 0) {
            p.where[LANG_PT] = "Modo História (Cap. 1–10) ou Arena Livre ('batalha')";
            p.where[LANG_EN] = "Story Mode (Ch. 1–10) or Free Arena ('battle')";
            p.rationale[LANG_PT] =
                "Como você já domina programação, não precisa de introdução lenta: use o Modo História para "
                "absorver a API da colônia em alta velocidade ou abra direto a Arena e o Catálogo.";
            p.rationale[LANG_EN] =
                "Since you already code well, skip slow intros: breeze through Story Mode to absorb the colony "
                "API at full speed, or dive straight into Free Arena and the Competitive Catalog.";
            p.next_tip[LANG_PT] = "Experimente 'historia', 'batalha' (F3 perfilador) ou 'catalogo' (20 clássicos).";
            p.next_tip[LANG_EN] = "Try 'story', 'battle' (F3 profiler), or 'catalog' (20 algorithmic classics).";
        } else {
            p.route = GUIDE_ROUTE_ARENA;
            p.where[LANG_PT] = "Arena Livre (Treino P · Batalhas B · Bancada & Liga)";
            p.where[LANG_EN] = "Free Arena (Practice P · Battles B · Bench & League)";
            p.rationale[LANG_PT] =
                "Você já conhece a base da colônia. O próximo salto é iterar seu bot na Arena Livre contra os "
                "10 perfis rivais, medir passos/rato-turno no F3 e buscar vitórias em 12x12, 32x32 e 64x64.";
            p.rationale[LANG_EN] =
                "You know the colony basics. The next leap is iterating your bot in Free Arena against all 10 "
                "rival profiles, profiling steps/rat-turn in F3 and winning on 12x12, 32x32 and 64x64.";
            p.next_tip[LANG_PT] = "Digite 'batalha' ou 'pratica' (e 'catalogo' para conquistas puras de algoritmos).";
            p.next_tip[LANG_EN] = "Type 'battle' or 'practice' (and 'catalog' for pure algorithmic achievements).";
        }
        return p;
    }

    p.route = GUIDE_ROUTE_STUDIO;
    p.where[LANG_PT] = "RatStudio (Trilha de Missões em C)";
    p.where[LANG_EN] = "RatStudio (C Mission Trail)";
    p.rationale[LANG_PT] =
        "Continue na trilha de C do RatStudio e alterne com a Arena Livre ('pratica') e o Modo História "
        "('historia') sempre que quiser ver seu código movendo ratos em tempo real.";
    p.rationale[LANG_EN] =
        "Continue the C trail in RatStudio and alternate with Free Arena ('practice') and Story Mode "
        "('story') whenever you want to watch your code drive live rats.";
    p.next_tip[LANG_PT] = "Digite 'estudio', 'historia', 'pratica' ou 'catalogo' — você está no comando.";
    p.next_tip[LANG_EN] = "Type 'studio', 'story', 'practice' or 'catalog' — you are in command.";
    return p;
}
