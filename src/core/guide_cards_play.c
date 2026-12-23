/* Academy cards: the Arena, Story mode and tips. */
#include "core/guide_parts.h"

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

const GuideModule guide_arena = {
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
};

const GuideModule guide_story = {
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
};

const GuideModule guide_tips = {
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
};
