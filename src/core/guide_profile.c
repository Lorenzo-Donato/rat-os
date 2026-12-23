/* The Academy's check-in: what the answers recommend and where to start. */
#include "core/guide.h"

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
