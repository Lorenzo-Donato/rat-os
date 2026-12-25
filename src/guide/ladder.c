#include "guide/ladder.h"

#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "core/catalog.h"
#include "core/teaching.h"
#include "guide/ladder_parts.h"
#include "memories/memories.h"
#include "progress/progress.h"
#include "story/story.h"

typedef struct {
    int kind;
    const LadderRow *rows;
    const int *count;
} LadderTable;

static const LadderTable tables[] = {
    {ACTIVITY_MISSION, ladder_basics, &ladder_basics_count},
    {ACTIVITY_MISSION, ladder_memory, &ladder_memory_count},
    {ACTIVITY_MISSION, ladder_structs, &ladder_structs_count},
    {ACTIVITY_MISSION, ladder_patterns, &ladder_patterns_count},
    {ACTIVITY_MISSION, ladder_kernel, &ladder_kernel_count},
    {ACTIVITY_FIELD, ladder_fields, &ladder_fields_count},
    {ACTIVITY_CHAPTER, ladder_chapters, &ladder_chapters_count},
    {ACTIVITY_PROBLEM, ladder_problems, &ladder_problems_count},
    {ACTIVITY_EXERCISE, ladder_memories, &ladder_memories_count},
    {SUBJECT_ROUND, ladder_rounds, &ladder_rounds_count},
    {SUBJECT_TASK, ladder_tasks, &ladder_tasks_count},
};

static const char *subject_id(Subject s)
{
    static const char *const rounds[ROUND_KINDS] = {
        [ROUND_CALM] = "calm", [ROUND_CAVE_IN] = "cavein", [ROUND_OPENING] = "opening", [ROUND_FEAST] = "feast",
        [ROUND_DROUGHT] = "drought", [ROUND_BLACKOUT] = "blackout", [ROUND_JAMMING] = "jamming", [ROUND_COLD] = "cold",
        [ROUND_SWARM] = "swarm", [ROUND_SALE] = "sale",
    };
    static const char *const tasks[TASK_KINDS] = {
        [TASK_NONE] = "", [TASK_SEQUENCE] = "sequence", [TASK_SIEVE] = "sieve", [TASK_VAULT] = "vault", [TASK_CLOCK] = "clock",
        [TASK_SUPPLY] = "supply", [TASK_RAIN] = "rain", [TASK_PAIR] = "pair", [TASK_WATCH] = "watch", [TASK_MODULE] = "module",
    };
    if (s.index < 0) return "";
    if (s.kind == SUBJECT_ROUND) return s.index < ROUND_KINDS ? rounds[s.index] : "";
    if (s.kind == SUBJECT_TASK) return s.index < TASK_KINDS ? tasks[s.index] : "";
    if (s.kind >= ACTIVITY_KINDS) return "";
    return s.index < activity_count((ActivityKind)s.kind) ? activity_id((Activity){(ActivityKind)s.kind, s.index}) : "";
}

static const LadderRow *row_of(Subject s)
{
    const char *id = subject_id(s);
    for (size_t t = 0; t < sizeof tables / sizeof tables[0]; t++) {
        for (int i = 0; tables[t].kind == s.kind && i < *tables[t].count; i++) {
            if (strcmp(tables[t].rows[i].id, id) == 0) {
                return &tables[t].rows[i];
            }
        }
    }
    return NULL;
}

/* --- what the modules already say ------------------------------------------------- */

/* The first paragraph of a chapter's theory. */
static void theory_opening(int exercise, char *out, size_t size)
{
    const char *p = memories_chapter(memories_chapter_of(exercise))->theory[i18n_lang()];
    while (*p == '#' || *p == '\n' || strncmp(p, "  ", 2) == 0) {
        p += strcspn(p, "\n");
        p += *p == '\n';
    }
    snprintf(out, size, "%.*s", (int)strcspn(p, "\n"), p);
}

static void concept_of(Subject s, char *out, size_t size)
{
    if (s.kind == ACTIVITY_MISSION) {
        snprintf(out, size, "%s", teaching_of(s.index)->lesson[i18n_lang()]);
    } else if (s.kind == ACTIVITY_EXERCISE) {
        theory_opening(s.index, out, size);
    }
}

static const char *own_hint(Subject s)
{
    const Lang lang = i18n_lang();
    switch (s.kind) {
    case ACTIVITY_MISSION: return mission_at(s.index)->hint[lang];
    case ACTIVITY_FIELD: return field_at(s.index)->hint[lang];
    case ACTIVITY_CHAPTER: return story_at(s.index)->hint[lang];
    case ACTIVITY_PROBLEM: return catalog_at(s.index)->mission.hint[lang];
    case ACTIVITY_EXERCISE: return memories_at(s.index)->mission.hint[lang];
    default: return "";
    }
}

/* Watching a program and saying what it will do ask for a way of working,
 * which is the same in all of them. */
static const LadderRow *reading_row(Subject s)
{
    static const LadderRow learn = {
        .id = "",
        .strategy = {"Rode uma vez só para ver o resultado. Depois volte ao começo e ande passo a passo, dizendo antes o que vai mudar.",
                     "Run it once just to see the result. Then go back to the start and step through it, saying beforehand what will change."},
        .structure = {"Olhe as casas de memória no F3: cada variável tem um endereço, um tamanho e um valor.",
                      "Look at the memory cells in F3: each variable has an address, a size and a value."},
        .steps = {"1. rode com F5\n2. em F3, volte ao primeiro passo\n3. antes de cada passo, diga o que muda\n4. mude um valor no código e compare",
                  "1. run with F5\n2. in F3, go back to the first step\n3. before each step, say what changes\n4. change a value in the code and compare"},
    };
    static const LadderRow predict = {
        .id = "",
        .strategy = {"Seja a máquina: leia uma linha por vez e anote só o que ela muda. A resposta aparece no papel antes de rodar.",
                     "Be the machine: read one line at a time and note only what it changes. The answer shows on paper before running."},
        .structure = {"Uma tabela com duas partes: as variáveis e os blocos do heap, cada um com o tamanho e quem aponta para ele.",
                      "A table with two parts: the variables and the blocks of the heap, each with its size and who points to it."},
        .steps = {"1. escreva as variáveis e os valores iniciais\n2. para cada linha: risque o valor antigo e ponha o novo\n"
                  "3. em cada malloc, crie um bloco; em cada free, risque-o\n4. responda à pergunta olhando a tabela",
                  "1. write the variables and their first values\n2. for each line: cross out the old value and put the new one\n"
                  "3. on each malloc, create a block; on each free, cross it out\n4. answer the question by looking at the table"},
    };
    if (s.kind != ACTIVITY_EXERCISE || s.index < 0 || s.index >= MEMORIES_EXERCISES) return NULL;
    const MemoryMode mode = memories_at(s.index)->mode;
    return mode == MEM_LEARN ? &learn : mode == MEM_PREDICT ? &predict : NULL;
}

/* --- the text --------------------------------------------------------------------- */

static const char *step_text(const LadderRow *r, HintLevel level)
{
    const Lang lang = i18n_lang();
    switch (level) {
    case HINT_CONCEPT: return r->concept[lang];
    case HINT_STRATEGY: return r->strategy[lang];
    case HINT_STRUCTURE: return r->structure[lang];
    case HINT_PSEUDOCODE: return r->steps[lang];
    case HINT_PARTIAL: return r->partial[lang];
    default: return "";
    }
}

void ladder_text(Subject s, HintLevel level, char *out, size_t size)
{
    if (s.kind == SUBJECT_DRILL) {
        ladder_drill_text(s.index, level, out, size);
        return;
    }
    const LadderRow *r = row_of(s);
    r = r != NULL ? r : reading_row(s);
    out[0] = 0;
    if (r == NULL) {
        return;
    }
    const char *text = step_text(r, level);
    if (text != NULL) {
        snprintf(out, size, "%s", text);
    } else if (level == HINT_CONCEPT) {
        concept_of(s, out, size);
    } else {
        snprintf(out, size, "%s", own_hint(s));
    }
}

const char *ladder_name(HintLevel level)
{
    static const StrId names[] = {S_MN_NO_HINT, S_MN_CONCEPT, S_MN_STRATEGY, S_MN_STRUCTURE, S_MN_PSEUDOCODE, S_MN_PARTIAL};
    return tr(names[level >= HINT_OFF && level <= HINT_PARTIAL ? level : HINT_OFF]);
}

/* --- what was asked for ------------------------------------------------------------ */

#define SUBJECTS_MOST 160
static unsigned char seen[SUBJECT_KINDS][SUBJECTS_MOST];

static bool known(Subject s)
{
    return s.kind >= 0 && s.kind < SUBJECT_KINDS && s.index >= 0 && s.index < SUBJECTS_MOST;
}

HintLevel ladder_seen(Subject s)
{
    return known(s) ? (HintLevel)seen[s.kind][s.index] : HINT_OFF;
}

void ladder_see(Subject s, HintLevel level)
{
    if (known(s) && (int)level > (int)seen[s.kind][s.index]) {
        seen[s.kind][s.index] = (unsigned char)level;
    }
}

void ladder_forget(void)
{
    memset(seen, 0, sizeof seen);
}
