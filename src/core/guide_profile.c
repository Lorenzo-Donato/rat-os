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

/* How the check-in reads: what the player has yet to meet comes first. */
typedef enum { NEW_TO_EDITOR, NEW_TO_TERMINAL, KNOWS_BOTH, STARTS } Start;

typedef struct {
    int module;
    const char *badge[LANG_COUNT];
    const char *welcome[LANG_COUNT];
} Welcome;

/* By how much the player codes, then by where they start. */
static const Welcome welcomes[3][STARTS] = {
    {
        [NEW_TO_EDITOR] = {
            .module = GUIDE_MOD_PROGRAMMING,
            .badge = {"Explorador Iniciante", "First-Time Explorer"},
            .welcome = {
                "Squeak! Bem-vindo! Preparei uma trilha leve e sem intimidação: comece por 'O que é Programar?', "
                "brinque no Sandbox de 'O Editor de Texto é Seu Amigo' (errar e usar Ctrl+Z é de graça!) e veja a Pilha em F7!",
                "Squeak! Welcome! I built a gentle, intimidation-free path: start with 'What is Programming?', "
                "play in 'The Text Editor Is Your Friend' Sandbox (mistakes & Ctrl+Z are free!) and explore F7 Stack view!",
            },
        },
        [NEW_TO_TERMINAL] = {
            .module = GUIDE_MOD_PROGRAMMING,
            .badge = {"Explorador Iniciante", "First-Time Explorer"},
            .welcome = {
                "Squeak! Bem-vindo ao mundo da programação! Comece por 'O que é Programar?', "
                "depois 'RatOS & Terminal', 'RatVision & Pilha' e o Tour Clássico. Sem pressa e sem medo de errar!",
                "Squeak! Welcome to programming! Start with 'What is Programming?', then 'RatOS & Terminal', "
                "'RatVision & Stack' and the Classic Tour. Zero rush and zero fear of mistakes!",
            },
        },
        [KNOWS_BOTH] = {
            .module = GUIDE_MOD_PROGRAMMING,
            .badge = {"Explorador Iniciante", "First-Time Explorer"},
            .welcome = {
                "Você já conhece terminal e editor — ótimo começo! Recomendo abrir 'O que é Programar?' (7 cartões rápidos), "
                "'RatVision, Pilha e Memória' e depois se divertir no Modo História desde o Capítulo 1!",
                "You already know terminal and editor — great head start! Open 'What is Programming?' (7 quick cards), "
                "'RatVision, Stack & Memory' and then jump into Story Mode from Chapter 1!",
            },
        },
    },
    {
        [NEW_TO_EDITOR] = {
            .module = GUIDE_MOD_EDITOR,
            .badge = {"Aprendiz em Evolução", "Rising Coder"},
            .welcome = {
                "Você já tem noção de código! Vale 2 minutos no Sandbox de 'O Editor é Seu Amigo' para ficar à vontade "
                "com Ctrl+Z, Tab e F5 — depois explore RatVision (F7) e o Modo História (até BFS)!",
                "You already know some coding! Spend 2 minutes in 'The Text Editor Is Your Friend' Sandbox to get comfy "
                "with Ctrl+Z, Tab and F5 — then explore RatVision (F7) and Story Mode (up to BFS)!",
            },
        },
        [NEW_TO_TERMINAL] = {
            .module = GUIDE_MOD_RATOS_TERM,
            .badge = {"Aprendiz em Evolução", "Rising Coder"},
            .welcome = {
                "Você já tem noção de código! Vale dar uma passada rápida em 'RatOS & Terminal' (1 minuto), "
                "depois explorar 'RatVision & Pilha', o Modo História (até BFS!) e o Guia de Treino da Arena.",
                "You already know some coding! Take a quick 1-minute look at 'RatOS & Terminal', "
                "then dive into 'RatVision & Stack', Story Mode (up to BFS!) and the Arena Training Playbook.",
            },
        },
        [KNOWS_BOTH] = {
            .module = GUIDE_MOD_STORY,
            .badge = {"Piloto de Bots", "Bot Pilot"},
            .welcome = {
                "Com base em código, editor e terminal, você vai voar aqui! Recomendo o Modo História "
                "(do básico até BFS completa), 'RatVision & Pilha (F7)' e o Guia de Como Treinar na Arena Livre!",
                "With code, editor and terminal basics, you will fly here! Check out Story Mode "
                "(basics to full BFS), 'RatVision & Stack (F7)' and the Free Arena Training Playbook!",
            },
        },
    },
    {
        [NEW_TO_EDITOR] = {
            .module = GUIDE_MOD_EDITOR,
            .badge = {"Veterano do Código", "Code Veteran"},
            .welcome = {
                "Já programa bem! Dê uma passagem rápida pelo Sandbox do Editor para pegar os atalhos do RatOS "
                "(Alt+Shift+F, Ctrl+/, F7 Pilha) e parta direto para a Arena, História e Catálogo!",
                "Experienced coder! Take a quick spin in the Editor Sandbox to learn RatOS shortcuts "
                "(Alt+Shift+F, Ctrl+/, F7 Stack) and jump straight into Arena, Story and Catalog!",
            },
        },
        [NEW_TO_TERMINAL] = {
            .module = GUIDE_MOD_RATOS_TERM,
            .badge = {"Veterano do Código", "Code Veteran"},
            .welcome = {
                "Já programa bem! Dê uma olhada rápida nos comandos do RatOS ('RatOS & Terminal'), "
                "depois parta direto para RatVision/F3, Guia da Arena e Modo História (BFS + Oráculo)!",
                "Experienced coder! Take a quick peek at RatOS commands ('RatOS & Terminal'), "
                "then jump straight into RatVision/F3, the Arena Playbook and Story Mode (BFS + Oracle)!",
            },
        },
        [KNOWS_BOTH] = {
            .module = GUIDE_MOD_ARENA,
            .badge = {"Engenheiro do Setor 7", "Sector 7 Engineer"},
            .welcome = {
                "Casa sua! Vá direto ao Guia da Arena (ciclo P/E/F3/B + Liga e Bancada), 'RatVision & Pilha (F7)' e ao Modo História "
                "(10 capítulos até BFS completa). Dica: 'radio list' mostra todas as 10 faixas da RAT-FM!",
                "Make yourself at home! Jump straight into the Arena Playbook (P/E/F3/B + League & Benchmark), 'RatVision & Stack (F7)' "
                "and Story Mode (10 chapters to full BFS). Tip: 'radio list' shows all 10 RAT-FM tracks!",
            },
        },
    },
};

static int clamp_level(int level)
{
    return level < 0 ? 0 : level > 2 ? 2 : level;
}

static unsigned modules_for(int term_level, int editor_level, int code_level)
{
#define MODULE(name) (1u << GUIDE_MOD_##name)
    static const unsigned always[3] = {
        MODULE(PROGRAMMING) | MODULE(MEMORY) | MODULE(VISION) | MODULE(CLASSIC) | MODULE(STORY),
        MODULE(MEMORY) | MODULE(VISION) | MODULE(HONESTY) | MODULE(ARENA) | MODULE(STORY),
        MODULE(HONESTY) | MODULE(VISION) | MODULE(ARENA) | MODULE(STORY) | MODULE(TIPS),
    };
    unsigned modules = always[code_level];
    if (editor_level == 0 || (code_level == 0 && editor_level < 2)) modules |= MODULE(EDITOR);
    /* A veteran who is new to the editor too meets the terminal later. */
    const bool terminal = code_level == 0 ? term_level < 2
                        : term_level == 0 && (code_level == 1 || editor_level > 0);
    return terminal ? modules | MODULE(RATOS_TERM) : modules;
#undef MODULE
}

GuideRecommendation guide_recommend(int term_level, int editor_level, int code_level)
{
    static const Level levels[3] = {LEVEL_BEGINNER, LEVEL_INTERMEDIATE, LEVEL_ADVANCED};
    term_level = clamp_level(term_level);
    editor_level = clamp_level(editor_level);
    code_level = clamp_level(code_level);

    const Start start = editor_level == 0 ? NEW_TO_EDITOR : term_level == 0 ? NEW_TO_TERMINAL : KNOWS_BOTH;
    const Welcome *w = &welcomes[code_level][start];
    GuideRecommendation r = {0};
    r.start_module = w->module;
    r.suggested_level = levels[code_level];
    r.recommended = modules_for(term_level, editor_level, code_level);
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        r.badge[lang] = w->badge[lang];
        r.welcome[lang] = w->welcome[lang];
    }
    return r;
}

/* Where to go next, and why. */
static const GuideStartPlan editor_sandbox = {
    .route = GUIDE_ROUTE_TUTORIAL,
    .tutorial_module = GUIDE_MOD_EDITOR,
    .where = {"Tutorial: O Editor é Seu Amigo (Sandbox Prático)",
              "Tutorial: The Text Editor Is Your Friend (Sandbox)"},
    .rationale = {
        "Dois minutos no Sandbox do Editor tiram qualquer desconforto com o cursor, Ctrl+Z, Alt+Shift+F "
        "e erros de compilação — para você focar só nas ideias do seu código!",
        "Two minutes in the Editor Sandbox remove all hesitation with cursor movement, Ctrl+Z, Alt+Shift+F "
        "and compile errors — so you can focus purely on your ideas!",
    },
    .next_tip = {
        "Depois do Sandbox, experimente 'RatVision & Pilha (F7)' ou digite 'historia'.",
        "After the Sandbox, try 'RatVision & Stack (F7)' or type 'story'.",
    },
};

static const GuideStartPlan what_is_code = {
    .route = GUIDE_ROUTE_TUTORIAL,
    .tutorial_module = GUIDE_MOD_PROGRAMMING,
    .where = {"Tutorial: O que é Programar? -> RatStudio",
              "Tutorial: What is Programming? -> RatStudio"},
    .rationale = {
        "Cinco cartões diretos explicam variáveis, execução e depuração em F7 — depois o RatStudio "
        "te guia do primeiro printf até algoritmos reais sem pressa.",
        "Five crisp cards unpack variables, execution and F7 debugging — then RatStudio guides you "
        "from your first printf to real algorithms at your own pace.",
    },
    .next_tip = {
        "No terminal, 'estudio' abre as missões guiadas; 'guias' abre qualquer tutorial.",
        "In the terminal, 'studio' opens guided missions; 'guides' opens any tutorial.",
    },
};

static const GuideStartPlan studio_basics = {
    .route = GUIDE_ROUTE_STUDIO,
    .where = {"RatStudio (Fundamentos de C + Memória F7)",
              "RatStudio (C Fundamentals + F7 Memory)"},
    .rationale = {
        "Na dificuldade Iniciante, começar pelo RatStudio fixa sintaxe, ponteiros e memória em missões "
        "curtas com feedback cirúrgico antes de comandar colônias inteiras.",
        "On Beginner difficulty, starting in RatStudio locks in C syntax, pointers and memory through "
        "focused missions with surgical feedback before commanding whole colonies.",
    },
    .next_tip = {
        "Digite 'estudio' para começar; quando dominar laços e vetores, teste 'historia'.",
        "Type 'studio' to start; once loops and arrays click, jump into 'story'.",
    },
};

static const GuideStartPlan story = {
    .route = GUIDE_ROUTE_STORY,
    .where = {"Modo História (Crônicas do Setor 7 · do básico até BFS)",
              "Story Mode (Sector 7 Chronicles · basics to full BFS)"},
    .rationale = {
        "Você já tem base para programar ratos ao vivo. O Modo História apresenta os comandos em ritmo "
        "tático — de coleta e combate até fila BFS no Cap. 5 e guerra completa no Cap. 10.",
        "You have the fundamentals to command live rats. Story Mode introduces tactics step by step — "
        "from gathering and combat to full BFS in Ch. 5 and colony warfare in Ch. 10.",
    },
    .next_tip = {
        "Digite 'historia' para continuar; use 'pratica' na Arena se quiser ensaiar um bot.",
        "Type 'story' to continue; use 'practice' in the Arena whenever you want to drill.",
    },
};

static const GuideStartPlan catalog = {
    .route = GUIDE_ROUTE_CATALOG,
    .where = {"Catálogo Competitivo (Clássicos de Algoritmos · Conquistas)",
              "Competitive Catalog (Algorithm Classics · Achievements)"},
    .rationale = {
        "Perfil Purista detectado: o Catálogo reúne 50 problemas clássicos (20 Fáceis, 20 Médios, 10 Difíceis) "
        "com tags de DP, Dois Ponteiros e Busca Binária para testar eficiência pura em C.",
        "Purist profile detected: the Catalog gathers 50 classic challenges (20 Easy, 20 Medium, 10 Hard) "
        "tagged DP, Two Pointers and Binary Search to test pure C algorithmic sharpness.",
    },
    .next_tip = {
        "Digite 'catalogo' para desafios de conquistas ou 'batalha' para desafiar os 10 rivais.",
        "Type 'catalog' for achievement challenges or 'battle' to face all 10 rivals.",
    },
};

static const GuideStartPlan story_or_arena = {
    .route = GUIDE_ROUTE_STORY,
    .where = {"Modo História (Cap. 1–10) ou Arena Livre ('batalha')",
              "Story Mode (Ch. 1–10) or Free Arena ('battle')"},
    .rationale = {
        "Como você já domina programação, não precisa de introdução lenta: use o Modo História para "
        "absorver a API da colônia em alta velocidade ou abra direto a Arena e o Catálogo.",
        "Since you already code well, skip slow intros: breeze through Story Mode to absorb the colony "
        "API at full speed, or dive straight into Free Arena and the Competitive Catalog.",
    },
    .next_tip = {
        "Experimente 'historia', 'batalha' (F3 perfilador) ou 'catalogo' (50 clássicos).",
        "Try 'story', 'battle' (F3 profiler), or 'catalog' (50 algorithmic classics).",
    },
};

static const GuideStartPlan arena = {
    .route = GUIDE_ROUTE_ARENA,
    .where = {"Arena Livre (Treino P · Batalhas B · Bancada & Liga)",
              "Free Arena (Practice P · Battles B · Bench & League)"},
    .rationale = {
        "Você já conhece a base da colônia. O próximo salto é iterar seu bot na Arena Livre contra os "
        "10 perfis rivais, medir passos/rato-turno no F3 e buscar vitórias em 12x12, 32x32 e 64x64.",
        "You know the colony basics. The next leap is iterating your bot in Free Arena against all 10 "
        "rival profiles, profiling steps/rat-turn in F3 and winning on 12x12, 32x32 and 64x64.",
    },
    .next_tip = {
        "Digite 'batalha' ou 'pratica' (e 'catalogo' para conquistas puras de algoritmos).",
        "Type 'battle' or 'practice' (and 'catalog' for pure algorithmic achievements).",
    },
};

static const GuideStartPlan studio_trail = {
    .route = GUIDE_ROUTE_STUDIO,
    .where = {"RatStudio (Trilha de Missões em C)",
              "RatStudio (C Mission Trail)"},
    .rationale = {
        "Continue na trilha de C do RatStudio e alterne com a Arena Livre ('pratica') e o Modo História "
        "('historia') sempre que quiser ver seu código movendo ratos em tempo real.",
        "Continue the C trail in RatStudio and alternate with Free Arena ('practice') and Story Mode "
        "('story') whenever you want to watch your code drive live rats.",
    },
    .next_tip = {
        "Digite 'estudio', 'historia', 'pratica' ou 'catalogo' — você está no comando.",
        "Type 'studio', 'story', 'practice' or 'catalog' — you are in command.",
    },
};

GuideStartPlan guide_start_plan(int term_level, int editor_level, int code_level, Level diff,
                                int studio_done, int story_done, int catalog_done)
{
    (void)term_level;
    editor_level = clamp_level(editor_level);
    code_level = clamp_level(code_level);

    if (studio_done == 0 && story_done == 0) {
        /* Intimidated by text editors: the sandbox, where mistakes are free. */
        if (editor_level == 0 && code_level > 0) return editor_sandbox;
        if (code_level == 0) return what_is_code;
        if (diff == LEVEL_BEGINNER) return studio_basics;
    }
    /* Knows some code, or already started the Studio. */
    if (story_done < 10 && (code_level == 1 || diff == LEVEL_INTERMEDIATE || (studio_done >= 3 && story_done < 5))) {
        return story;
    }
    /* Went through half of the story and wants pure algorithms. */
    if (diff == LEVEL_PURIST && catalog_done < 8 && story_done >= 5) return catalog;
    if (code_level == 2 || diff >= LEVEL_ADVANCED) return story_done == 0 ? story_or_arena : arena;
    return studio_trail;
}
