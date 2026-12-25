/* The Academy's check-in: what the answers recommend. */
#include "guide/guide.h"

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

int guide_first_lesson(int editor_level, int code_level)
{
    if (clamp_level(code_level) == 0) return GUIDE_MOD_PROGRAMMING;
    /* Intimidated by text editors: the sandbox, where mistakes are free. */
    return clamp_level(editor_level) == 0 ? GUIDE_MOD_EDITOR : -1;
}
