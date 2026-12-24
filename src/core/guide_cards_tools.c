/* Academy cards: the system, RatVision, the RatVM and the classic tour. */
#include "core/guide_parts.h"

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
    {
        .heading = {"4. Threads: Duas Coisas ao Mesmo Tempo",
                    "4. Threads: Two Things at Once"},
        .has_whiteboard = true, .whiteboard = DIAG_THREADS,
        .body = {
            "Uma thread é outra função andando na mesma memória. No GCC, duas threads no mesmo número podem errar só às vezes. "
            "A RatVM roda sempre na mesma ordem e para na linha da corrida de dados, para você consertar com thrd_join ou um "
            "mutex. Pratique em 'turno', 'metades' e 'cofre'.",
            "A thread is another function running in the same memory. With GCC, two threads on the same number may go wrong only "
            "sometimes. The RatVM always runs in the same order and stops on the line of the data race, so you can fix it with "
            "thrd_join or a mutex. Practice in 'turno', 'metades' and 'cofre'."},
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

const GuideModule guide_ratos = {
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
};

const GuideModule guide_vision = {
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
};

const GuideModule guide_honesty = {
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
};

const GuideModule guide_classic = {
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
};
